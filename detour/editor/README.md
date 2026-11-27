# NavMesh editor component

Tested with Defold **1.14.1**, Windows x86-64. The extension lives in the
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
- `source/editor/navmesh_preview.cpp`: JNI bridge to upstream Detour/DebugUtils.
- `source/editor/com/defold/navmesh/NavMeshPreview.java`: loads the host library.
- `source/editor/com/dynamo/bob/pipeline/NavMeshBuilder.java`: Bob resource builder.
- `plugins/share/navmesh-editor.jar`: prebuilt Java plugin.
- `plugins/lib/x86_64-win32/navmesh_editor.dll`: prebuilt Windows editor library.
- `source/runtime/navmesh_preview_component.cpp`: runtime marker type.

The root CMake project builds the unmodified upstream sources in
`detour/source/recastnavigation` into a single static `recast` archive. The game
package receives that archive, and the editor JNI DLL links the very same
CMake target. Only `source/editor/navmesh_preview.cpp` is compiled for the DLL;
there is no second compilation of upstream sources for the editor. The two
processes still have separate copies of the statically linked machine code.

On Windows, `detour_package` builds and publishes the core library, separate
`detour_runtime.lib`, headers, JNI DLL, and Java JAR together. The runtime
archive contains the Lua API and game resource/component code, compiled
against the installed Defold SDK; it contains neither upstream nor JNI objects.
Clojure UI code stays as source, loaded by the
editor. Defold's own Build does **not** invoke CMake, so run `detour_package`
after editing native or Java code.

The supplied editor binary supports Windows x86-64. Other editor hosts need
their own JNI library (`.so`/`.dylib`) built from the same adapter and upstream
sources. This host limitation does not limit the game's target platforms.
Restart the editor after replacing a JAR or native editor library. Clojure
plugins use editor internals; check compatibility when upgrading Defold.

### Building from CLion

Use the repository's **windows-release** or **windows-debug** CMake preset and
build **detour_package**. See [setup and commands](../../README.md#build-the-native-library-and-editor-plugin-with-clion).
The presets enable `DETOUR_BUILD_EDITOR` and use the **Visual Studio** toolchain.
The DLL links the game's MSVC-ABI archive and uses the static release CRT
(`/MT`) with `_ITERATOR_DEBUG_LEVEL=0`, matching the game library. MinGW is no
longer used for this plugin build.

CMake discovers the Defold installation (`DETOUR_DEFOLD_DIR`), JNI headers
(`DETOUR_JNI_HOME`, or the installed CLion JBR), and a full Java runtime from
that JDK/JBR (`DETOUR_EDITOR_JAVA`). The latter needs `java.compiler`, which
the trimmed editor runtime does not have. The pinned ECJ 3.43.0 compiler is
downloaded into the ignored build cache when missing (`DETOUR_ECJ_JAR` can
point to an existing copy). It reads the installed Defold API JAR and emits
Java 21 classes. The Java archive contains only the two plugin classes, not
ECJ or the editor API. No Java tools or JNI headers are needed by game users.

Targets `navmesh_editor` and `navmesh_editor_java` can be built individually
for development, but `detour_package` publishes the results to `plugins`.
Android presets disable the host plugin build and leave the Windows plugin
artifacts intact. Rebuild the Windows package for editor changes.

### What reaches the game

`plugins/lib/.../navmesh_editor.dll`, `plugins/share/navmesh-editor.jar`, and
`editor/src/navmesh.clj` are editor/build-time artifacts. They are not runtime
dependencies and are not bundled as game resources by this example. In
particular, the native JNI adapter is not part of `recast.lib` or `detour_runtime.lib`.
The Java resource builder is required while compiling `.navmesh` resources;
its output is the small `.navmeshc` marker, not Java code.

The native `.navmeshc` resource/component handler under `detour/source/runtime`
does ship in the custom engine through `detour_runtime.lib` because collections
reference that component. It has no
editor rendering or JNI dependency. If runtime loading is later implemented
in this component, that runtime loader must remain in the game; editor preview
and resource compilation will still be separate concerns.
