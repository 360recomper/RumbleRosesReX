using System.Security.Cryptography;

namespace RRXXLauncher;

public static class JapaneseMedia
{
    const string Cache = "japanese-media";
    static readonly (string Path, long Size, string Hash)[] Files =
    {
        ("pac/sound.pac", 128059392, "5c441929d2803339be46940016f9e24dcf4671a6075052586d13b22b1eef56e3"),
        ("movies/movie000.wmv", 109502038, "7c5b8de4d487e5ed483e53812ee99ceff3f72445f48daf25a19510cb60a5b3fe"),
        ("movies/movie001.wmv", 89206338, "727e25dbb940aedfdc401230ab3f28bc9a2819f3817d0f14a0d73ac0602e6105")
    };

    const string ChoiceFile = "japanese-voices.txt";

    public static bool Selected(string gameDir, DiscRegion region)
    {
        string path = Path.Combine(gameDir, ChoiceFile);
        string? line = File.Exists(path) ? File.ReadLines(path).FirstOrDefault() : null;
        return region == DiscRegion.Japan ? line != "japan:off" : line == "usa:on";
    }

    static string? Conflict(DiscRegion region, string? mods)
    {
        if (string.IsNullOrEmpty(mods)) return null;
        string[] targets = region == DiscRegion.Japan
            ? ["pac/sound_e.pac"]
            : ["pac/sound_e.pac", "movies/movie100.wmv", "movies/movie101.wmv"];
        foreach (var path in targets)
            if (File.Exists(Path.Combine(mods, path)))
                return $"Japanese voices unavailable. A mod replaces {path}. Disable the conflicting mod to use Japanese voices.";
        return null;
    }

    public static string? CheckLaunch(string gameDir, DiscRegion region, string? enabledModsRoot)
    {
        return Selected(gameDir, region) ? CheckMedia(gameDir, region, enabledModsRoot) : null;
    }

    static string? CheckMedia(string gameDir, DiscRegion region, string? enabledModsRoot)
    {
        if (Conflict(region, enabledModsRoot) is { } reason) return reason;
        var bank = Files[0];
        if (region == DiscRegion.Japan && !Matches(Path.Combine(gameDir, "assets", bank.Path), bank.Size, bank.Hash))
            return $"Missing or damaged {bank.Path}. Repair the game in Setup with your Japanese ISO.";
        if (region == DiscRegion.Usa && InvalidFile(gameDir) is { } path)
            return $"Japanese media is missing or damaged at {path}. Turn Japanese voices off and back on in Setup to reimport.";
        return null;
    }

    public static void Select(string gameDir, DiscRegion region, bool enabled, string? enabledModsRoot = null)
    {
        if (enabled && CheckMedia(gameDir, region, enabledModsRoot) is { } reason)
            throw new InvalidDataException(reason);
        var file = Path.Combine(gameDir, ChoiceFile);
        string temp = file + "." + Guid.NewGuid().ToString("N");
        try
        {
            File.WriteAllText(temp, (region == DiscRegion.Japan ? "japan:" : "usa:") + (enabled ? "on" : "off"));
            File.Move(temp, file, true);
        }
        finally { File.Delete(temp); }
    }

    static bool Matches(string path, long size, string hash)
    {
        var file = new FileInfo(path);
        if (!file.Exists || file.Length != size) return false;
        using var stream = file.OpenRead();
        return Convert.ToHexString(SHA256.HashData(stream)).Equals(hash, StringComparison.OrdinalIgnoreCase);
    }

    static void RejectLink(string path)
    {
        if ((File.GetAttributes(path) & FileAttributes.ReparsePoint) != 0)
            throw new InvalidDataException($"Choose an ordinary folder without links: {path}");
    }

