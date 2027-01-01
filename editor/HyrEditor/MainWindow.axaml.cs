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

    private readonly DispatcherTimer _frameTimer;
    private HyrEditorSession? _session;
    private WriteableBitmap? _viewportBitmap;
    private HyrEditorEntityInfo? _selectedEntity;
    private bool _isRefreshing;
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
        FindControl<Button>("VfxEmitButton")!.Click += (_, _) => EmitVfxBurst();
        FindControl<Button>("VfxClearButton")!.Click += (_, _) => ClearVfx();
        FindControl<Button>("VfxStreamStartButton")!.Click += (_, _) => StartVfxStream();
        FindControl<Button>("VfxStreamStopButton")!.Click += (_, _) => StopVfxStream();
        FindControl<ListBox>("EntityList")!.SelectionChanged += OnEntitySelectionChanged;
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
            var vfx = _session.GetVfxInfo();
            FindControl<TextBlock>("VfxStatsText")!.Text =
                $"{vfx.ActiveParticles:N0} PARTICLES · {vfx.ActiveEmitters:N0} EMITTERS · {vfx.DroppedParticles:N0} DROPPED";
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

    private void EmitVfxBurst()
    {
        if (_session is null) return;

        try
        {
            if (!uint.TryParse(FindControl<TextBox>("VfxCountBox")!.Text,
                NumberStyles.None, CultureInfo.InvariantCulture, out var count) ||
                count is 0 or > 1024)
            {
                throw new FormatException("Particle count must be between 1 and 1024.");
            }

            if (!uint.TryParse(FindControl<TextBox>("VfxLifeBox")!.Text,
                NumberStyles.None, CultureInfo.InvariantCulture, out var lifetime) ||
                lifetime is 0 or > 4096)
            {
                throw new FormatException("Particle lifetime must be between 1 and 4096 ticks.");
            }

            var size = ToQ16(ParseNumber(FindControl<TextBox>("VfxSizeBox")!.Text));
            if (size <= 0) throw new FormatException("Particle size must be greater than zero.");
            var x = ToQ16(ParseNumber(FindControl<TextBox>("VfxXBox")!.Text));
            var y = ToQ16(ParseNumber(FindControl<TextBox>("VfxYBox")!.Text));
            var gravityY = ToQ16(ParseNumber(FindControl<TextBox>("VfxGravityBox")!.Text));
            var shapeIndex = FindControl<ComboBox>("VfxShapeBox")!.SelectedIndex;
            if (shapeIndex < 0 || shapeIndex > 4) shapeIndex = 0;

            var config = new HyrVfxEmitterConfig
            {
                Particle = new HyrParticleConfig
                {
                    OriginXQ16 = x,
                    OriginYQ16 = y,
                    VelocityXMinQ16 = ToQ16(-110),
                    VelocityXMaxQ16 = ToQ16(110),
                    VelocityYMinQ16 = ToQ16(-260),
                    VelocityYMaxQ16 = ToQ16(-60),
                    GravityYQ16 = gravityY,
                    SizeMinQ16 = size,
                    SizeMaxQ16 = size,
                    LifetimeMinTicks = lifetime,
                    LifetimeMaxTicks = lifetime,
                    ColorArgb = 0xFFFFD400,
                    Layer = 100
                },
                WidthQ16 = ToQ16(120),
                HeightQ16 = ToQ16(100),
                RadiusQ16 = ToQ16(56),
                Shape = (byte)shapeIndex,
                Enabled = 1
            };

            _session.EmitVfxBurst(config, count);
            var shapeName = (FindControl<ComboBox>("VfxShapeBox")!.SelectedItem as ComboBoxItem)?.Content?.ToString() ?? "Point";
            AppendConsole($"Emitted {count} particles from {shapeName}.");
            SetStatus("VFX BURST COMMITTED");
        }
        catch (Exception exception)
        {
            AppendConsole($"VFX emission rejected: {exception.Message}");
            SetStatus("VFX INPUT ERROR");
        }
    }

    private void StartVfxStream()
    {
        if (_session is null) return;
        try
        {
            var rate = ToQ16(ParseNumber(FindControl<TextBox>("VfxRateBox")!.Text));
            if (rate <= 0)
                throw new FormatException("Particle rate must be greater than zero and no more than 32767 per second.");

            if (!uint.TryParse(FindControl<TextBox>("VfxLifeBox")!.Text,
                NumberStyles.None, CultureInfo.InvariantCulture, out var lifetime) ||
                lifetime is 0 or > 4096)
                throw new FormatException("Particle lifetime must be between 1 and 4096 ticks.");

            var size = ToQ16(ParseNumber(FindControl<TextBox>("VfxSizeBox")!.Text));
            if (size <= 0) throw new FormatException("Particle size must be greater than zero.");
            var shapeIndex = FindControl<ComboBox>("VfxShapeBox")!.SelectedIndex;
            if (shapeIndex < 0 || shapeIndex > 4) shapeIndex = 0;

            var config = new HyrVfxEmitterConfig
            {
                Particle = new HyrParticleConfig
                {
                    OriginXQ16 = ToQ16(ParseNumber(FindControl<TextBox>("VfxXBox")!.Text)),
                    OriginYQ16 = ToQ16(ParseNumber(FindControl<TextBox>("VfxYBox")!.Text)),
                    VelocityXMinQ16 = ToQ16(-110),
                    VelocityXMaxQ16 = ToQ16(110),
                    VelocityYMinQ16 = ToQ16(-260),
                    VelocityYMaxQ16 = ToQ16(-60),
                    GravityYQ16 = ToQ16(ParseNumber(FindControl<TextBox>("VfxGravityBox")!.Text)),
                    SizeMinQ16 = size,
                    SizeMaxQ16 = size,
                    LifetimeMinTicks = lifetime,
                    LifetimeMaxTicks = lifetime,
                    ColorArgb = 0xFFFFD400,
                    Layer = 100
                },
                ParticlesPerSecondQ16 = (uint)rate,
                WidthQ16 = ToQ16(120),
                HeightQ16 = ToQ16(100),
                RadiusQ16 = ToQ16(56),
                Shape = (byte)shapeIndex,
                Enabled = 1
            };

            _session.StartVfxStream(config);
            AppendConsole($"Started continuous VFX emission at {rate / 65536.0:F2} particles/second.");
            SetStatus("VFX STREAM ACTIVE");
        }
        catch (Exception exception)
        {
            AppendConsole($"VFX stream rejected: {exception.Message}");
            SetStatus("VFX INPUT ERROR");
        }
    }

    private void StopVfxStream()
    {
        if (_session is null) return;
        try
        {
            _session.StopVfxStream();
            AppendConsole("Stopped continuous VFX emission.");
            SetStatus("VFX STREAM STOPPED");
        }
        catch (Exception exception)
        {
            AppendConsole($"VFX stream stop failed: {exception.Message}");
        }
    }

    private void ClearVfx()
    {
        if (_session is null) return;
        try
        {
            _session.ClearVfx();
            AppendConsole("Cleared VFX preview state.");
        }
        catch (Exception exception)
        {
            AppendConsole($"VFX clear failed: {exception.Message}");
        }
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
            RefreshScene();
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
