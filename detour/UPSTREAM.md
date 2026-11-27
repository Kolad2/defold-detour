# Recast Navigation sources

Upstream: https://github.com/recastnavigation/recastnavigation

Release: **v1.6.0**

Commit: `6dc1667f580357e8a2154c28b7867bea7e8ad3a7`

The complete `Recast`, `Detour`, `DetourCrowd`, `DetourTileCache` and
`DebugUtils` module directories are copied into `src/recastnavigation/`,
including their original `Include`, `Source` and `CMakeLists.txt` files.
These upstream files are unmodified. The upstream zlib license is preserved
at `src/recastnavigation/License.txt` and in source headers.

Defold compiles the module sources recursively under `src`; `ext.manifest`
specifies their original header directories. CMake is not used by this build.
With the tested Defold 1.14.0 SDK, `includes` entries are passed relative to
the server job directory, hence the `upload/detour/` prefix in the manifest.
If renaming or relocating the extension folder, update those entries too.
RecastDemo, its UI dependencies and upstream tests are not runtime libraries
and are not included in the extension.

Defold-specific code lives outside the upstream directory:

- `src/detour.cpp`: Lua API, mesh loading, query and crowd integration.
- `src/navmesh_debug.cpp` and `.h`: upstream `duDebugDraw` adapter.
- `src/navmesh_preview_component.cpp`: runtime marker for the editor preview.
- `pluginsrc/navmesh_preview.cpp`: editor JNI adapter using the same upstream sources.
- `editor/` and Java files in `pluginsrc/`: Defold resource/editor integration.

The prebuilt editor library in `plugins/lib/x86_64-win32` is a separate build
of the shared upstream sources, not a second source tree. See `editor/README.md`
for its host-platform requirements and rebuild procedure.

The new modules are available to C++ code; their complete APIs are not
automatically exposed to Lua. Existing query/crowd methods remain available,
with `get_debug_lines` added for runtime visualization.

When updating, replace all five modules from the same upstream release,
update the commit here, and check the example's existing `assets/navmesh.bin`
before accepting the update. Do not patch upstream files for Defold integration.
