using System.Globalization;
using Avalonia;
using Avalonia.Controls;
using Avalonia.Media.Imaging;
using Avalonia.Platform;
using Avalonia.Platform.Storage;
using Avalonia.Threading;
using HopeYouRise.Editor.Native;

namespace HopeYouRise.Editor;

public sealed partial class MainWindow : Window
{
    private const uint ViewWidth = 960;
    private const uint ViewHeight = 540;
    private const uint ViewClear = 0xFF10151D;
    private const ulong FrameDurationNs = 16_666_667;
    private const uint Scene3DMeshBit = 1u << 0;
    private const uint Scene3DCameraBit = 1u << 1;
    private const uint Scene3DLightBit = 1u << 2;
    private const uint Scene3DRigidBodyBit = 1u << 3;
    private const uint AppendMaterialIndex = uint.MaxValue;

    private readonly DispatcherTimer _frameTimer;
    private HyrEditorSession? _session;
    private WriteableBitmap? _viewportBitmap;
    private HyrEditorEntityInfo? _selectedEntity;
    private HyrScene3DEntity? _selectedScene3DEntity;
    private bool _isRefreshing;
    private bool _isRefreshingScene3D;
    private bool _isPlaying;

    public MainWindow()
    {
        InitializeComponent();

        _frameTimer = new DispatcherTimer
        {
            Interval = TimeSpan.FromMilliseconds(16.666667)
        };
        _frameTimer.Tick += OnFrameTick;

        WireCommands();
        CreateNativeSession();
    }

    private void WireCommands()
    {
        FindControl<Button>("NewSceneButton")!.Click += (_, _) => NewScene();
        FindControl<Button>("SaveSceneButton")!.Click += async (_, _) => await SaveSceneAsync();
        FindControl<Button>("LoadSceneButton")!.Click += async (_, _) => await LoadSceneAsync();
        FindControl<Button>("AddEntityButton")!.Click += (_, _) => AddSprite();
        FindControl<Button>("DeleteEntityButton")!.Click += (_, _) => DeleteSelected();
        FindControl<Button>("UndoButton")!.Click += (_, _) => Undo();
        FindControl<Button>("RedoButton")!.Click += (_, _) => Redo();
        FindControl<Button>("PlayButton")!.Click += (_, _) => TogglePlay();
        FindControl<Button>("ApplyTransformButton")!.Click += (_, _) => ApplyTransform();
        FindControl<ListBox>("EntityList")!.SelectionChanged += OnEntitySelectionChanged;
        FindControl<Button>("Add3DEntityButton")!.Click += (_, _) => AddScene3DEntity();
        FindControl<Button>("Delete3DEntityButton")!.Click += (_, _) => DeleteScene3DEntity();
        FindControl<Button>("Undo3DSceneButton")!.Click += (_, _) => UndoScene3D();
        FindControl<Button>("Redo3DSceneButton")!.Click += (_, _) => RedoScene3D();
        FindControl<Button>("Apply3DTransformButton")!.Click += (_, _) => ApplyScene3DTransform();
        FindControl<Button>("Add3DMeshButton")!.Click += (_, _) => AddScene3DMesh();
        FindControl<Button>("Add3DCameraButton")!.Click += (_, _) => AddScene3DCamera();
        FindControl<Button>("Add3DLightButton")!.Click += (_, _) => AddScene3DLight();
        FindControl<Button>("Add3DBodyButton")!.Click += (_, _) => AddScene3DRigidBody();
        FindControl<Button>("Remove3DMeshButton")!.Click += (_, _) => RemoveScene3DComponent(Scene3DMeshBit);
        FindControl<Button>("Remove3DBodyButton")!.Click += (_, _) => RemoveScene3DComponent(Scene3DRigidBodyBit);
        FindControl<Button>("Remove3DCameraButton")!.Click += (_, _) => RemoveScene3DComponent(Scene3DCameraBit);
        FindControl<Button>("Remove3DLightButton")!.Click += (_, _) => RemoveScene3DComponent(Scene3DLightBit);
        FindControl<Button>("Apply3DMaterialButton")!.Click += (_, _) => ApplyScene3DMaterial();
        FindControl<Button>("Apply3DCameraButton")!.Click += (_, _) => ApplyScene3DCamera();
        FindControl<Button>("Apply3DLightButton")!.Click += (_, _) => ApplyScene3DLight();
        FindControl<Button>("Apply3DBodyButton")!.Click += (_, _) => ApplyScene3DRigidBody();
        FindControl<Button>("Save3DSceneButton")!.Click += async (_, _) => await SaveScene3DAsync();
        FindControl<Button>("Load3DSceneButton")!.Click += async (_, _) => await LoadScene3DAsync();
        FindControl<ListBox>("Scene3DEntityList")!.SelectionChanged += OnScene3DEntitySelectionChanged;
    }

    private void CreateNativeSession()
    {
        try
        {
            var worldId = unchecked((ulong)DateTime.UtcNow.Ticks);
            if (worldId == 0) worldId = 1;

            _session = new HyrEditorSession(worldId, 60);
            _viewportBitmap = new WriteableBitmap(
                new PixelSize((int)ViewWidth, (int)ViewHeight),
                new Vector(96, 96),
                PixelFormat.Bgra8888,
                AlphaFormat.Unpremul);
            FindControl<Image>("ViewportImage")!.Source = _viewportBitmap;

            _frameTimer.Start();
            RefreshScene();
            RefreshScene3D();
            AppendConsole("HYR native C17 runtime connected.");
            AppendConsole("The native world is the only mutable simulation state.");
            SetStatus("READY · C17 CORE CONNECTED");
        }
        catch (Exception exception)
        {
            SetStatus("NATIVE RUNTIME UNAVAILABLE");
            AppendConsole($"Could not load hyr_editor_bridge: {exception.Message}");
            AppendConsole("Build engine/hyr and place the shared library beside the editor under ./native/.");
        }
    }

    private void OnFrameTick(object? sender, EventArgs args)
    {
        if (_session is null || _viewportBitmap is null) return;

        try
        {
            if (_isPlaying)
            {
                _session.Advance(FrameDurationNs, 4);
            }

            RenderViewport();
            var info = _session.GetInfo();
            FindControl<TextBlock>("TickText")!.Text = $"TICK  {info.Tick:N0}";
            FindControl<TextBlock>("TickRateText")!.Text = $"{info.TickHz} HZ";
        }
        catch (Exception exception)
        {
            SetStatus("FRAME ERROR");
            AppendConsole($"Frame update failed: {exception.Message}");
            _frameTimer.Stop();
        }
    }

