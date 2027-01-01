using System.Reflection;
using System.Runtime.InteropServices;

namespace HopeYouRise.Editor.Native;

[StructLayout(LayoutKind.Sequential)]
internal readonly struct HyrHandle
{
    public readonly ulong WorldId;
    public readonly uint Index;
    public readonly uint Generation;

    public HyrHandle(ulong worldId, uint index, uint generation)
    {
        WorldId = worldId;
        Index = index;
        Generation = generation;
    }
}

[StructLayout(LayoutKind.Sequential)]
internal readonly struct HyrTransform
{
    public readonly int X;
    public readonly int Y;
    public readonly int SX;
    public readonly int SY;

    public HyrTransform(int x, int y, int sx, int sy)
    {
        X = x;
        Y = y;
        SX = sx;
        SY = sy;
    }
}

[StructLayout(LayoutKind.Sequential)]
internal struct HyrSprite
{
    public uint Color;
    public int Width;
    public int Height;
    public int Layer;
    public uint TextureIndex;
    public uint TextureGeneration;
    public uint SourceX;
    public uint SourceY;
    public uint SourceWidth;
    public uint SourceHeight;
}


[StructLayout(LayoutKind.Sequential)]
internal struct HyrParticleConfig
{
    public int OriginXQ16;
    public int OriginYQ16;
    public int OriginJitterXQ16;
    public int OriginJitterYQ16;
    public int VelocityXMinQ16;
    public int VelocityXMaxQ16;
    public int VelocityYMinQ16;
    public int VelocityYMaxQ16;
    public int GravityXQ16;
    public int GravityYQ16;
    public int SizeMinQ16;
    public int SizeMaxQ16;
    public uint LifetimeMinTicks;
    public uint LifetimeMaxTicks;
    public uint ColorArgb;
    public short Layer;
    public ushort Reserved;
}

[StructLayout(LayoutKind.Sequential)]
internal struct HyrVfxEmitterConfig
{
    public HyrParticleConfig Particle;
    public uint ParticlesPerSecondQ16;
    public int WidthQ16;
    public int HeightQ16;
    public int RadiusQ16;
    public byte Shape;
    public byte Enabled;
    public ushort Reserved;
}

[StructLayout(LayoutKind.Sequential)]
internal struct HyrVfxInfo
{
    public ulong Tick;
    public uint ActiveParticles;
    public uint ActiveEmitters;
    public uint DroppedParticles;
    public byte ProviderAttached;
    public byte ProviderEnabled;
    private ushort _reserved;
}

[StructLayout(LayoutKind.Sequential)]
internal struct HyrEditorSessionInfo
{
    public ulong WorldId;
    public ulong Tick;
    public uint TickHz;
    public uint EntityCount;
}

[StructLayout(LayoutKind.Sequential)]
internal struct HyrEditorEntityInfo
{
    public uint Index;
    public uint Generation;
    public uint Flags;
    public HyrTransform Transform;
    public HyrSprite Sprite;
}

[StructLayout(LayoutKind.Sequential)]
internal struct HyrCamera
{
    public int X;
    public int Y;
    public int Zoom;

    public HyrCamera(int x, int y, int zoom)
    {
        X = x;
        Y = y;
        Zoom = zoom;
    }
}

[StructLayout(LayoutKind.Sequential)]
internal struct HyrReport
{
    public uint Steps;
    public ulong Tick;
    public ulong Backlog;
}

[StructLayout(LayoutKind.Sequential)]
internal struct HyrPhysicsReport
{
    public uint CandidatePairs;
    public uint ResolvedContacts;
    public int MaximumPenetrationQ16;
}

internal static class HyrNative
{
    private const string Library = "hyr_editor_bridge";

    static HyrNative()
    {
        NativeLibrary.SetDllImportResolver(typeof(HyrNative).Assembly, ResolveLibrary);
    }

