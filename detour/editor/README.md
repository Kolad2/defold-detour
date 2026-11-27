# NavMesh editor component

Tested with Defold **1.14.0**, Windows x86-64. The extension lives in the
project; no changes to the installed editor are needed.

## Use

Open `example/example.collection`. Its `navmesh_preview` game object references
`example/level.navmesh`, which reads the existing `/assets/navmesh.bin`.
You can also open the `.navmesh` file by itself to inspect only the navigation surface.

To add another preview, create a **NavMesh** resource in Assets, set **Source**
to a RecastDemo `.bin`, and add that resource as a component to a game object.

- **Source**: RecastDemo MSET v1, Detour tile version 7, little-endian,
  32-bit polygon references (the format used by this extension).
- **Color**: shared tint for the surface and edges.
- **Show Surface / Show Edges**: independently toggle filled triangles and lines.
- **Surface Opacity**: multiplier for the filled surface's alpha, from 0 to 1.
- **Height Offset**: visual Y offset to avoid overlap with the floor; default 0.03.
- **X Ray**: draw through the level geometry. Disabled by default.

The preview follows its game object's and component's transforms. These are
display transforms only: they do not transform the NavMesh loaded by game scripts.
Changes to the source file refresh the preview when Defold synchronizes resources.
Missing, truncated, and incompatible source files report errors on the component.

No `.buffer` or `.glb` is generated. The native editor bridge loads the actual
NavMesh through Detour and calls upstream `duDebugDrawNavMesh`. The editor draws
its triangles and lines. Off-mesh connections are included in the line view;
all lines use the selected tint rather than upstream's per-primitive colors.

## Editor and runtime are separate

This component is an **editor preview**, not a new navigation controller.
Building it produces a four-byte `.navmeshc` marker. The marker component has
no runtime drawing or update callbacks. The example continues to load the
NavMesh and update the crowd through its existing Lua script. Source `.bin`
files used by `sys.load_resource` still need `project.custom_resources` as before.

Both the editor build pipeline and Bob support `.navmesh`. The editor-only
DLL and JAR are not runtime dependencies of the exported game.

## Files and rebuilds

- `editor/src/navmesh.clj`: resource registration, properties, scene rendering.
- `editor/resources/templates/template.navmesh`: defaults for new resources.
- `pluginsrc/navmesh_preview.cpp`: JNI bridge to upstream Detour/DebugUtils.
- `pluginsrc/com/defold/navmesh/NavMeshPreview.java`: loads the host library.
- `pluginsrc/com/dynamo/bob/pipeline/NavMeshBuilder.java`: Bob resource builder.
- `plugins/share/navmesh-editor.jar`: prebuilt Java plugin.
- `plugins/lib/x86_64-win32/navmesh_editor.dll`: prebuilt Windows editor library.
- `src/navmesh_preview_component.cpp`: runtime marker type.

The same unmodified upstream source tree in the repository's
`external/recastnavigation` is used by both builds. Its code is compiled into
the game's static `recast` library and separately into the editor DLL, because
they run in separate processes. Editing shared upstream source requires
rebuilding both. The root CMake `detour_package` target updates only the game
library and headers. Defold's game build does **not** automatically rebuild
the files under `plugins`.

The supplied editor binary supports Windows x86-64. Other editor hosts need
their own JNI library (`.so`/`.dylib`) built from the same adapter and upstream
sources. This host limitation does not limit the game's target platforms.
Restart the editor after replacing a JAR or native editor library. Clojure
plugins use editor internals; check compatibility when upgrading Defold.

### Rebuilding the Windows editor plugin

Use a C++11 compiler with JNI headers, a full JDK 25+ (matching Defold 1.14's
Java API), and the installed Defold editor JAR. Compile these native sources:

```text
pluginsrc/navmesh_preview.cpp
../external/recastnavigation/Detour/Source/*.cpp
../external/recastnavigation/DetourTileCache/Source/*.cpp
../external/recastnavigation/DebugUtils/Source/DebugDraw.cpp
../external/recastnavigation/DebugUtils/Source/DetourDebugDraw.cpp
```

Include the corresponding `Detour`, `DetourTileCache`, `DebugUtils`, and `Recast`
`Include` directories, plus the JDK's `include` and `include/win32` directories.
Produce `plugins/lib/x86_64-win32/navmesh_editor.dll`. The supplied binary uses
MinGW with `-std=c++11 -O2 -shared -static -static-libgcc -static-libstdc++`, so
the editor does not need the compiler's runtime DLLs on PATH.

Compile both Java files with `javac --release 21 -cp <defold-editor.jar> -d <classes>`
and package the `com` directory using `jar --create --file plugins/share/navmesh-editor.jar -C <classes> com`.
The plugin itself uses Java 21 bytecode; a recent compiler is needed to read the
Java 25 Bob classes. Eclipse ECJ 3.43 with `-21 -proc:none` is an alternative
compiler (and was used for the supplied JAR).

The local build helper used for this checkout is
`D:\Defold\sandbox\build-navmesh-editor.ps1`; all temporary build/test scripts
and compiler downloads are kept in that sandbox.
