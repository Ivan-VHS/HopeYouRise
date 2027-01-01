# HopeYouRise implementation status

The status below separates source presence from build/target qualification.

| Capability | Current evidence | Status |
|---|---|---|
| C17 world/entity lifecycle and Q16.16 fixed-step simulation | engine/hyr/src/hyr.c, test_hyr.c | Implemented in source; CI result must be checked per commit |
| CPU ARGB8888 reference rendering and render-plus algorithms | render.c, render_plus.c, native tests | Implemented in source; not a GPU backend |
| Scene serialization and transform edit history | scene.c, hyr_scene.h | Implemented in source |
| 2D collision/physics foundations | collision.c, physics.c | Limited AABB foundations; not complete rigid-body physics |
| 3D math, clipping, raster and lighting helpers | render_plus.c, hyr_render_plus.h | CPU helper algorithms; not a production 3D renderer |
| Animation timeline | animation.c, hyr_animation.h | Tick-based clip player; not a full animation graph or skeletal system |
| Editor C ABI | hyr_editor_bridge.h, editor_bridge.c, test_editor_bridge.c | Added; exact branch CI must pass |
| C# / Avalonia authoring shell | editor/HyrEditor/ | First integrated editor slice; native load/build and UI workflows require CI/runtime validation |
| Asset import and streaming | bounded BMP/texture registration only | Partial; package cooker, async streaming and transactional hot reload remain open |
| GPU hardware rendering | no qualified Vulkan/D3D12/Metal/WebGPU provider | Not implemented |
| Audio runtime | intentionally excluded from HYR | VentuSample owns DSP/assets/mixing; Duck owns device output lifecycle |
| Online transport and matchmaking | packet/replay primitives only | Not production authenticated networking |

## Local commands

~~~
cmake -S engine/hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
dotnet build editor/HyrEditor/HyrEditor.csproj -c Release
~~~

Do not promote a row to verified until the exact workflow and target evidence are available.