    private void RenderViewport()
    {
        if (_session is null || _viewportBitmap is null) return;

        using var framebuffer = _viewportBitmap.Lock();
        var pitchPixels = checked((uint)(framebuffer.RowBytes / sizeof(uint)));
        var bufferBytes = checked((ulong)framebuffer.RowBytes * (ulong)framebuffer.Size.Height);
        _session.Render(
            framebuffer.Address,
            bufferBytes,
            (uint)framebuffer.Size.Width,
            (uint)framebuffer.Size.Height,
            pitchPixels,
            new HyrCamera(0, 0, 65_536),
            ViewClear);

        FindControl<Image>("ViewportImage")!.InvalidateVisual();
    }

    private void AddSprite()
    {
        if (_session is null) return;

        try
        {
            var count = _session.GetInfo().EntityCount;
            var x = 48 + (count % 8) * 28;
            var y = 48 + (count % 6) * 22;
            var handle = _session.CreateEntity(ToQ16(x), ToQ16(y), 96, 64, 0, 0xFFFFD400);
            _session.Select(handle);
            RefreshScene(handle);
            AppendConsole($"Created sprite entity {handle.Index}:{handle.Generation}.");
            SetStatus("SCENE MODIFIED");
        }
        catch (Exception exception)
        {
            AppendConsole($"Create sprite failed: {exception.Message}");
        }
    }

    private void DeleteSelected()
    {
        if (_session is null || _selectedEntity is not { } selected) return;

        try
        {
            var worldId = _session.GetInfo().WorldId;
            _session.Destroy(new HyrHandle(worldId, selected.Index, selected.Generation));
            _selectedEntity = null;
            RefreshScene();
            AppendConsole($"Deleted entity {selected.Index}:{selected.Generation}.");
        }
        catch (Exception exception)
        {
            AppendConsole($"Delete failed: {exception.Message}");
        }
    }

    private void OnEntitySelectionChanged(object? sender, SelectionChangedEventArgs args)
    {
        if (_isRefreshing || _session is null) return;

        if (FindControl<ListBox>("EntityList")!.SelectedItem is not ListBoxItem item ||
            item.Tag is not HyrEditorEntityInfo entity)
        {
            _selectedEntity = null;
            RefreshInspector();
            return;
        }

        try
        {
            var worldId = _session.GetInfo().WorldId;
            _session.Select(new HyrHandle(worldId, entity.Index, entity.Generation));
            _selectedEntity = entity;
            RefreshInspector();
        }
        catch (Exception exception)
        {
            AppendConsole($"Selection rejected: {exception.Message}");
        }
    }

    private void ApplyTransform()
    {
        if (_session is null || _selectedEntity is not { } selected) return;

        try
        {
            var x = ParseNumber(FindControl<TextBox>("PositionXBox")!.Text);
            var y = ParseNumber(FindControl<TextBox>("PositionYBox")!.Text);
            var sx = ParseNumber(FindControl<TextBox>("ScaleXBox")!.Text);
            var sy = ParseNumber(FindControl<TextBox>("ScaleYBox")!.Text);
            var transform = new HyrTransform(ToQ16(x), ToQ16(y), ToQ16(sx), ToQ16(sy));

            var worldId = _session.GetInfo().WorldId;
            _session.Select(new HyrHandle(worldId, selected.Index, selected.Generation));
            _session.Transform(transform);
            RefreshScene(new HyrHandle(worldId, selected.Index, selected.Generation));
            AppendConsole($"Updated transform for entity {selected.Index}.");
        }
        catch (Exception exception)
        {
            SetStatus("INVALID TRANSFORM");
            AppendConsole($"Transform rejected: {exception.Message}");
        }
    }

    private void Undo()
    {
        if (_session is null) return;
        try
        {
            _session.Undo();
            RefreshScene();
            AppendConsole("Undo applied.");
        }
        catch (Exception exception)
        {
            AppendConsole($"Undo unavailable: {exception.Message}");
        }
    }

    private void Redo()
    {
        if (_session is null) return;
        try
        {
            _session.Redo();
            RefreshScene();
            AppendConsole("Redo applied.");
        }
        catch (Exception exception)
        {
            AppendConsole($"Redo unavailable: {exception.Message}");
        }
    }

    private void NewScene()
    {
        if (_session is null) return;
        try
        {
            _session.NewScene();
            _selectedEntity = null;
            _selectedScene3DEntity = null;
            RefreshScene();
            RefreshScene3D();
            FindControl<TextBlock>("DocumentStatusText")!.Text = "Unsaved scene";
            AppendConsole("New scene created. Previous entity handles are stale by world generation.");
            SetStatus("NEW SCENE");
        }
        catch (Exception exception)
        {
            AppendConsole($"New scene failed: {exception.Message}");
        }
    }

    private async Task SaveSceneAsync()
    {
        if (_session is null) return;
        try
        {
            var file = await StorageProvider.SaveFilePickerAsync(new FilePickerSaveOptions
            {
                Title = "Save HopeYouRise scene",
                SuggestedFileName = "untitled.hyrscene",
                FileTypeChoices =
                [
                    new FilePickerFileType("HopeYouRise Scene") { Patterns = ["*.hyrscene"] }
                ]
            });

            if (file is null) return;

            var bytes = _session.SaveScene();
            await using var stream = await file.OpenWriteAsync();
            await stream.WriteAsync(bytes);
            await stream.FlushAsync();

            FindControl<TextBlock>("DocumentStatusText")!.Text = file.Name;
            AppendConsole($"Saved {file.Name} ({bytes.Length:N0} bytes).");
            SetStatus("SCENE SAVED");
        }
        catch (Exception exception)
        {
            AppendConsole($"Save failed: {exception.Message}");
        }
    }

    private async Task LoadSceneAsync()
    {
        if (_session is null) return;
        try
        {
            var files = await StorageProvider.OpenFilePickerAsync(new FilePickerOpenOptions
            {
                Title = "Open HopeYouRise scene",
                AllowMultiple = false,
                FileTypeFilter =
                [
                    new FilePickerFileType("HopeYouRise Scene") { Patterns = ["*.hyrscene"] },
                    new FilePickerFileType("All files") { Patterns = ["*"] }
                ]
            });

            if (files.Count == 0) return;

            await using var stream = await files[0].OpenReadAsync();
            using var memory = new MemoryStream();
            await stream.CopyToAsync(memory);
            if (memory.Length > 65_536)
            {
                throw new InvalidDataException("Scene file exceeds the editor's bounded input limit.");
            }

            _session.LoadScene(memory.ToArray());
            _selectedEntity = null;
            FindControl<TextBlock>("DocumentStatusText")!.Text = files[0].Name;
            RefreshScene();
            AppendConsole($"Loaded {files[0].Name}; scene identity and handles were revalidated.");
            SetStatus("SCENE LOADED");
        }
        catch (Exception exception)
        {
            AppendConsole($"Load failed: {exception.Message}");
        }
    }

