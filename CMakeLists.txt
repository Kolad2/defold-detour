cmake_minimum_required(VERSION 3.24)
project(defold_detour VERSION 1.6.0 LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(DETOUR_EXTENSION_DIR "${CMAKE_CURRENT_SOURCE_DIR}/detour" CACHE PATH
    "Defold extension directory receiving the library and public headers")
set(RECAST_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/external/recastnavigation")

# Compile the upstream modules into one archive. The Defold bindings remain in
# detour/src and are compiled by Defold, not by this CMake project.
set(RECAST_MODULES Recast Detour DetourCrowd DetourTileCache DebugUtils)
set(RECAST_SOURCES)
set(RECAST_INCLUDE_DIRS)
foreach(module IN LISTS RECAST_MODULES)
    file(GLOB module_sources CONFIGURE_DEPENDS "${RECAST_ROOT}/${module}/Source/*.cpp")
    list(APPEND RECAST_SOURCES ${module_sources})
    list(APPEND RECAST_INCLUDE_DIRS "${RECAST_ROOT}/${module}/Include")
endforeach()

if(ANDROID)
    if(NOT ANDROID_ABI STREQUAL "arm64-v8a")
        message(FATAL_ERROR "This Android profile requires ANDROID_ABI=arm64-v8a.")
    endif()
    set(DETOUR_PLATFORM arm64-android)
elseif(WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 8)
    if(NOT MSVC)
        message(FATAL_ERROR
            "Defold Windows libraries require the MSVC ABI. In CLion select the "
            "Visual Studio toolchain and a windows-* preset; do not use MinGW.")
    endif()
    set(DETOUR_PLATFORM x86_64-win32)
else()
    message(FATAL_ERROR "Configured platforms: Windows x64 (MSVC ABI), Android arm64 (NDK).")
endif()

add_library(recast STATIC ${RECAST_SOURCES})
target_compile_features(recast PUBLIC cxx_std_11)
target_include_directories(recast PUBLIC ${RECAST_INCLUDE_DIRS})
set_target_properties(recast PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    CXX_EXTENSIONS OFF
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
    # The engine uses the release CRT even for a debug-variant extension.
    MSVC_RUNTIME_LIBRARY MultiThreadedDLL
)
if(MSVC)
    target_compile_definitions(recast PRIVATE _CRT_SECURE_NO_WARNINGS _ITERATOR_DEBUG_LEVEL=0)
    target_compile_options(recast PRIVATE /W3 /GR-)
else()
    target_compile_options(recast PRIVATE -fno-exceptions -fno-rtti -fvisibility=hidden)
endif()

# Always stage with copy-if-different: rebuilding after changing a public header
# or switching profiles refreshes the extension even when the archive is cached.
add_custom_target(detour_package ALL
    COMMAND "${CMAKE_COMMAND}"
        "-DRECAST_ROOT=${RECAST_ROOT}"
        "-DRECAST_ARCHIVE=$<TARGET_FILE:recast>"
        "-DDETOUR_EXTENSION_DIR=${DETOUR_EXTENSION_DIR}"
        "-DDETOUR_PLATFORM=${DETOUR_PLATFORM}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/PackageDetour.cmake"
    DEPENDS recast
    COMMENT "Publishing Recast/Detour library and headers for ${DETOUR_PLATFORM}"
    VERBATIM
)

message(STATUS "Defold platform: ${DETOUR_PLATFORM}")
message(STATUS "Build target detour_package to update ${DETOUR_EXTENSION_DIR}")
