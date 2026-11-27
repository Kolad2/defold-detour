# Defold native extension for Recast Navigation
[https://recastnav.com](https://recastnav.com)

Contains the unmodified Recast Navigation v1.6.0 library modules: Recast,
Detour, DetourCrowd, DetourTileCache and DebugUtils. See
[detour/UPSTREAM.md](detour/UPSTREAM.md) for the pinned commit and layout.
Build a navigation mesh in Recast Demo, select its `.bin` in a NavMesh component,
then obtain the component's query from Lua with `detour.get(component_url)`.

[Online NavMesh Generator](https://navmesh.isaacmason.com/editor)

## Build the native library and editor plugin with CLion

All portable build rules live in [detour/CMakeLists.txt](detour/CMakeLists.txt)
and `detour/cmake/`. The root CMakeLists only calls `add_subdirectory(detour)`.
The existing `CMakePresets.json` stays at the project root: open this project
in CLion, select **windows-release** and build **detour_package**.
You can also copy and open the `detour` folder directly, using your own
CLion profile with the Visual Studio toolchain; root presets are optional.

The separate `recast`, `detour_runtime`, and editor targets, SDK/toolchain setup,
Android profiles and copying instructions are documented in
[detour/BUILDING.md](detour/BUILDING.md).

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

To bake inside Defold, open `example/navmesh_constructor.go` and select its
**constructor** component. **Source** accepts a `.model`; Recast settings and
the **Запечь** (Bake) button are in Properties. The normal scene viewport shows
the model and navigation preview together. Set **Output** to `/.../mesh.bin`
and press the button to save a mesh for a normal NavMesh resource.
Use **Add Component → NavMeshConstructor** to create an inline constructor on
another game object. A separate `.navmeshconstructor` resource is also supported.

Open `example/example.collection` or `example/level.navmesh` to see the navigation
surface without running the game. The custom NavMesh component has a `.bin`
source picker, color, surface/edge toggles, opacity, height offset and X Ray.
It uses upstream Detour/DebugUtils directly and does not generate a `.buffer`.

The prebuilt editor plugin is for Windows x86-64 / Defold 1.14.1. It is separate
from the game's native extension build. See [editor setup and rebuild details](detour/editor/README.md).

## Use the component from Lua

Add a NavMesh resource as a game object component and set its **Source**.
Both editor and Bob compile the `.bin` into that component's `.navmeshc`, along
with its color, surface/edge switches, opacity, height offset and X Ray.
No `sys.load_resource` or `project.custom_resources` entry is needed for that mesh.

```lua
local query = detour.get("/navmesh_preview#navmesh")
local path = query:find_path(start_position, finish_position)
local crowd = query:create_crowd(1.0)
query:set_debug_enabled(sys.get_engine_info().is_debug)
local settings = query:get_debug_settings()
```

`detour.get` accepts a component URL in the caller's collection. It reuses the
component's query/crowd instead of loading a second mesh. The component frees
its data when its game object is deleted; do not call `query:delete()` on this
handle. Handles are checked after component deletion or resource hot reload;
after a reload obtain a new handle and recreate the crowd. Independent components
have independent query filters and crowds, even when sharing a resource.

Path input/output and crowd positions/velocities use world coordinates, including
the game object's and component's transforms. Crowd radii, speeds and search
extents use mesh-local units; prefer unit scale for navigation components.
`height-offset` changes visualization only, never pathfinding coordinates.
Standalone `detour.init(binary_data)` remains available for manually owned meshes.

## Runtime NavMesh debug rendering

The example enables debug rendering in debug builds; press **F1** to hide or
show it. All display settings come from `example/level.navmesh`, matching the
editor preview. X Ray off uses scene depth; X Ray on draws through geometry.
Hold the **middle mouse button** and
drag to orbit the camera around its initial ground-plane focus point. The
distance stays fixed, and vertical rotation is limited to prevent flipping.

The geometry comes from upstream `duDebugDrawNavMesh` on the same loaded
`dtNavMesh` used for pathfinding. It is not read from the level's visual model.

The example uses `example/navmesh.render`, based on the default renderer with
two additional NavMesh passes. For a custom renderer, require `detour.debug`,
call `navmesh_debug.init(self)` in `init`, and call
`navmesh_debug.draw(self, world_draw_options)` after opaque geometry while the
world camera is active. This draws surfaces and edges with alpha blending,
then the X Ray group without depth testing. Declare both
`/detour/resources/navmesh.material` and `navmesh_xray.material` as materials
in your `.render` file, as the example does, so Bob includes them and their
shaders in the game archive. A default renderer without these passes will
not draw the native component's debug geometry.

`query:get_debug_lines([flags [, y_offset]])` remains a low-level line-only
alternative. For component handles it uses component color, Show Edges,
Height Offset and world transform. It cannot draw filled surfaces or control
depth testing; use the native rendering passes for all component properties.
Recast generation and TileCache mutation still need additional Lua bindings
before they can be called from game scripts.


![image](https://github.com/abadonna/defold-detour/blob/main/detour.gif)