    private void TogglePlay()
    {
        _isPlaying = !_isPlaying;
        FindControl<Button>("PlayButton")!.Content = _isPlaying ? "Ⅱ PAUSE" : "▶ PLAY";
        SetStatus(_isPlaying ? "SIMULATION RUNNING · FIXED STEP" : "SIMULATION PAUSED");
        AppendConsole(_isPlaying ? "Play started at the configured fixed tick rate." : "Simulation paused.");
    }

    private void RefreshScene(HyrHandle? select = null)
    {
        if (_session is null) return;

        var entities = _session.GetEntities();
        var list = FindControl<ListBox>("EntityList")!;
        _isRefreshing = true;
        list.Items.Clear();

        foreach (var entity in entities)
        {
            var item = new ListBoxItem
            {
                Tag = entity,
                Content = $"SPRITE  {entity.Index:D3}   [{entity.Generation}]"
            };
            list.Items.Add(item);

            if (select is { } requested &&
                requested.Index == entity.Index &&
                requested.Generation == entity.Generation)
            {
                list.SelectedItem = item;
                _selectedEntity = entity;
            }
        }

        _isRefreshing = false;
        FindControl<TextBlock>("EntityCountText")!.Text = $"{entities.Length} OBJECTS";
        RefreshInspector();
    }

    private void AddScene3DEntity()
    {
        if (_session is null) return;
        try
        {
            var materials = _session.GetScene3DMaterials();
            var materialIndex = materials.Length == 0
                ? _session.PutScene3DMaterial(AppendMaterialIndex, HyrScene3DMaterial.Default)
                : 0u;
            var transform = HyrScene3DTransform.Identity;
            var parentId = _selectedScene3DEntity?.Id ?? 0UL;
            var entityId = _session.CreateScene3DEntity(parentId, transform);
            var mesh = new HyrScene3DMeshComponent
            {
                MeshAsset = ParseUInt64(FindControl<TextBox>("Scene3DMeshAssetBox")!.Text),
                MaterialIndex = materialIndex
            };
            _session.SetScene3DMesh(entityId, mesh);
            FindControl<TextBox>("Scene3DMaterialIndexBox")!.Text =
                materialIndex.ToString(CultureInfo.InvariantCulture);
            RefreshScene3D(entityId);
            AppendConsole($"Created 3D entity {entityId} with a mesh component.");
            SetStatus("3D SCENE MODIFIED");
        }
        catch (Exception exception)
        {
            AppendConsole($"Create 3D entity failed: {exception.Message}");
        }
    }

    private void UndoScene3D()
    {
        if (_session is null) return;
        try
        {
            var selectedId = _selectedScene3DEntity?.Id;
            _session.UndoScene3D();
            RefreshScene3D(selectedId);
            AppendConsole("Undid the last 3D scene command.");
        }
        catch (Exception exception)
        {
            AppendConsole($"3D undo failed: {exception.Message}");
        }
    }

    private void RedoScene3D()
    {
        if (_session is null) return;
        try
        {
            var selectedId = _selectedScene3DEntity?.Id;
            _session.RedoScene3D();
            RefreshScene3D(selectedId);
            AppendConsole("Redid the last 3D scene command.");
        }
        catch (Exception exception)
        {
            AppendConsole($"3D redo failed: {exception.Message}");
        }
    }

    private void DeleteScene3DEntity()
    {
        if (_session is null || _selectedScene3DEntity is not { } selected) return;
        try
        {
            _session.RemoveScene3DEntity(selected.Id);
            _selectedScene3DEntity = null;
            RefreshScene3D();
            AppendConsole($"Deleted 3D entity {selected.Id}.");
            SetStatus("3D ENTITY REMOVED");
        }
        catch (Exception exception)
        {
            AppendConsole($"3D entity removal rejected: {exception.Message}");
        }
    }

    private void OnScene3DEntitySelectionChanged(object? sender, SelectionChangedEventArgs args)
    {
        if (_isRefreshingScene3D || _session is null) return;
        if (FindControl<ListBox>("Scene3DEntityList")!.SelectedItem is not ListBoxItem item ||
            item.Tag is not HyrScene3DEntity entity)
        {
            _selectedScene3DEntity = null;
            RefreshScene3DInspector();
            return;
        }

        _selectedScene3DEntity = entity;
        RefreshScene3DInspector();
    }

    private void ApplyScene3DTransform()
    {
        if (_session is null || _selectedScene3DEntity is not { } selected) return;
        try
        {
            var transform = selected.Transform;
            transform.PositionX = ParseFloat(FindControl<TextBox>("Scene3DPositionXBox")!.Text);
            transform.PositionY = ParseFloat(FindControl<TextBox>("Scene3DPositionYBox")!.Text);
            transform.PositionZ = ParseFloat(FindControl<TextBox>("Scene3DPositionZBox")!.Text);
            transform.RotationX = ParseFloat(FindControl<TextBox>("Scene3DRotationXBox")!.Text);
            transform.RotationY = ParseFloat(FindControl<TextBox>("Scene3DRotationYBox")!.Text);
            transform.RotationZ = ParseFloat(FindControl<TextBox>("Scene3DRotationZBox")!.Text);
            transform.RotationW = ParseFloat(FindControl<TextBox>("Scene3DRotationWBox")!.Text);
            transform.ScaleX = ParseFloat(FindControl<TextBox>("Scene3DScaleXBox")!.Text);
            transform.ScaleY = ParseFloat(FindControl<TextBox>("Scene3DScaleYBox")!.Text);
            transform.ScaleZ = ParseFloat(FindControl<TextBox>("Scene3DScaleZBox")!.Text);
            _session.SetScene3DTransform(selected.Id, transform);
            RefreshScene3D(selected.Id);
            AppendConsole($"Applied 3D transform to entity {selected.Id}.");
        }
        catch (Exception exception)
        {
            SetStatus("INVALID 3D TRANSFORM");
            AppendConsole($"3D transform rejected: {exception.Message}");
        }
    }

