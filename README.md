# Defold native extension for Recast Navigation
[https://recastnav.com](https://recastnav.com)

Contains the unmodified Recast Navigation v1.6.0 library modules: Recast,
Detour, DetourCrowd, DetourTileCache and DebugUtils. See
[detour/UPSTREAM.md](detour/UPSTREAM.md) for the pinned commit and layout.
Idea is to use Recast Demo to build and test navigation mesh, import it into custom resources, then load and use inside Defold for path searching.

[Online NavMesh Generator](https://navmesh.isaacmason.com/editor)

## Build the native library and editor plugin with CLion

Open this repository's root `CMakeLists.txt` in CLion. The CMake project builds
all C++ code: the five upstream modules, Lua bindings, runtime component and
editor JNI bridge. It also builds the Java plugin JAR. The outputs stay separate:

```text
detour/
  source/
    recastnavigation/    # unchanged upstream modules -> recast.lib
    runtime/             # Lua API, debug adapter, component -> detour_runtime.lib
    editor/              # JNI and Java -> navmesh_editor.dll / navmesh-editor.jar
  src/extension.cpp      # empty source required by Defold's build service
  include/               # packaged upstream public headers
  lib/x86_64-win32/
    recast.lib
    detour_runtime.lib
    defold-sdk.txt        # engine SDK revision used for the runtime archive
  plugins/               # packaged editor DLL/JAR
```

`recast.lib` contains only original upstream code. The runtime archive contains
only Defold integration; it does not embed the core archive. The editor DLL
links the same `recast` target as the game and does not link `detour_runtime`.

On Windows:

1. In **Settings > Build, Execution, Deployment > Toolchains**, create/select
   a **Visual Studio** toolchain named **Visual Studio**, with architecture
   **amd64**. Visual Studio Build Tools 2022 with C++ and a Windows SDK are
   sufficient. The bundled MinGW toolchain is not compatible with the Windows
   game library's MSVC ABI; CMake rejects it.
2. Load the shared `CMakePresets.json` presets. Enable **windows-release** in
   **Settings > Build, Execution, Deployment > CMake**. CLion also offers
   **Load CMake Presets** through Find Action. The preset selects the toolchain
   named **Visual Studio**.
3. Select the **detour_package** target and **windows-release** profile, then
   use **Build** (`Ctrl+F9`). This builds and publishes
   `detour/lib/x86_64-win32/recast.lib` and `detour_runtime.lib`,
   the headers in `detour/include`,
   the upstream license, `detour/plugins/lib/x86_64-win32/navmesh_editor.dll`,
   and `detour/plugins/share/navmesh-editor.jar`.
4. Restart Defold after replacing a loaded editor DLL/JAR, then build/run the
   example in Defold or with the PyCharm launcher below.

The Windows presets enable `DETOUR_BUILD_EDITOR`. The installed Defold is found
through `DEFOLD_HOME`, or `../../Defold`; override `DETOUR_DEFOLD_DIR` if needed.
The runtime uses the installed engine's exact SDK revision. CMake downloads only
the official `defoldsdk_headers.zip` into ignored `build/defold-sdk/<engine-sha>`;
no engine libraries or SDK tools are needed to create the static archive.
For offline builds, set `DETOUR_DEFOLD_SDK_ROOT` to an extracted `defoldsdk`
directory containing `sdk/include/dmsdk/sdk.h`. `DETOUR_DEFOLD_SDK_SHA` can
explicitly select an engine revision instead of reading the installation.
Rebuild **detour_package** when upgrading Defold: the runtime archive is tied
to the SDK API/ABI, whereas the pure core archive has no Defold dependency.
JNI headers and a Java runtime are found in the installed CLion's JBR, or in
`JAVA_HOME` / `DETOUR_JNI_HOME` (JDK/JBR 21+). The first configure downloads the
pinned Eclipse Java compiler 3.43.0 into ignored `build/cmake-tools`; for offline
builds, set `DETOUR_ECJ_JAR` to an existing copy. Its SHA-256 is verified. The
compiler reads the installed editor's Java API and emits Java 21 classes.
Build tools and editor dependencies are not packaged into the game.

The **recast** target builds only the core archive. **detour_runtime** builds
the Lua API and game component, **navmesh_editor** builds the JNI DLL using
the core archive, and **navmesh_editor_java** builds the JAR. Building a single
target builds its dependencies but does not publish into the extension.
The default **detour_package** target builds and publishes all enabled outputs.
To build only the game libraries, configure with `DETOUR_BUILD_EDITOR=OFF`.

Use **windows-debug** for unoptimized library code. Both Windows profiles use
the static release CRT (`/MT`) and `_ITERATOR_DEBUG_LEVEL=0`, matching the
engine's `MT_StaticRelease` ABI. The JNI DLL uses the same static CRT so it
can link the exact same core archive. CMake checks the compiled game archives'
CRT directives before publishing; `/MD` or `/MTd` archives are rejected.
The runtime integration keeps assertions and
SDK logging enabled even in Release: the current SDK's `NDEBUG` logging macros
use GNU syntax unsupported by MSVC. Release code remains optimized; upstream
sources and SDK headers are not patched. Debug and Release publish to the same paths:
the last `detour_package` build is the version used by Defold. Do not publish
two profiles simultaneously. Intermediate files stay in `build/cmake/`.

From an **x64 Native Tools Command Prompt for VS 2022**, with CMake and Ninja
on PATH, the equivalent commands are:

```text
cmake --preset windows-release
cmake --build --preset windows-release
```

For Android arm64, install an Android NDK compatible with your Defold version,
set `ANDROID_NDK_HOME` to its directory, and reload presets. The
**android-arm64-release** profile then becomes available and produces
`detour/lib/arm64-android/librecast.a` and `libdetour_runtime.a` through the same
**detour_package** target.
This profile disables the host editor build and uses the NDK toolchain,
`arm64-v8a`, API 21, and position-independent code. Build the Windows profile
for the editor plugin, then the Android profile for the game library.
It requires CMake/Ninja and the NDK on the build host; the Windows compiler
cannot build the Android archive. Windows x64 is the supplied prebuilt platform;
build the archive for any additional target before bundling it in Defold.

The original sources and module CMake files remain unchanged in
`detour/source/recastnavigation`. Keep Defold-specific changes in
`detour/source/runtime` or `detour/source/editor`; do not patch upstream files.
Packaged headers are copies of the upstream originals. Commit the updated
archives, headers and editor artifacts together so users of the extension can build
games without CMake.
Only the `detour` folder is exported through Defold's `library.include_dirs`.
Defold compiles only the empty `src/extension.cpp` placeholder and links both
precompiled game libraries. `source` is outside its automatic native-source
collection, so none of the implementations is recompiled on the server.
Changing either packaged library requires relinking the custom Defold engine.
The core is compiled once per CMake profile, and both consumers use the same
archive. Static linking places the required machine code into each executable
or DLL; no second copy of the upstream sources is compiled for the editor.
The JNI code, editor Java classes, and Clojure UI are not linked into the game.
The `.navmesh` resource builder runs at build time; the game's native resource
and component handler remains necessary to recognize `.navmeshc`. The current
component is a marker; implementing resource loading in it would still require
runtime C++ code, but would not require the editor DLL/JAR in the game.
See [the editor instructions](detour/editor/README.md).

## Build and run from PyCharm (Windows)

Open the project folder in PyCharm and select **Defold Build & Run** in the
run configuration list, then press **Shift+F10**. **Defold Build** only builds
the project. These shared configurations are stored in `.run/`.

`tools/defold.ps1` uses the installed Defold's bundled JDK and Bob builder,
builds a debug version in `build/pycharm`, and launches the native-extension
engine produced by Bob. The Defold editor does not need to be open. Close
the game window to finish the run; build errors appear in PyCharm's console.
The first native-extension build requires access to Defold's build service.
Build **detour_package** first after changing Recast/Detour: this launcher
consumes the packaged library and does not invoke CMake.

The default installation is `../../Defold` relative to this project. For a
different location, set `DEFOLD_HOME` or pass `-DefoldDirectory` to the script:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/defold.ps1 -Run
powershell -NoProfile -ExecutionPolicy Bypass -File tools/defold.ps1 -Run -DefoldDirectory D:\Defold\Defold
```

## NavMesh in the editor

Open `example/example.collection` or `example/level.navmesh` to see the navigation
surface without running the game. The custom NavMesh component has a `.bin`
source picker, color, surface/edge toggles, opacity, height offset and X Ray.
It uses upstream Detour/DebugUtils directly and does not generate a `.buffer`.

The prebuilt editor plugin is for Windows x86-64 / Defold 1.14.1. It is separate
from the game's native extension build. See [editor setup and rebuild details](detour/editor/README.md).

## Runtime NavMesh debug overlay

Build and run the example in Defold. The NavMesh wireframe is visible by
default; press **F1** to hide or show it. Hold the **middle mouse button** and
drag to orbit the camera around its initial ground-plane focus point. The
distance stays fixed, and vertical rotation is limited to prevent flipping.
Cyan triangle edges show the walkable
surface, dark lines show polygon boundaries, and off-mesh links retain the
upstream debug renderer's colors. The default Defold render script draws this
overlay on top of the scene, so hidden parts can also be inspected.

The geometry comes from upstream `duDebugDrawNavMesh` on the same loaded
`dtNavMesh` used for pathfinding. It is not read from the level's visual model.

```lua
local lines = query:get_debug_lines() -- generate once for a static NavMesh

-- In update(), while the overlay is enabled:
for _, line in ipairs(lines) do
    msg.post("@render:", "draw_line", line)
end
```

`query:get_debug_lines([flags [, y_offset]])` returns a 1-based array of
`{start_point, end_point, color}` messages. `flags` are upstream
`DrawNavMeshFlags` (default `1`, off-mesh connections); `y_offset` defaults
to `0.03` world units for display only. Triangle edges use a fixed cyan color.
Rebuild the cached lines after any NavMesh geometry changes. A custom render
script must call `render.draw_debug3d()` with the game camera matrices.

This overlay uses Defold debug drawing and is intended for debug builds.
Large meshes may require increasing `graphics.max_debug_vertices` or limiting
the displayed tiles. Recast generation and TileCache mutation still need
additional Lua bindings before they can be called from game scripts.


![image](https://github.com/abadonna/defold-detour/blob/main/detour.gif)
