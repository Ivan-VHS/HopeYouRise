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
internal struct HyrScene3DInfo
{
    public ulong SceneId;
    public uint TickHz;
    public uint EntityCount;
    public uint MaterialCount;
}

[StructLayout(LayoutKind.Sequential)]
internal struct HyrScene3DTransform
{
    public float PositionX, PositionY, PositionZ;
    public float RotationX, RotationY, RotationZ, RotationW;
    public float ScaleX, ScaleY, ScaleZ;

    public static HyrScene3DTransform Identity => new()
    {
        RotationW = 1.0f,
        ScaleX = 1.0f,
        ScaleY = 1.0f,
        ScaleZ = 1.0f
    };
}

[StructLayout(LayoutKind.Sequential)]
internal struct HyrScene3DMeshComponent
{
    public ulong MeshAsset;
    public uint MaterialIndex;
    public uint Flags;
}

[StructLayout(LayoutKind.Sequential)]
internal struct HyrScene3DCameraComponent
{
    public float VerticalFovRadians;
    public float NearPlane;
    public float FarPlane;
    public float Exposure;
    public uint Flags;
}

[StructLayout(LayoutKind.Sequential)]
internal struct HyrScene3DLightComponent
{
    public uint Type;
    public float ColorR, ColorG, ColorB;
    public float Intensity;
    public float Range;
    public float InnerConeRadians;
    public float OuterConeRadians;
}

[StructLayout(LayoutKind.Sequential)]
internal struct HyrScene3DRigidBodyComponent
{
    public uint Shape;
    public uint Motion;
    public float HalfExtentX, HalfExtentY, HalfExtentZ;
    public float Radius;
    public float HalfHeight;
    public float Mass;
    public float Friction;
    public float Restitution;
    public float LinearDamping;
    public float AngularDamping;
    public uint Flags;
}

[StructLayout(LayoutKind.Sequential)]
internal struct HyrScene3DMaterial
{
    public float BaseColorR, BaseColorG, BaseColorB, BaseColorA;
    public float EmissiveR, EmissiveG, EmissiveB;
    public float Metallic;
    public float Roughness;
    public float NormalScale;
    public ulong BaseColorTexture;
    public ulong NormalTexture;
    public ulong MetallicRoughnessTexture;
    public ulong EmissiveTexture;
    public uint Flags;

    public static HyrScene3DMaterial Default => new()
    {
        BaseColorR = 0.72f,
        BaseColorG = 0.78f,
        BaseColorB = 0.92f,
        BaseColorA = 1.0f,
        Metallic = 0.05f,
        Roughness = 0.42f,
        NormalScale = 1.0f
    };
}

[StructLayout(LayoutKind.Sequential)]
internal struct HyrScene3DEntity
{
    public ulong Id;
    public ulong ParentId;
    public uint Generation;
    public uint Flags;
    public uint ComponentMask;
    public HyrScene3DTransform Transform;
    public HyrScene3DMeshComponent Mesh;
    public HyrScene3DCameraComponent Camera;
    public HyrScene3DLightComponent Light;
    public HyrScene3DRigidBodyComponent RigidBody;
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

