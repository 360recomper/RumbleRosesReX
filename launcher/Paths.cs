namespace RRXXLauncher;

/// <summary>All paths are relative to the folder holding the launcher exe.</summary>
public static class Paths
{
    public static readonly string Root =
        Path.GetDirectoryName(Environment.ProcessPath) ?? AppContext.BaseDirectory;
    public static string Game => Path.Combine(Root, "game");
    public static string Assets => Path.Combine(Game, "assets");
    public static string GameExe => Path.Combine(Game, "rumble_roses_xx.exe");
    public static string Tu2Exe => Path.Combine(Game, "rumble_roses_xx_tu2.exe");
    public static string Tu2Assets => Path.Combine(Assets, "tu2");
    public static IReadOnlyList<string> GameProcessNames { get; } = new[] { "rumble_roses_xx", "rumble_roses_xx_tu2" };
    public static string Toml => Path.Combine(Game, "RumbleRosesReX.toml");
    public static string Mods => Path.Combine(Root, "mods");
    public static string CostumeMods => Path.Combine(Mods, "costumes");
    public static string Saves => Path.Combine(Root, "saves");
    public static string Backups => Path.Combine(Root, "save-backups");
    public static string Title => Path.Combine(Saves, "0000000000000000", "4B4E07D1");
    public static string Dlc => Path.Combine(Title, "00000002");
    public static string DlcHeaders => Path.Combine(Title, "Headers", "00000002");
    public static string Config => Path.Combine(Root, "launcher.json");

    public static string ImportMarker => Path.Combine(Game, ".iso-import-unfinished");

    static (long size, long ticks, DiscRegion? region)? cached;
    public static DiscRegion? InstalledRegion
    {
        get
        {
            try
            {
                var file = new FileInfo(Path.Combine(Assets, "default.xex"));
                if (!file.Exists) return null;
                if (cached is { } c && c.size == file.Length && c.ticks == file.LastWriteTimeUtc.Ticks)
                    return c.region;
                var region = Disc.Installed(Assets);
                cached = (file.Length, file.LastWriteTimeUtc.Ticks, region);
                return region;
            }
            catch (Exception ex) when (ex is IOException or UnauthorizedAccessException or InvalidDataException)
            {
                return null;
            }
        }
    }

    public static void InvalidateRegion() => cached = null;

    public static bool SupportsTitleUpdate => IsInstalled && InstalledRegion == DiscRegion.Usa;
    public static bool IsInstalled => File.Exists(GameExe) && !File.Exists(ImportMarker) && InstalledRegion.HasValue;
}
