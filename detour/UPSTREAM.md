# Recast Navigation sources

Upstream: https://github.com/recastnavigation/recastnavigation

Release: **v1.6.0**

Commit: `6dc1667f580357e8a2154c28b7867bea7e8ad3a7`

The complete `Recast`, `Detour`, `DetourCrowd`, `DetourTileCache` and
`DebugUtils` module directories are copied into `../external/recastnavigation/`,
including their original `Include`, `Source` and `CMakeLists.txt` files.
These upstream files are unmodified. The upstream zlib license is preserved
at `../external/recastnavigation/License.txt` and in source headers. The
packaged extension also carries the license in `include/recastnavigation-license.txt`.

The root CMake project compiles all five modules into one static `recast`
library. Build `detour_package` to copy the archive into `lib/<platform>/`
and the original public headers into `include/`. See
[the CMake/CLion workflow](../README.md#build-the-native-library-with-clion).
Defold compiles only its integration files under `src` and links the packaged
library. Upstream `.cpp` files are outside the extension's `src` tree so they
cannot be compiled twice. Keep packaged headers and libraries in sync.
The manifest's `upload/detour/include` path is relative to the server job
directory. If renaming or relocating the extension folder, update it too.
RecastDemo, its UI dependencies and upstream tests are not runtime libraries
and are not included in the extension.

Defold-specific code lives outside the upstream directory:

- `src/detour.cpp`: Lua API, mesh loading, query and crowd integration.
- `src/navmesh_debug.cpp` and `.h`: upstream `duDebugDraw` adapter.
- `src/navmesh_preview_component.cpp`: runtime marker for the editor preview.
- `pluginsrc/navmesh_preview.cpp`: editor JNI adapter using the same upstream sources.
- `editor/` and Java files in `pluginsrc/`: Defold resource/editor integration.

The prebuilt editor library in `plugins/lib/x86_64-win32` is a separate build
of the same upstream sources, not a second source tree. See `editor/README.md`
for its host-platform requirements and rebuild procedure.

The new modules are available to C++ code; their complete APIs are not
automatically exposed to Lua. Existing query/crowd methods remain available,
with `get_debug_lines` added for runtime visualization.

When updating, replace all five modules from the same upstream release in
`external/recastnavigation`, update the commit here, rebuild `detour_package`
for each supported platform, and check the example's existing `assets/navmesh.bin`
before accepting the update. Rebuild the separate editor DLL as well.
Do not patch upstream files for Defold integration.