    private void AddScene3DMesh()
    {
        if (_session is null || _selectedScene3DEntity is not { } selected) return;
        try
        {
            var materials = _session.GetScene3DMaterials();
            var materialIndex = selected.Mesh.MaterialIndex;
            if (materials.Length == 0)
            {
                materialIndex = _session.PutScene3DMaterial(
                    AppendMaterialIndex, HyrScene3DMaterial.Default);
            }
            else if (!HasScene3DComponent(selected, Scene3DMeshBit) ||
                     materialIndex >= (uint)materials.Length)
            {
                materialIndex = 0u;
            }

            var mesh = new HyrScene3DMeshComponent
            {
                MeshAsset = ParseUInt64(FindControl<TextBox>("Scene3DMeshAssetBox")!.Text),
                MaterialIndex = ParseUInt32(FindControl<TextBox>("Scene3DMaterialIndexBox")!.Text)
            };
            if (mesh.MaterialIndex >= (uint)Math.Max(1, materials.Length))
            {
                mesh.MaterialIndex = materialIndex;
            }
            _session.SetScene3DMesh(selected.Id, mesh);
            RefreshScene3D(selected.Id);
            AppendConsole($"Mesh component attached to entity {selected.Id}.");
        }
        catch (Exception exception)
        {
            AppendConsole($"Mesh component rejected: {exception.Message}");
        }
    }

    private void AddScene3DCamera()
    {
        if (_session is null || _selectedScene3DEntity is not { } selected) return;
        try
        {
            _session.SetScene3DCamera(selected.Id, new HyrScene3DCameraComponent
            {
                VerticalFovRadians = 1.0471976f,
                NearPlane = 0.1f,
                FarPlane = 1000.0f,
                Exposure = 1.0f
            });
            RefreshScene3D(selected.Id);
            AppendConsole($"Camera component attached to entity {selected.Id}.");
        }
        catch (Exception exception)
        {
            AppendConsole($"Camera component rejected: {exception.Message}");
        }
    }

    private void AddScene3DLight()
    {
        if (_session is null || _selectedScene3DEntity is not { } selected) return;
        try
        {
            _session.SetScene3DLight(selected.Id, new HyrScene3DLightComponent
            {
                Type = 2u,
                ColorR = 1.0f,
                ColorG = 0.92f,
                ColorB = 0.78f,
                Intensity = 1200.0f,
                Range = 12.0f
            });
            RefreshScene3D(selected.Id);
            AppendConsole($"Point light component attached to entity {selected.Id}.");
        }
        catch (Exception exception)
        {
            AppendConsole($"Light component rejected: {exception.Message}");
        }
    }

    private void AddScene3DRigidBody()
    {
        if (_session is null || _selectedScene3DEntity is not { } selected) return;
        try
        {
            _session.SetScene3DRigidBody(selected.Id, new HyrScene3DRigidBodyComponent
            {
                Shape = 1u,
                Motion = 2u,
                HalfExtentX = 0.5f,
                HalfExtentY = 0.5f,
                HalfExtentZ = 0.5f,
                Mass = 1.0f,
                Friction = 0.5f,
                Restitution = 0.05f,
                LinearDamping = 0.02f,
                AngularDamping = 0.04f
            });
            RefreshScene3D(selected.Id);
            AppendConsole($"Dynamic rigid body attached to entity {selected.Id}.");
        }
        catch (Exception exception)
        {
            AppendConsole($"Rigid body component rejected: {exception.Message}");
        }
    }

    private void RemoveScene3DComponent(uint componentBit)
    {
        if (_session is null || _selectedScene3DEntity is not { } selected) return;
        try
        {
            _session.ClearScene3DComponent(selected.Id, componentBit);
            RefreshScene3D(selected.Id);
            AppendConsole($"Removed component 0x{componentBit:X} from entity {selected.Id}.");
        }
        catch (Exception exception)
        {
            AppendConsole($"Component removal rejected: {exception.Message}");
        }
    }

    private void ApplyScene3DMaterial()
    {
        if (_session is null) return;
        try
        {
            HyrScene3DMaterial material = HyrScene3DMaterial.Default;
            uint targetIndex = AppendMaterialIndex;
            if (_selectedScene3DEntity is { } selected &&
                HasScene3DComponent(selected, Scene3DMeshBit))
            {
                var materials = _session.GetScene3DMaterials();
                if (selected.Mesh.MaterialIndex < (uint)materials.Length)
                {
                    material = materials[selected.Mesh.MaterialIndex];
                    targetIndex = selected.Mesh.MaterialIndex;
                }
            }

            material.BaseColorR = ParseFloat(FindControl<TextBox>("Scene3DBaseColorRBox")!.Text);
            material.BaseColorG = ParseFloat(FindControl<TextBox>("Scene3DBaseColorGBox")!.Text);
            material.BaseColorB = ParseFloat(FindControl<TextBox>("Scene3DBaseColorBBox")!.Text);
            material.Metallic = ParseFloat(FindControl<TextBox>("Scene3DMetallicBox")!.Text);
            material.Roughness = ParseFloat(FindControl<TextBox>("Scene3DRoughnessBox")!.Text);
            material.NormalScale = ParseFloat(FindControl<TextBox>("Scene3DNormalScaleBox")!.Text);
            material.BaseColorA = 1.0f;
            material.EmissiveR = ParseFloat(FindControl<TextBox>("Scene3DEmissiveRBox")!.Text);
            material.EmissiveG = ParseFloat(FindControl<TextBox>("Scene3DEmissiveGBox")!.Text);
            material.EmissiveB = ParseFloat(FindControl<TextBox>("Scene3DEmissiveBBox")!.Text);
            var index = _session.PutScene3DMaterial(targetIndex, material);

            if (_selectedScene3DEntity is { } meshEntity &&
                HasScene3DComponent(meshEntity, Scene3DMeshBit))
            {
                var mesh = meshEntity.Mesh;
                mesh.MaterialIndex = index;
                _session.SetScene3DMesh(meshEntity.Id, mesh);
                RefreshScene3D(meshEntity.Id);
            }
            else
            {
                RefreshScene3D();
            }

            FindControl<TextBox>("Scene3DMaterialIndexBox")!.Text =
                index.ToString(CultureInfo.InvariantCulture);
            AppendConsole($"PBR material {index} validated and saved.");
        }
        catch (Exception exception)
        {
            AppendConsole($"Material update rejected: {exception.Message}");
        }
    }

