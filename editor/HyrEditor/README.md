# HopeYouRise Studio — editor shell

The editor is a C# / Avalonia desktop application over the existing C17 HYR runtime. It does not embed a second simulation engine.

## Toolchain

- .NET 10 SDK
- CMake 3.16+
- A C17 compiler
- Avalonia 12.2.2 packages, restored by NuGet

## Build the native runtime and editor ABI

From the repository root:

~~~
cmake -S engine/hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
~~~

Place the produced shared library in the editor output's native directory:

- Windows: hyr_editor_bridge.dll
- Linux: libhyr_editor_bridge.so
- macOS: libhyr_editor_bridge.dylib

Then build and run the desktop editor:

~~~
dotnet restore editor/HyrEditor/HyrEditor.csproj
dotnet build editor/HyrEditor/HyrEditor.csproj -c Release
dotnet run --project editor/HyrEditor/HyrEditor.csproj
~~~

For local development, the native library may be selected explicitly with the HYR_NATIVE_LIBRARY environment variable.

## Implemented editor path

The current vertical slice connects the scene hierarchy, sprite creation/deletion, Q16.16 transform editing, undo/redo, fixed-step play/pause, CPU ARGB8888 viewport rendering and versioned scene save/load to the native bridge.

The VFX tab calls the same C17 native bridge (ABI v3) and provides bounded burst authoring for point, rectangle, horizontal/vertical line and circle emitters. It exposes particle count, spawn location, size, lifetime and gravity, plus start/stop controls for a continuous Q16.16 emitter with an authored rate per second. Live active-particle, emitter and dropped-particle counters remain visible. The preview is rendered into the CPU viewport. Preview effects are intentionally separate from the serialized scene and are reset on scene load/new-scene; the editor does not own a second simulation state.

Scene file operations happen in the C# host. The native engine receives bounded byte buffers and caller-owned pixel memory; it does not discover paths, open windows, access devices or start audio.

The Assets panel remains a status/inspection surface until the bounded asset package cooker and streaming path are implemented. The Audio tab documents the VentuSample handoff; no mixer or DSP implementation is linked into HYR.
