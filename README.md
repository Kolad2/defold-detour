# Defold native extension for Recast Navigation
[https://recastnav.com](https://recastnav.com)

Contains the unmodified Recast Navigation v1.6.0 library modules: Recast,
Detour, DetourCrowd, DetourTileCache and DebugUtils. See
[detour/UPSTREAM.md](detour/UPSTREAM.md) for the pinned commit and layout.
Idea is to use Recast Demo to build and test navigation mesh, import it into custom resources, then load and use inside Defold for path searching.

[Online NavMesh Generator](https://navmesh.isaacmason.com/editor)

## Build the native library with CLion

Open this repository's root `CMakeLists.txt` in CLion. The CMake project builds
all five upstream modules into one static library; Defold still builds the Lua
bindings and runtime preview component from `detour/src`.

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
   `detour/lib/x86_64-win32/recast.lib`, the headers in `detour/include`, and
   the upstream license. The **recast** target alone builds only the archive
   in the CMake build directory.
4. Build/run the example in Defold or with the PyCharm launcher below.

Use **windows-debug** for unoptimized library code. Both Windows profiles use
the release DLL CRT (`/MD`) and `_ITERATOR_DEBUG_LEVEL=0`, compatible with the
Defold Windows MSVC ABI. Debug and Release publish to the same extension path:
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
`detour/lib/arm64-android/librecast.a` through the same **detour_package** target.
This profile uses the NDK toolchain, `arm64-v8a`, API 21, and position-independent
code. It requires CMake/Ninja and the NDK on the build host; the Windows compiler
cannot build the Android archive. Windows x64 is the supplied prebuilt platform;
build the archive for any additional target before bundling it in Defold.

The original sources and module CMake files remain unchanged in
`external/recastnavigation`. Packaged headers are copies: edit upstream sources
there, then build **detour_package** again. Commit the updated archive and
headers together so users of the extension can build games without CMake.
Only the `detour` folder is exported through Defold's `library.include_dirs`.
Changing a packaged library requires relinking the custom Defold engine.
The editor's DLL/JAR are separate artifacts; rebuilding them is described in
[the editor instructions](detour/editor/README.md).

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

The prebuilt editor plugin is for Windows x86-64 / Defold 1.14.0. It is separate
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