    private void RefreshScene3D(ulong? selectEntityId = null)
    {
        if (_session is null) return;
        try
        {
            var entities = _session.GetScene3DEntities();
            var materials = _session.GetScene3DMaterials();
            var list = FindControl<ListBox>("Scene3DEntityList")!;
            _isRefreshingScene3D = true;
            _selectedScene3DEntity = null;
            list.Items.Clear();
            foreach (var entity in entities)
            {
                var components = DescribeScene3DComponents(entity.ComponentMask);
                var item = new ListBoxItem
                {
                    Tag = entity,
                    Content = $"ENTITY {entity.Id:D4}   {components}"
                };
                list.Items.Add(item);
                if (selectEntityId == entity.Id)
                {
                    list.SelectedItem = item;
                    _selectedScene3DEntity = entity;
                }
            }
            if (selectEntityId is null)
            {
                _selectedScene3DEntity = null;
            }
            _isRefreshingScene3D = false;

            var info = _session.GetScene3DInfo();
            FindControl<TextBlock>("Scene3DCountText")!.Text =
                $"{info.EntityCount} ENTITIES · {info.MaterialCount} MATERIALS";
            FindControl<TextBlock>("Scene3DDocumentStatusText")!.Text =
                $"Scene {info.SceneId:X} · {info.TickHz} Hz · {entities.Length} entities · {materials.Length} PBR materials";
            RefreshScene3DInspector();
            RefreshScene3DHistoryState();
        }
        catch (Exception exception)
        {
            _isRefreshingScene3D = false;
            AppendConsole($"3D scene refresh failed: {exception.Message}");
        }
    }

    private void ApplyScene3DCamera()
    {
        if (_session is null || _selectedScene3DEntity is not { } selected) return;
        try
        {
            _session.SetScene3DCamera(selected.Id, new HyrScene3DCameraComponent
            {
                VerticalFovRadians = ParseFloat(FindControl<TextBox>("Scene3DCameraFovBox")!.Text),
                NearPlane = ParseFloat(FindControl<TextBox>("Scene3DCameraNearBox")!.Text),
                FarPlane = ParseFloat(FindControl<TextBox>("Scene3DCameraFarBox")!.Text),
                Exposure = ParseFloat(FindControl<TextBox>("Scene3DCameraExposureBox")!.Text)
            });
            RefreshScene3D(selected.Id);
            AppendConsole($"Camera properties validated for entity {selected.Id}.");
        }
        catch (Exception exception)
        {
            AppendConsole($"Camera update rejected: {exception.Message}");
        }
    }

    private void ApplyScene3DLight()
    {
        if (_session is null || _selectedScene3DEntity is not { } selected) return;
        try
        {
            _session.SetScene3DLight(selected.Id, new HyrScene3DLightComponent
            {
                Type = ParseUInt32(FindControl<TextBox>("Scene3DLightTypeBox")!.Text),
                ColorR = ParseFloat(FindControl<TextBox>("Scene3DLightRedBox")!.Text),
                ColorG = ParseFloat(FindControl<TextBox>("Scene3DLightGreenBox")!.Text),
                ColorB = ParseFloat(FindControl<TextBox>("Scene3DLightBlueBox")!.Text),
                Intensity = ParseFloat(FindControl<TextBox>("Scene3DLightIntensityBox")!.Text),
                Range = ParseFloat(FindControl<TextBox>("Scene3DLightRangeBox")!.Text),
                InnerConeRadians = ParseFloat(FindControl<TextBox>("Scene3DLightInnerConeBox")!.Text),
                OuterConeRadians = ParseFloat(FindControl<TextBox>("Scene3DLightOuterConeBox")!.Text)
            });
            RefreshScene3D(selected.Id);
            AppendConsole($"Light properties validated for entity {selected.Id}.");
        }
        catch (Exception exception)
        {
            AppendConsole($"Light update rejected: {exception.Message}");
        }
    }

    private void ApplyScene3DRigidBody()
    {
        if (_session is null || _selectedScene3DEntity is not { } selected) return;
        try
        {
            _session.SetScene3DRigidBody(selected.Id, new HyrScene3DRigidBodyComponent
            {
                Shape = ParseUInt32(FindControl<TextBox>("Scene3DBodyShapeBox")!.Text),
                Motion = ParseUInt32(FindControl<TextBox>("Scene3DBodyMotionBox")!.Text),
                HalfExtentX = ParseFloat(FindControl<TextBox>("Scene3DBodyHalfXBox")!.Text),
                HalfExtentY = ParseFloat(FindControl<TextBox>("Scene3DBodyHalfYBox")!.Text),
                HalfExtentZ = ParseFloat(FindControl<TextBox>("Scene3DBodyHalfZBox")!.Text),
                Radius = ParseFloat(FindControl<TextBox>("Scene3DBodyRadiusBox")!.Text),
                HalfHeight = ParseFloat(FindControl<TextBox>("Scene3DBodyHalfHeightBox")!.Text),
                Mass = ParseFloat(FindControl<TextBox>("Scene3DBodyMassBox")!.Text),
                Friction = ParseFloat(FindControl<TextBox>("Scene3DBodyFrictionBox")!.Text),
                Restitution = ParseFloat(FindControl<TextBox>("Scene3DBodyRestitutionBox")!.Text),
                LinearDamping = ParseFloat(FindControl<TextBox>("Scene3DBodyLinearDampingBox")!.Text),
                AngularDamping = ParseFloat(FindControl<TextBox>("Scene3DBodyAngularDampingBox")!.Text)
            });
            RefreshScene3D(selected.Id);
            AppendConsole($"Rigid body properties validated for entity {selected.Id}.");
        }
        catch (Exception exception)
        {
            AppendConsole($"Rigid body update rejected: {exception.Message}");
        }
    }

    private void RefreshScene3DHistoryState()
    {
        if (_session is null) return;
        var history = _session.GetScene3DHistoryState();
        FindControl<Button>("Undo3DSceneButton")!.IsEnabled = history.CanUndo;
        FindControl<Button>("Redo3DSceneButton")!.IsEnabled = history.CanRedo;
    }