    private static IntPtr ResolveLibrary(
        string libraryName,
        Assembly assembly,
        DllImportSearchPath? searchPath)
    {
        if (!string.Equals(libraryName, Library, StringComparison.Ordinal))
        {
            return IntPtr.Zero;
        }

        var names = OperatingSystem.IsWindows()
            ? new[] { "hyr_editor_bridge.dll" }
            : OperatingSystem.IsMacOS()
                ? new[] { "libhyr_editor_bridge.dylib" }
                : new[] { "libhyr_editor_bridge.so" };

        var baseDirectory = AppContext.BaseDirectory;
        var candidates = names.SelectMany(name => new[]
        {
            Path.Combine(baseDirectory, "native", name),
            Path.Combine(baseDirectory, name),
            Path.Combine(baseDirectory, "..", "..", "..", "native", name)
        });

        foreach (var candidate in candidates)
        {
            if (File.Exists(candidate) && NativeLibrary.TryLoad(candidate, out var handle))
            {
                return handle;
            }
        }

        var overridePath = Environment.GetEnvironmentVariable("HYR_NATIVE_LIBRARY");
        if (!string.IsNullOrWhiteSpace(overridePath) &&
            NativeLibrary.TryLoad(overridePath, out var overrideHandle))
        {
            return overrideHandle;
        }

        return IntPtr.Zero;
    }

    [DllImport(Library, EntryPoint = "hyr_editor_bridge_abi_version", CallingConvention = CallingConvention.Cdecl)]
    internal static extern uint AbiVersion();