    // Only a cache containing our own three paths can be replaced or removed.
    static void CheckCache(string root)
    {
        RejectLink(root);
        foreach (var dir in Directory.EnumerateFileSystemEntries(root))
        {
            RejectLink(dir);
            if (!Directory.Exists(dir) || Path.GetFileName(dir) is not ("pac" or "movies"))
                throw new InvalidDataException($"Unexpected item in media folder: {dir}");
            foreach (var file in Directory.EnumerateFileSystemEntries(dir))
            {
                RejectLink(file);
                if (Directory.Exists(file) || !Files.Any(f => Path.Combine(root, f.Path.Replace('/', Path.DirectorySeparatorChar)) == file))
                    throw new InvalidDataException($"Unexpected item in media folder: {file}");
            }
        }
    }

    static string? InvalidFile(string gameDir)
    {
        var root = Path.Combine(gameDir, Cache);
        if (Directory.Exists(root)) CheckCache(root);
        foreach (var f in Files)
            if (!Matches(Path.Combine(root, f.Path), f.Size, f.Hash)) return f.Path;
        return null;
    }

    public static bool Ready(string gameDir) => InvalidFile(gameDir) == null;

    public static void Import(string source, string gameDir, IProgress<(string, double)> progress, CancellationToken ct)
    {
        ct.ThrowIfCancellationRequested();
        if (Ready(gameDir)) return;
        using var iso = Directory.Exists(source) ? null : new Xgd(source);
        if (iso != null)
        {
            if (Disc.Read(iso) != DiscRegion.Japan)
                throw new InvalidDataException("Choose the Japanese disc for Japanese voices.");
        }
        else
        {
            RejectLink(source);
            string exe = Path.Combine(source, "default.xex");
            if (File.Exists(exe))
            {
                RejectLink(exe);
                if (Disc.Installed(source) != DiscRegion.Japan)
                    throw new InvalidDataException("Choose an extracted Japanese disc folder.");
            }
        }

        string target = Path.Combine(gameDir, Cache);
        string stage = target + "." + Guid.NewGuid().ToString("N");
        string previous = stage + ".old";
        Directory.CreateDirectory(stage);
        try
        {
            for (int i = 0; i < Files.Length; ++i)
            {
                var (path, size, hash) = Files[i];
                ct.ThrowIfCancellationRequested();
                progress.Report((path, (double)i / Files.Length));
                var dest = Path.Combine(stage, path);
                Directory.CreateDirectory(Path.GetDirectoryName(dest)!);
                using (var output = new FileStream(dest, FileMode.CreateNew, FileAccess.Write))
                {
                    if (iso != null)
                    {
                        var entries = iso.Entries.Where(e => e.Path.Equals(path, StringComparison.OrdinalIgnoreCase)).ToArray();
                        if (entries.Length != 1 || entries[0].Size != size)
                            throw new InvalidDataException($"Missing, duplicate or invalid Japanese file: {path}");
                        iso.CopyEntry(entries[0], output, ct);
                    }
                    else
                    {
                        var file = Path.Combine(source, path);
                        if (!File.Exists(file)) throw new InvalidDataException($"Missing Japanese file: {path}");
                        RejectLink(Path.GetDirectoryName(file)!);
                        RejectLink(file);
                        using var input = File.OpenRead(file);
                        if (input.Length != size) throw new InvalidDataException($"Wrong size for {path}");
                        input.CopyToAsync(output, 1 << 20, ct).GetAwaiter().GetResult();
                    }
                }
                if (!Matches(dest, size, hash)) throw new InvalidDataException($"Japanese file failed verification: {path}");
            }

            ct.ThrowIfCancellationRequested();
            if (Directory.Exists(target))
            {
                CheckCache(target);
                Directory.Move(target, previous);
            }
            try { Directory.Move(stage, target); }
            catch
            {
                if (Directory.Exists(previous)) Directory.Move(previous, target);
                throw;
            }
            if (Directory.Exists(previous)) Directory.Delete(previous, true);
        }
        finally
        {
            if (Directory.Exists(stage)) Directory.Delete(stage, true);
        }
    }
}
