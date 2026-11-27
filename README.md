# Defold native extension for Recast Navigation
[https://recastnav.com](https://recastnav.com)

Contains the unmodified Recast Navigation v1.6.0 library modules: Recast,
Detour, DetourCrowd, DetourTileCache and DebugUtils. See
[detour/UPSTREAM.md](detour/UPSTREAM.md) for the pinned commit and layout.
Idea is to use Recast Demo to build and test navigation mesh, import it into custom resources, then load and use inside Defold for path searching.

[Online NavMesh Generator](https://navmesh.isaacmason.com/editor)

## Build and run from PyCharm (Windows)

Open the project folder in PyCharm and select **Defold Build & Run** in the
run configuration list, then press **Shift+F10**. **Defold Build** only builds
the project. These shared configurations are stored in `.run/`.

`tools/defold.ps1` uses the installed Defold's bundled JDK and Bob builder,
builds a debug version in `build/pycharm`, and launches the native-extension
engine produced by Bob. The Defold editor does not need to be open. Close
the game window to finish the run; build errors appear in PyCharm's console.
The first native-extension build requires access to Defold's build service.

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