    private void RefreshScene3DInspector()
    {
        var selectedText = FindControl<TextBlock>("Scene3DSelectedText")!;
        var maskText = FindControl<TextBlock>("Scene3DComponentMaskText")!;
        var applyTransform = FindControl<Button>("Apply3DTransformButton")!;
        var delete = FindControl<Button>("Delete3DEntityButton")!;
        if (_selectedScene3DEntity is not { } selected || _session is null)
        {
            selectedText.Text = "No 3D entity selected";
            maskText.Text = "Components: none";
            applyTransform.IsEnabled = false;
            delete.IsEnabled = false;
            SetText("Scene3DPositionXBox", "0");
            SetText("Scene3DPositionYBox", "0");
            SetText("Scene3DPositionZBox", "0");
            SetText("Scene3DRotationXBox", "0");
            SetText("Scene3DRotationYBox", "0");
            SetText("Scene3DRotationZBox", "0");
            SetText("Scene3DRotationWBox", "1");
            SetText("Scene3DScaleXBox", "1");
            SetText("Scene3DScaleYBox", "1");
            SetText("Scene3DScaleZBox", "1");
            SetText("Scene3DBaseColorRBox", FormatFloat(HyrScene3DMaterial.Default.BaseColorR));
            SetText("Scene3DBaseColorGBox", FormatFloat(HyrScene3DMaterial.Default.BaseColorG));
            SetText("Scene3DBaseColorBBox", FormatFloat(HyrScene3DMaterial.Default.BaseColorB));
            SetText("Scene3DMetallicBox", FormatFloat(HyrScene3DMaterial.Default.Metallic));
            SetText("Scene3DRoughnessBox", FormatFloat(HyrScene3DMaterial.Default.Roughness));
            SetText("Scene3DNormalScaleBox", FormatFloat(HyrScene3DMaterial.Default.NormalScale));
            SetText("Scene3DEmissiveRBox", "0");
            SetText("Scene3DEmissiveGBox", "0");
            SetText("Scene3DEmissiveBBox", "0");
            FindControl<Button>("Add3DMeshButton")!.IsEnabled = false;
            FindControl<Button>("Add3DCameraButton")!.IsEnabled = false;
            FindControl<Button>("Add3DLightButton")!.IsEnabled = false;
            FindControl<Button>("Add3DBodyButton")!.IsEnabled = false;
            FindControl<Button>("Remove3DMeshButton")!.IsEnabled = false;
            FindControl<Button>("Remove3DBodyButton")!.IsEnabled = false;
            FindControl<Button>("Remove3DCameraButton")!.IsEnabled = false;
            FindControl<Button>("Remove3DLightButton")!.IsEnabled = false;
            FindControl<Button>("Apply3DCameraButton")!.IsEnabled = false;
            FindControl<Button>("Apply3DLightButton")!.IsEnabled = false;
            FindControl<Button>("Apply3DBodyButton")!.IsEnabled = false;
            SetText("Scene3DCameraFovBox", "1.0471976");
            SetText("Scene3DCameraNearBox", "0.1");
            SetText("Scene3DCameraFarBox", "1000");
            SetText("Scene3DCameraExposureBox", "1");
            SetText("Scene3DLightTypeBox", "2");
            SetText("Scene3DLightRedBox", "1");
            SetText("Scene3DLightGreenBox", "1");
            SetText("Scene3DLightBlueBox", "1");
            SetText("Scene3DLightIntensityBox", "1200");
            SetText("Scene3DLightRangeBox", "12");
            SetText("Scene3DLightInnerConeBox", "0");
            SetText("Scene3DLightOuterConeBox", "0.5");
            SetText("Scene3DBodyShapeBox", "1");
            SetText("Scene3DBodyMotionBox", "2");
            SetText("Scene3DBodyHalfXBox", "0.5");
            SetText("Scene3DBodyHalfYBox", "0.5");
            SetText("Scene3DBodyHalfZBox", "0.5");
            SetText("Scene3DBodyRadiusBox", "0.5");
            SetText("Scene3DBodyHalfHeightBox", "0.5");
            SetText("Scene3DBodyMassBox", "1");
            SetText("Scene3DBodyFrictionBox", "0.5");
            SetText("Scene3DBodyRestitutionBox", "0.05");
            SetText("Scene3DBodyLinearDampingBox", "0.02");
            SetText("Scene3DBodyAngularDampingBox", "0.04");
            return;
        }

        selectedText.Text = $"ENTITY {selected.Id}   GEN {selected.Generation}";
        maskText.Text = $"Components: {DescribeScene3DComponents(selected.ComponentMask)} (0x{selected.ComponentMask:X})";
        applyTransform.IsEnabled = true;
        delete.IsEnabled = true;
        FindControl<Button>("Add3DMeshButton")!.IsEnabled = true;
        FindControl<Button>("Add3DCameraButton")!.IsEnabled = true;
        FindControl<Button>("Add3DLightButton")!.IsEnabled = true;
        FindControl<Button>("Add3DBodyButton")!.IsEnabled = true;
        FindControl<Button>("Remove3DMeshButton")!.IsEnabled = HasScene3DComponent(selected, Scene3DMeshBit);
        FindControl<Button>("Remove3DBodyButton")!.IsEnabled = HasScene3DComponent(selected, Scene3DRigidBodyBit);
        FindControl<Button>("Remove3DCameraButton")!.IsEnabled = HasScene3DComponent(selected, Scene3DCameraBit);
        FindControl<Button>("Remove3DLightButton")!.IsEnabled = HasScene3DComponent(selected, Scene3DLightBit);
        FindControl<Button>("Apply3DCameraButton")!.IsEnabled = true;
        FindControl<Button>("Apply3DLightButton")!.IsEnabled = true;
        FindControl<Button>("Apply3DBodyButton")!.IsEnabled = true;
        SetText("Scene3DPositionXBox", FormatFloat(selected.Transform.PositionX));
        SetText("Scene3DPositionYBox", FormatFloat(selected.Transform.PositionY));
        SetText("Scene3DPositionZBox", FormatFloat(selected.Transform.PositionZ));
        SetText("Scene3DRotationXBox", FormatFloat(selected.Transform.RotationX));
        SetText("Scene3DRotationYBox", FormatFloat(selected.Transform.RotationY));
        SetText("Scene3DRotationZBox", FormatFloat(selected.Transform.RotationZ));
        SetText("Scene3DRotationWBox", FormatFloat(selected.Transform.RotationW));
        SetText("Scene3DScaleXBox", FormatFloat(selected.Transform.ScaleX));
        SetText("Scene3DScaleYBox", FormatFloat(selected.Transform.ScaleY));
        SetText("Scene3DScaleZBox", FormatFloat(selected.Transform.ScaleZ));
        SetText("Scene3DMeshAssetBox",
            HasScene3DComponent(selected, Scene3DMeshBit)
                ? selected.Mesh.MeshAsset.ToString(CultureInfo.InvariantCulture) : "1");
        SetText("Scene3DMaterialIndexBox",
            HasScene3DComponent(selected, Scene3DMeshBit)
                ? selected.Mesh.MaterialIndex.ToString(CultureInfo.InvariantCulture) : "0");

        var materials = _session.GetScene3DMaterials();
        var material = HasScene3DComponent(selected, Scene3DMeshBit) &&
                       selected.Mesh.MaterialIndex < (uint)materials.Length
            ? materials[selected.Mesh.MaterialIndex]
            : materials.Length > 0 ? materials[0] : HyrScene3DMaterial.Default;
        SetText("Scene3DBaseColorRBox", FormatFloat(material.BaseColorR));
        SetText("Scene3DBaseColorGBox", FormatFloat(material.BaseColorG));
        SetText("Scene3DBaseColorBBox", FormatFloat(material.BaseColorB));
        SetText("Scene3DMetallicBox", FormatFloat(material.Metallic));
        SetText("Scene3DRoughnessBox", FormatFloat(material.Roughness));
        SetText("Scene3DNormalScaleBox", FormatFloat(material.NormalScale));
        SetText("Scene3DEmissiveRBox", FormatFloat(material.EmissiveR));
        SetText("Scene3DEmissiveGBox", FormatFloat(material.EmissiveG));
        SetText("Scene3DEmissiveBBox", FormatFloat(material.EmissiveB));

        var camera = HasScene3DComponent(selected, Scene3DCameraBit)
            ? selected.Camera
            : new HyrScene3DCameraComponent
            {
                VerticalFovRadians = 1.0471976f, NearPlane = 0.1f,
                FarPlane = 1000.0f, Exposure = 1.0f
            };
        SetText("Scene3DCameraFovBox", FormatFloat(camera.VerticalFovRadians));
        SetText("Scene3DCameraNearBox", FormatFloat(camera.NearPlane));
        SetText("Scene3DCameraFarBox", FormatFloat(camera.FarPlane));
        SetText("Scene3DCameraExposureBox", FormatFloat(camera.Exposure));

        var light = HasScene3DComponent(selected, Scene3DLightBit)
            ? selected.Light
            : new HyrScene3DLightComponent
            {
                Type = 2u, ColorR = 1.0f, ColorG = 1.0f, ColorB = 1.0f,
                Intensity = 1200.0f, Range = 12.0f
            };
        SetText("Scene3DLightTypeBox", light.Type.ToString(CultureInfo.InvariantCulture));
        SetText("Scene3DLightRedBox", FormatFloat(light.ColorR));
        SetText("Scene3DLightGreenBox", FormatFloat(light.ColorG));
        SetText("Scene3DLightBlueBox", FormatFloat(light.ColorB));
        SetText("Scene3DLightIntensityBox", FormatFloat(light.Intensity));
        SetText("Scene3DLightRangeBox", FormatFloat(light.Range));
        SetText("Scene3DLightInnerConeBox", FormatFloat(light.InnerConeRadians));
        SetText("Scene3DLightOuterConeBox", FormatFloat(light.OuterConeRadians));

        var body = HasScene3DComponent(selected, Scene3DRigidBodyBit)
            ? selected.RigidBody
            : new HyrScene3DRigidBodyComponent
            {
                Shape = 1u, Motion = 2u,
                HalfExtentX = 0.5f, HalfExtentY = 0.5f, HalfExtentZ = 0.5f,
                Radius = 0.5f, HalfHeight = 0.5f, Mass = 1.0f,
                Friction = 0.5f, Restitution = 0.05f,
                LinearDamping = 0.02f, AngularDamping = 0.04f
            };
        SetText("Scene3DBodyShapeBox", body.Shape.ToString(CultureInfo.InvariantCulture));
        SetText("Scene3DBodyMotionBox", body.Motion.ToString(CultureInfo.InvariantCulture));
        SetText("Scene3DBodyHalfXBox", FormatFloat(body.HalfExtentX));
        SetText("Scene3DBodyHalfYBox", FormatFloat(body.HalfExtentY));
        SetText("Scene3DBodyHalfZBox", FormatFloat(body.HalfExtentZ));
        SetText("Scene3DBodyRadiusBox", FormatFloat(body.Radius));
        SetText("Scene3DBodyHalfHeightBox", FormatFloat(body.HalfHeight));
        SetText("Scene3DBodyMassBox", FormatFloat(body.Mass));
        SetText("Scene3DBodyFrictionBox", FormatFloat(body.Friction));
        SetText("Scene3DBodyRestitutionBox", FormatFloat(body.Restitution));
        SetText("Scene3DBodyLinearDampingBox", FormatFloat(body.LinearDamping));
        SetText("Scene3DBodyAngularDampingBox", FormatFloat(body.AngularDamping));
    }