    [DllImport(Library, EntryPoint = "hyr_editor_undo", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Undo(IntPtr session);

    [DllImport(Library, EntryPoint = "hyr_editor_redo", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Redo(IntPtr session);

    [DllImport(Library, EntryPoint = "hyr_editor_scene_save", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int SceneSave(
        IntPtr session, IntPtr output, UIntPtr capacity, out UIntPtr required);

    [DllImport(Library, EntryPoint = "hyr_editor_scene_load", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int SceneLoad(IntPtr session, IntPtr encoded, UIntPtr encodedBytes);


    [DllImport(Library, EntryPoint = "hyr_editor_scene3d_info", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Scene3DInfo(IntPtr session, out HyrScene3DInfo info);

    [DllImport(Library, EntryPoint = "hyr_editor_scene3d_reset", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Scene3DReset(IntPtr session);

    [DllImport(Library, EntryPoint = "hyr_editor_scene3d_history_status", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Scene3DHistoryStatus(
        IntPtr session, out uint canUndo, out uint canRedo);

    [DllImport(Library, EntryPoint = "hyr_editor_scene3d_undo", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Scene3DUndo(IntPtr session);

    [DllImport(Library, EntryPoint = "hyr_editor_scene3d_redo", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Scene3DRedo(IntPtr session);

    [DllImport(Library, EntryPoint = "hyr_editor_scene3d_entity_list", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Scene3DEntityList(
        IntPtr session, IntPtr entities, UIntPtr capacity, out UIntPtr required);

    [DllImport(Library, EntryPoint = "hyr_editor_scene3d_entity_create", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Scene3DEntityCreate(
        IntPtr session, ulong parentId, ref HyrScene3DTransform transform, out ulong entityId);

    [DllImport(Library, EntryPoint = "hyr_editor_scene3d_entity_set_transform", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Scene3DEntitySetTransform(
        IntPtr session, ulong entityId, ref HyrScene3DTransform transform);

    [DllImport(Library, EntryPoint = "hyr_editor_scene3d_entity_set_mesh", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Scene3DEntitySetMesh(
        IntPtr session, ulong entityId, ref HyrScene3DMeshComponent mesh);

    [DllImport(Library, EntryPoint = "hyr_editor_scene3d_entity_set_camera", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Scene3DEntitySetCamera(
        IntPtr session, ulong entityId, ref HyrScene3DCameraComponent camera);

    [DllImport(Library, EntryPoint = "hyr_editor_scene3d_entity_set_light", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Scene3DEntitySetLight(
        IntPtr session, ulong entityId, ref HyrScene3DLightComponent light);

    [DllImport(Library, EntryPoint = "hyr_editor_scene3d_entity_set_rigid_body", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Scene3DEntitySetRigidBody(
        IntPtr session, ulong entityId, ref HyrScene3DRigidBodyComponent rigidBody);

    [DllImport(Library, EntryPoint = "hyr_editor_scene3d_entity_clear_component", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Scene3DEntityClearComponent(
        IntPtr session, ulong entityId, uint componentBit);

    [DllImport(Library, EntryPoint = "hyr_editor_scene3d_entity_remove", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Scene3DEntityRemove(IntPtr session, ulong entityId);

    [DllImport(Library, EntryPoint = "hyr_editor_scene3d_material_list", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Scene3DMaterialList(
        IntPtr session, IntPtr materials, UIntPtr capacity, out UIntPtr required);

    [DllImport(Library, EntryPoint = "hyr_editor_scene3d_material_put", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Scene3DMaterialPut(
        IntPtr session, uint materialIndex, ref HyrScene3DMaterial material, out uint outIndex);

    [DllImport(Library, EntryPoint = "hyr_editor_scene3d_save", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Scene3DSave(
        IntPtr session, IntPtr output, UIntPtr capacity, out UIntPtr required);

    [DllImport(Library, EntryPoint = "hyr_editor_scene3d_load", CallingConvention = CallingConvention.Cdecl)]
    internal static extern int Scene3DLoad(IntPtr session, IntPtr encoded, UIntPtr encodedBytes);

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
        if (Marshal.SizeOf<HyrScene3DTransform>() != 40 ||
            Marshal.SizeOf<HyrScene3DMaterial>() != 80 ||
            Marshal.SizeOf<HyrScene3DEntity>() != 192)
        {
            throw new InvalidOperationException("Managed 3D interop layout does not match the native ABI.");
        }

        if (HyrNative.AbiVersion() != 1u)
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


    public HyrScene3DInfo GetScene3DInfo()
    {
        HyrNative.Ensure(HyrNative.Scene3DInfo(Handle, out var info), "Read 3D scene");
        return info;
    }

    public HyrScene3DEntity[] GetScene3DEntities()
    {
        var status = HyrNative.Scene3DEntityList(
            Handle, IntPtr.Zero, UIntPtr.Zero, out var required);
        var count = checked((int)required.ToUInt64());
        if (status != 0 && !(status == 4 && count > 0))
        {
            HyrNative.Ensure(status, "Count 3D entities");
        }

        if (count == 0) return Array.Empty<HyrScene3DEntity>();
        var itemSize = Marshal.SizeOf<HyrScene3DEntity>();
        var memory = Marshal.AllocHGlobal(checked(itemSize * count));
        try
        {
            HyrNative.Ensure(HyrNative.Scene3DEntityList(
                Handle, memory, new UIntPtr((uint)count), out required), "List 3D entities");
            var entities = new HyrScene3DEntity[count];
            for (var index = 0; index < count; ++index)
            {
                entities[index] = Marshal.PtrToStructure<HyrScene3DEntity>(
                    IntPtr.Add(memory, checked(index * itemSize)));
            }
            return entities;
        }
        finally
        {
            Marshal.FreeHGlobal(memory);
        }
    }

    public HyrScene3DMaterial[] GetScene3DMaterials()
    {
        var status = HyrNative.Scene3DMaterialList(
            Handle, IntPtr.Zero, UIntPtr.Zero, out var required);
        var count = checked((int)required.ToUInt64());
        if (status != 0 && !(status == 4 && count > 0))
        {
            HyrNative.Ensure(status, "Count 3D materials");
        }

        if (count == 0) return Array.Empty<HyrScene3DMaterial>();
        var itemSize = Marshal.SizeOf<HyrScene3DMaterial>();
        var memory = Marshal.AllocHGlobal(checked(itemSize * count));
        try
        {
            HyrNative.Ensure(HyrNative.Scene3DMaterialList(
                Handle, memory, new UIntPtr((uint)count), out required), "List 3D materials");
            var materials = new HyrScene3DMaterial[count];
            for (var index = 0; index < count; ++index)
            {
                materials[index] = Marshal.PtrToStructure<HyrScene3DMaterial>(
                    IntPtr.Add(memory, checked(index * itemSize)));
            }
            return materials;
        }
        finally
        {
            Marshal.FreeHGlobal(memory);
        }
    }

    public ulong CreateScene3DEntity(ulong parentId, HyrScene3DTransform transform)
    {
        HyrNative.Ensure(HyrNative.Scene3DEntityCreate(
            Handle, parentId, ref transform, out var entityId), "Create 3D entity");
        return entityId;
    }

    public void SetScene3DTransform(ulong entityId, HyrScene3DTransform transform) =>
        HyrNative.Ensure(HyrNative.Scene3DEntitySetTransform(
            Handle, entityId, ref transform), "Set 3D transform");

    public void SetScene3DMesh(ulong entityId, HyrScene3DMeshComponent mesh) =>
        HyrNative.Ensure(HyrNative.Scene3DEntitySetMesh(
            Handle, entityId, ref mesh), "Set mesh component");

    public void SetScene3DCamera(ulong entityId, HyrScene3DCameraComponent camera) =>
        HyrNative.Ensure(HyrNative.Scene3DEntitySetCamera(
            Handle, entityId, ref camera), "Set camera component");

    public void SetScene3DLight(ulong entityId, HyrScene3DLightComponent light) =>
        HyrNative.Ensure(HyrNative.Scene3DEntitySetLight(
            Handle, entityId, ref light), "Set light component");

    public void SetScene3DRigidBody(ulong entityId, HyrScene3DRigidBodyComponent rigidBody) =>
        HyrNative.Ensure(HyrNative.Scene3DEntitySetRigidBody(
            Handle, entityId, ref rigidBody), "Set rigid body component");

    public void ClearScene3DComponent(ulong entityId, uint componentBit) =>
        HyrNative.Ensure(HyrNative.Scene3DEntityClearComponent(
            Handle, entityId, componentBit), "Remove 3D component");

    public void RemoveScene3DEntity(ulong entityId) =>
        HyrNative.Ensure(HyrNative.Scene3DEntityRemove(Handle, entityId), "Remove 3D entity");

    public uint PutScene3DMaterial(uint materialIndex, HyrScene3DMaterial material)
    {
        HyrNative.Ensure(HyrNative.Scene3DMaterialPut(
            Handle, materialIndex, ref material, out var index), "Update 3D material");
        return index;
    }

    public byte[] SaveScene3D()
    {
        var status = HyrNative.Scene3DSave(
            Handle, IntPtr.Zero, UIntPtr.Zero, out var required);
        if (status != 4) HyrNative.Ensure(status, "Measure 3D scene");
        var length = checked((int)required.ToUInt64());
        var memory = Marshal.AllocHGlobal(length);
        try
        {
            HyrNative.Ensure(HyrNative.Scene3DSave(
                Handle, memory, new UIntPtr((uint)length), out required), "Save 3D scene");
            var bytes = new byte[length];
            Marshal.Copy(memory, bytes, 0, length);
            return bytes;
        }
        finally
        {
            Marshal.FreeHGlobal(memory);
        }
    }

    public void LoadScene3D(byte[] bytes)
    {
        ArgumentNullException.ThrowIfNull(bytes);
        if (bytes.Length < 36 || bytes.Length > 65_536)
        {
            throw new ArgumentOutOfRangeException(nameof(bytes), "3D scene input is outside the editor's bounded size.");
        }
        var memory = Marshal.AllocHGlobal(bytes.Length);
        try
        {
            Marshal.Copy(bytes, 0, memory, bytes.Length);
            HyrNative.Ensure(HyrNative.Scene3DLoad(
                Handle, memory, new UIntPtr((uint)bytes.Length)), "Load 3D scene");
        }
        finally
        {
            Marshal.FreeHGlobal(memory);
        }
    }

    public (bool CanUndo, bool CanRedo) GetScene3DHistoryState()
    {
        HyrNative.Ensure(HyrNative.Scene3DHistoryStatus(
            Handle, out var canUndo, out var canRedo), "Read 3D undo history");
        return (canUndo != 0u, canRedo != 0u);
    }

    public void UndoScene3D() =>
        HyrNative.Ensure(HyrNative.Scene3DUndo(Handle), "Undo 3D change");

    public void RedoScene3D() =>
        HyrNative.Ensure(HyrNative.Scene3DRedo(Handle), "Redo 3D change");

    public void ResetScene3D() =>
        HyrNative.Ensure(HyrNative.Scene3DReset(Handle), "Reset 3D scene");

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
