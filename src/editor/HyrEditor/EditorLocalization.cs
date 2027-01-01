using System.Text.Json;

namespace HopeYouRise.Editor;

internal static class EditorLocalization
{
    private static JsonDocument? _catalog;

    public static IReadOnlyList<(string Tag, string Name)> Languages { get; private set; } =
        new[] { ("en", "English") };

    public static void Load()
    {
        if (_catalog is not null) return;
        var path = Path.Combine(AppContext.BaseDirectory, "i18n", "catalogs.v1.json");
        if (!File.Exists(path))
        {
            var candidate = Path.GetFullPath(Path.Combine(AppContext.BaseDirectory, "..", "..", "..", "..", "..", "i18n", "catalogs.v1.json"));
            if (File.Exists(candidate)) path = candidate;
        }
        if (!File.Exists(path)) return;

        try
        {
            _catalog = JsonDocument.Parse(File.ReadAllText(path));
            var locales = _catalog.RootElement.GetProperty("locales");
            Languages = locales.EnumerateObject()
                .Select(pair => (pair.Name, pair.Value.GetProperty("name").GetString() ?? pair.Name))
                .ToArray();
        }
        catch (Exception)
        {
            _catalog?.Dispose();
            _catalog = null;
        }
    }

    public static string Translate(string locale, string messageId, string fallback)
    {
        Load();
        if (_catalog is null) return fallback;
        var locales = _catalog.RootElement.GetProperty("locales");
        if (locales.TryGetProperty(locale, out var selected) &&
            selected.TryGetProperty("messages", out var selectedMessages) &&
            selectedMessages.TryGetProperty(messageId, out var translated) &&
            translated.ValueKind == JsonValueKind.String)
        {
            return translated.GetString() ?? fallback;
        }
        if (locales.TryGetProperty("en", out var source) &&
            source.TryGetProperty("messages", out var sourceMessages) &&
            sourceMessages.TryGetProperty(messageId, out var sourceText) &&
            sourceText.ValueKind == JsonValueKind.String)
        {
            return sourceText.GetString() ?? fallback;
        }
        return fallback;
    }

    public static string Normalize(string? tag)
    {
        if (string.IsNullOrWhiteSpace(tag)) return "en";
        try
        {
            var culture = System.Globalization.CultureInfo.GetCultureInfo(tag);
            var canonical = culture.Name;
            if (canonical.StartsWith("uk-", StringComparison.OrdinalIgnoreCase)) return "uk";
            if (canonical.StartsWith("ru-", StringComparison.OrdinalIgnoreCase)) return "ru";
            if (canonical.Equals("zh-CN", StringComparison.OrdinalIgnoreCase) ||
                canonical.Equals("zh-SG", StringComparison.OrdinalIgnoreCase)) return "zh-Hans";
            if (canonical.StartsWith("pt-BR", StringComparison.OrdinalIgnoreCase)) return "pt-BR";
            var language = canonical.Split('-')[0].ToLowerInvariant();
            return Languages.Any(item => item.Tag == language) ? language : "en";
        }
        catch (CultureNotFoundException) { return "en"; }
    }
}