    private static bool HasScene3DComponent(HyrScene3DEntity entity, uint componentBit) =>
        (entity.ComponentMask & componentBit) != 0u;

    private static string DescribeScene3DComponents(uint mask)
    {
        var parts = new List<string>(4);
        if ((mask & Scene3DMeshBit) != 0u) parts.Add("MESH");
        if ((mask & Scene3DCameraBit) != 0u) parts.Add("CAM");
        if ((mask & Scene3DLightBit) != 0u) parts.Add("LIGHT");
        if ((mask & Scene3DRigidBodyBit) != 0u) parts.Add("BODY");
        return parts.Count == 0 ? "EMPTY" : string.Join(" · ", parts);
    }

    private void SetText(string controlName, string value) =>
        FindControl<TextBox>(controlName)!.Text = value;

    private static string FormatFloat(float value) =>
        value.ToString("0.###", CultureInfo.InvariantCulture);

    private async Task SaveScene3DAsync()
    {
        if (_session is null) return;
        try
        {
            var file = await StorageProvider.SaveFilePickerAsync(new FilePickerSaveOptions
            {
                Title = "Save HopeYouRise 3D scene",
                SuggestedFileName = "untitled.hyr3dscene",
                FileTypeChoices =
                [
                    new FilePickerFileType("HopeYouRise 3D Scene") { Patterns = ["*.hyr3dscene"] }
                ]
            });
            if (file is null) return;
            var bytes = _session.SaveScene3D();
            await using var stream = await file.OpenWriteAsync();
            await stream.WriteAsync(bytes);
            await stream.FlushAsync();
            FindControl<TextBlock>("Scene3DDocumentStatusText")!.Text = file.Name;
            AppendConsole($"Saved 3D scene {file.Name} ({bytes.Length:N0} bytes).");
        }
        catch (Exception exception)
        {
            AppendConsole($"3D scene save failed: {exception.Message}");
        }
    }