    [DllImport(Library, EntryPoint = "hyr_editor_session_create", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int SessionCreate(ulong worldId, uint tickHz, out IntPtr session);

    [DllImport(Library, EntryPoint = "hyr_editor_session_destroy", CallingConvention = CallingConvention.Cdecl)]
    internal static extern void SessionDestroy(IntPtr session);

    [DllImport(Library, EntryPoint = "hyr_editor_new_scene", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int NewScene(IntPtr session);

    [DllImport(Library, EntryPoint = "hyr_editor_session_info", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int SessionInfo(IntPtr session, out HyrEditorSessionInfo info);

    [DllImport(Library, EntryPoint = "hyr_editor_entity_create", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int EntityCreate(
        IntPtr session, int x, int y, int width, int height, int layer, uint color, out HyrHandle handle);

    [DllImport(Library, EntryPoint = "hyr_editor_entity_destroy", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int EntityDestroy(IntPtr session, HyrHandle handle);

    [DllImport(Library, EntryPoint = "hyr_editor_entity_select", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int EntitySelect(IntPtr session, HyrHandle handle);

    [DllImport(Library, EntryPoint = "hyr_editor_entity_transform", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int EntityTransform(IntPtr session, HyrTransform transform);

    [DllImport(Library, EntryPoint = "hyr_editor_entity_snapshot", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int EntitySnapshot(IntPtr session, HyrHandle handle, out HyrEditorEntityInfo info);

    [DllImport(Library, EntryPoint = "hyr_editor_entity_list", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int EntityList(
        IntPtr session, IntPtr entities, UIntPtr capacity, out UIntPtr required);

    [DllImport(Library, EntryPoint = "hyr_editor_vfx_emit_burst", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int VfxEmitBurst(IntPtr session, ref HyrVfxEmitterConfig config, uint count);

    [DllImport(Library, EntryPoint = "hyr_editor_vfx_stream_start", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int VfxStreamStart(IntPtr session, ref HyrVfxEmitterConfig config);

    [DllImport(Library, EntryPoint = "hyr_editor_vfx_stream_stop", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int VfxStreamStop(IntPtr session);

    [DllImport(Library, EntryPoint = "hyr_editor_vfx_get_info", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int VfxGetInfo(IntPtr session, out HyrVfxInfo info);

    [DllImport(Library, EntryPoint = "hyr_editor_vfx_clear", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int VfxClear(IntPtr session);

    [DllImport(Library, EntryPoint = "hyr_editor_undo", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Undo(IntPtr session);

    [DllImport(Library, EntryPoint = "hyr_editor_redo", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Redo(IntPtr session);

    [DllImport(Library, EntryPoint = "hyr_editor_scene_save", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int SceneSave(
        IntPtr session, IntPtr output, UIntPtr capacity, out UIntPtr required);

    [DllImport(Library, EntryPoint = "hyr_editor_scene_load", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int SceneLoad(IntPtr session, IntPtr encoded, UIntPtr encodedBytes);

    [DllImport(Library, EntryPoint = "hyr_editor_advance", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Advance(
        IntPtr session, ulong elapsedNs, uint maxSteps,
        out HyrReport report, out HyrPhysicsReport physicsReport);

    [DllImport(Library, EntryPoint = "hyr_editor_render", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Render(
        IntPtr session, IntPtr pixels, UIntPtr bufferBytes,
        uint width, uint height, uint pitchPixels,
        HyrCamera camera, uint clearArgb);

    internal static void Ensure(int status, string operation)
    {
        if (status == 0) return;

        var name = status switch
        {
            1 => "HYR_INVALID",
            2 => "HYR_CAPACITY",
            3 => "HYR_STALE",
            4 => "HYR_BUFFER_SMALL",
            5 => "HYR_OVERFLOW",
            6 => "HYR_BUSY",
            _ => $"HYR_STATUS_{status}"
        };

        throw new InvalidOperationException($"{operation} failed: {name}.");
    }
}

internal sealed class HyrEditorSession : IDisposable
{
    private IntPtr _handle;

    public HyrEditorSession(ulong worldId, uint tickHz)
    {
        if (HyrNative.AbiVersion() != 3u)
        {
            throw new InvalidOperationException("Unsupported HYR editor bridge ABI version.");
        }

        HyrNative.Ensure(HyrNative.SessionCreate(worldId, tickHz, out _handle), "Create session");
        if (_handle == IntPtr.Zero)
        {
            throw new InvalidOperationException("HYR returned an empty session handle.");
        }
    }

    public HyrEditorSessionInfo GetInfo()
    {
        HyrNative.Ensure(HyrNative.SessionInfo(Handle, out var info), "Read session");
        return info;
    }

    public HyrHandle CreateEntity(int x, int y, int width, int height, int layer, uint color)
    {
        HyrNative.Ensure(
            HyrNative.EntityCreate(Handle, x, y, width, height, layer, color, out var entity),
            "Create entity");
        return entity;
    }

    public void Destroy(HyrHandle handle) =>
        HyrNative.Ensure(HyrNative.EntityDestroy(Handle, handle), "Destroy entity");

    public void Select(HyrHandle handle) =>
        HyrNative.Ensure(HyrNative.EntitySelect(Handle, handle), "Select entity");

    public void Transform(HyrTransform transform) =>
        HyrNative.Ensure(HyrNative.EntityTransform(Handle, transform), "Apply transform");

    public HyrEditorEntityInfo Snapshot(HyrHandle handle)
    {
        HyrNative.Ensure(HyrNative.EntitySnapshot(Handle, handle, out var info), "Read entity");
        return info;
    }

    public HyrEditorEntityInfo[] GetEntities()
    {
        var status = HyrNative.EntityList(Handle, IntPtr.Zero, UIntPtr.Zero, out var required);
        var count = checked((int)required.ToUInt64());
        if (status != 0 && !(status == 4 && count > 0))
        {
            HyrNative.Ensure(status, "Count entities");
        }

        if (count == 0) return Array.Empty<HyrEditorEntityInfo>();

        var itemSize = Marshal.SizeOf<HyrEditorEntityInfo>();
        var memory = Marshal.AllocHGlobal(checked(itemSize * count));
        try
        {
            HyrNative.Ensure(
                HyrNative.EntityList(Handle, memory, new UIntPtr((uint)count), out required),
                "List entities");

            var entities = new HyrEditorEntityInfo[count];
            for (var index = 0; index < count; ++index)
            {
                var address = IntPtr.Add(memory, checked(index * itemSize));
                entities[index] = Marshal.PtrToStructure<HyrEditorEntityInfo>(address);
            }

            return entities;
        }
        finally
        {
            Marshal.FreeHGlobal(memory);
        }
    }

    public void EmitVfxBurst(HyrVfxEmitterConfig config, uint count) =>
        HyrNative.Ensure(HyrNative.VfxEmitBurst(Handle, ref config, count), "Emit VFX burst");

    public void StartVfxStream(HyrVfxEmitterConfig config) =>
        HyrNative.Ensure(HyrNative.VfxStreamStart(Handle, ref config), "Start VFX stream");

    public void StopVfxStream() =>
        HyrNative.Ensure(HyrNative.VfxStreamStop(Handle), "Stop VFX stream");

    public HyrVfxInfo GetVfxInfo()
    {
        HyrNative.Ensure(HyrNative.VfxGetInfo(Handle, out var info), "Read VFX status");
        return info;
    }

    public void ClearVfx() => HyrNative.Ensure(HyrNative.VfxClear(Handle), "Clear VFX");

    public void Undo() => HyrNative.Ensure(HyrNative.Undo(Handle), "Undo");
    public void Redo() => HyrNative.Ensure(HyrNative.Redo(Handle), "Redo");
    public void NewScene() => HyrNative.Ensure(HyrNative.NewScene(Handle), "Create scene");

    public void Advance(ulong elapsedNs, uint maxSteps)
    {
        HyrNative.Ensure(
            HyrNative.Advance(Handle, elapsedNs, maxSteps, out _, out _),
            "Advance simulation");
    }

    public void Render(
        IntPtr pixels, ulong bufferBytes, uint width, uint height,
        uint pitchPixels, HyrCamera camera, uint clearArgb)
    {
        HyrNative.Ensure(
            HyrNative.Render(
                Handle, pixels, new UIntPtr(bufferBytes),
                width, height, pitchPixels, camera, clearArgb),
            "Render viewport");
    }

    public byte[] SaveScene()
    {
        var status = HyrNative.SceneSave(Handle, IntPtr.Zero, UIntPtr.Zero, out var required);
        if (status != 4)
        {
            HyrNative.Ensure(status, "Measure scene");
        }

        var length = checked((int)required.ToUInt64());
        var memory = Marshal.AllocHGlobal(length);
        try
        {
            HyrNative.Ensure(
                HyrNative.SceneSave(Handle, memory, new UIntPtr((uint)length), out required),
                "Save scene");

            var bytes = new byte[length];
            Marshal.Copy(memory, bytes, 0, length);
            return bytes;
        }
        finally
        {
            Marshal.FreeHGlobal(memory);
        }
    }

    public void LoadScene(byte[] bytes)
    {
        ArgumentNullException.ThrowIfNull(bytes);
        if (bytes.Length == 0 || bytes.Length > 65_536)
        {
            throw new ArgumentOutOfRangeException(nameof(bytes), "Scene input is outside the editor's bounded size.");
        }

        var memory = Marshal.AllocHGlobal(bytes.Length);
        try
        {
            Marshal.Copy(bytes, 0, memory, bytes.Length);
            HyrNative.Ensure(
                HyrNative.SceneLoad(Handle, memory, new UIntPtr((uint)bytes.Length)),
                "Load scene");
        }
        finally
        {
            Marshal.FreeHGlobal(memory);
        }
    }

    private IntPtr Handle => _handle != IntPtr.Zero
        ? _handle
        : throw new ObjectDisposedException(nameof(HyrEditorSession));

    public void Dispose()
    {
        var handle = Interlocked.Exchange(ref _handle, IntPtr.Zero);
        if (handle != IntPtr.Zero)
        {
            HyrNative.SessionDestroy(handle);
        }
    }
}