    private async Task LoadScene3DAsync()
    {
        if (_session is null) return;
        try
        {
            var files = await StorageProvider.OpenFilePickerAsync(new FilePickerOpenOptions
            {
                Title = "Open HopeYouRise 3D scene",
                AllowMultiple = false,
                FileTypeFilter =
                [
                    new FilePickerFileType("HopeYouRise 3D Scene") { Patterns = ["*.hyr3dscene"] },
                    new FilePickerFileType("All files") { Patterns = ["*"] }
                ]
            });
            if (files.Count == 0) return;
            await using var stream = await files[0].OpenReadAsync();
            using var memory = new MemoryStream();
            await stream.CopyToAsync(memory);
            if (memory.Length > 65_536)
            {
                throw new InvalidDataException("3D scene file exceeds the editor's bounded input limit.");
            }
            _session.LoadScene3D(memory.ToArray());
            RefreshScene3D();
            FindControl<TextBlock>("Scene3DDocumentStatusText")!.Text = files[0].Name;
            AppendConsole($"Loaded and validated 3D scene {files[0].Name}.");
        }
        catch (Exception exception)
        {
            AppendConsole($"3D scene load failed: {exception.Message}");
        }
    }

    private static float ParseFloat(string? value)
    {
        if (!float.TryParse(value, NumberStyles.Float, CultureInfo.InvariantCulture, out var parsed) ||
            !float.IsFinite(parsed))
        {
            throw new FormatException($"'{value}' is not a finite invariant-culture float.");
        }
        return parsed;
    }

    private static uint ParseUInt32(string? value)
    {
        if (!uint.TryParse(value, NumberStyles.None, CultureInfo.InvariantCulture, out var parsed))
        {
            throw new FormatException($"'{value}' is not a valid unsigned 32-bit integer.");
        }
        return parsed;
    }

    private static ulong ParseUInt64(string? value)
    {
        if (!ulong.TryParse(value, NumberStyles.None, CultureInfo.InvariantCulture, out var parsed) ||
            parsed == 0u)
        {
            throw new FormatException($"'{value}' is not a nonzero unsigned 64-bit asset ID.");
        }
        return parsed;
    }

    private void RefreshInspector()
    {
        var name = FindControl<TextBlock>("SelectedEntityText")!;
        var handle = FindControl<TextBlock>("SelectedHandleText");
        var width = FindControl<TextBlock>("SpriteWidthText")!;
        var height = FindControl<TextBlock>("SpriteHeightText")!;
        var layer = FindControl<TextBlock>("SpriteLayerText")!;
        var color = FindControl<TextBlock>("SpriteColorText")!;

        if (_selectedEntity is not { } entity || _session is null)
        {
            name.Text = "No selection";
            handle!.Text = "Select an entity in the hierarchy";
            FindControl<TextBox>("PositionXBox")!.Text = "0";
            FindControl<TextBox>("PositionYBox")!.Text = "0";
            FindControl<TextBox>("ScaleXBox")!.Text = "1";
            FindControl<TextBox>("ScaleYBox")!.Text = "1";
            width.Text = height.Text = layer.Text = color.Text = "—";
            FindControl<Button>("DeleteEntityButton")!.IsEnabled = false;
            FindControl<Button>("ApplyTransformButton")!.IsEnabled = false;
            return;
        }

        try
        {
            var current = _session.Snapshot(
                new HyrHandle(_session.GetInfo().WorldId, entity.Index, entity.Generation));
            _selectedEntity = current;
            name.Text = $"Sprite {current.Index:D3}";
            handle!.Text = $"WORLD {_session.GetInfo().WorldId:X} / ENTITY {current.Index} / GEN {current.Generation}";
            FindControl<TextBox>("PositionXBox")!.Text = FromQ16(current.Transform.X);
            FindControl<TextBox>("PositionYBox")!.Text = FromQ16(current.Transform.Y);
            FindControl<TextBox>("ScaleXBox")!.Text = FromQ16(current.Transform.SX);
            FindControl<TextBox>("ScaleYBox")!.Text = FromQ16(current.Transform.SY);
            width.Text = current.Sprite.Width.ToString(CultureInfo.InvariantCulture);
            height.Text = current.Sprite.Height.ToString(CultureInfo.InvariantCulture);
            layer.Text = current.Sprite.Layer.ToString(CultureInfo.InvariantCulture);
            color.Text = $"#{current.Sprite.Color:X8}";
            FindControl<Button>("DeleteEntityButton")!.IsEnabled = true;
            FindControl<Button>("ApplyTransformButton")!.IsEnabled = true;
        }
        catch (Exception exception)
        {
            _selectedEntity = null;
            name.Text = "Stale selection";
            handle!.Text = exception.Message;
            FindControl<Button>("DeleteEntityButton")!.IsEnabled = false;
            FindControl<Button>("ApplyTransformButton")!.IsEnabled = false;
        }
    }

    private void AppendConsole(string message)
    {
        var console = FindControl<TextBox>("ConsoleText")!;
        var stamp = DateTime.Now.ToString("HH:mm:ss", CultureInfo.InvariantCulture);
        console.Text = string.IsNullOrEmpty(console.Text)
            ? $"[{stamp}] {message}"
            : $"{console.Text}{Environment.NewLine}[{stamp}] {message}";
    }

    private void SetStatus(string text)
    {
        FindControl<TextBlock>("ViewportModeText")!.Text = text;
    }

    private static int ToQ16(double value)
    {
        if (!double.IsFinite(value))
        {
            throw new ArgumentOutOfRangeException(nameof(value), "Q16.16 values must be finite.");
        }

        var rounded = Math.Round(value * 65_536.0, MidpointRounding.AwayFromZero);
        if (!double.IsFinite(rounded) || rounded < int.MinValue || rounded > int.MaxValue)
        {
            throw new ArgumentOutOfRangeException(nameof(value), "Value is outside the signed Q16.16 representable range.");
        }

        return checked((int)rounded);
    }

    private static string FromQ16(int value) =>
        (value / 65_536.0).ToString("0.###", CultureInfo.InvariantCulture);

    private static double ParseNumber(string? value)
    {
        if (!double.TryParse(value, NumberStyles.Float, CultureInfo.InvariantCulture, out var parsed))
        {
            throw new FormatException($"'{value}' is not a valid invariant-culture number.");
        }

        return parsed;
    }

    protected override void OnClosed(EventArgs e)
    {
        _frameTimer.Stop();
        _session?.Dispose();
        _viewportBitmap?.Dispose();
        base.OnClosed(e);
    }
}
