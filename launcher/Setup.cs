namespace RRXXLauncher;

/// <summary>First-run work: ISO -> game\assets, DLC packages -> saves\...\00000002 + headers.</summary>
public static class Setup
{
    static string? ModsFolder()
    {
        var toml = new Toml();
        if (!toml.GetBool("mods_enabled", true)) return null;
        string path = toml.GetStr("mods_root", "");
        return string.IsNullOrEmpty(path) ? Paths.Mods : Path.GetFullPath(path, Paths.Game);
    }

    public static string? MediaWarning()
    {
        try
        {
            return Paths.InstalledRegion is { } region
                ? JapaneseMedia.CheckLaunch(Paths.Game, region, ModsFolder()) : null;
        }
        catch (Exception ex) when (ex is InvalidDataException or IOException or UnauthorizedAccessException or ArgumentException)
        {
            return "Japanese voices unavailable. Check the files in Setup. " + ex.Message;
        }
    }

    // False asks Setup to show the source pickers without changing the saved choice.
    public static bool ChangeVoices(bool enabled, string? source, IProgress<(string, double)> progress, CancellationToken ct)
    {
        if (!Paths.IsInstalled || Paths.InstalledRegion is not { } region)
            throw new InvalidDataException("Install a supported disc first.");
        if (Updater.GameRunning()) throw new InvalidOperationException("Close the game first.");
        if (enabled && region == DiscRegion.Usa && !JapaneseMedia.Ready(Paths.Game))
        {
            if (source == null) return false;
            JapaneseMedia.Import(source, Paths.Game, progress, ct);
        }
        ct.ThrowIfCancellationRequested();
        if (Updater.GameRunning()) throw new InvalidOperationException("Close the game first.");
        JapaneseMedia.Select(Paths.Game, region, enabled, ModsFolder());
        return true;
    }

    /// <summary>repair = rewrite every file even when the size matches (fixes a modified stock pac).</summary>
    public static void ImportIso(string iso, IProgress<(string, double)> progress, CancellationToken ct, bool repair = false)
    {
        using var xgd = new Xgd(iso);
        progress.Report(("Checking game version...", 0));
        var incoming = Disc.Read(xgd);
        if (Updater.GameRunning()) throw new InvalidOperationException("Close the game first.");
        if (!File.Exists(Paths.GameExe)) throw new InvalidDataException("Install the game program first.");
        var xex = Path.Combine(Paths.Assets, "default.xex");
        if (File.Exists(Paths.ImportMarker))
        {
            if (Enum.TryParse<DiscRegion>(File.ReadAllText(Paths.ImportMarker), out var previous))
                Disc.CheckRepair(previous, incoming);
            else
                Disc.CheckRepair(DiscRegion.Usa, incoming); // Older interrupted imports were USA only.
        }
        if (File.Exists(xex)) Disc.CheckRepair(Disc.Installed(Paths.Assets), incoming);
        if (File.Exists(Path.Combine(Paths.Assets, "pac/_startup_usa.pac"))) Disc.CheckRepair(DiscRegion.Usa, incoming);
        if (File.Exists(Path.Combine(Paths.Assets, "pac/_startup_jpn.pac"))) Disc.CheckRepair(DiscRegion.Japan, incoming);
        ct.ThrowIfCancellationRequested();
        repair |= Directory.Exists(Paths.Assets);
        Paths.InvalidateRegion();
        File.WriteAllText(Paths.ImportMarker, incoming.ToString());
        xgd.ExtractAll(Paths.Assets, progress, ct, repair);
        if (Disc.Installed(Paths.Assets) != incoming)
            throw new InvalidDataException("Installed game version differs from the selected disc.");
        Paths.InvalidateRegion();
        File.Delete(Paths.ImportMarker);
    }

    /// <summary>The step after the disc files are in place, on builds with the native renderer: (re)builds its shader
    /// cache from the new files, whichever renderer is picked, so switching to Native later is instant. A failed build
    /// never fails the install; with no usable cache left, a Native choice goes back to Emulated. Returns the text to
    /// add to the install message ("" = nothing to say).</summary>
    public static string BuildShaderCacheAfterImport(IProgress<(string, double)> progress, CancellationToken ct)
    {
        if (!NativeRenderer.Available) return "";
        const string Busy = "Building the native renderer's shader cache...";
        progress.Report((Busy, 0));
        ShaderCache.Result r;
        // Cancel here stops only the cache build: the game files are already in, and Play builds the cache.
        try { r = ShaderCache.Build(Paths.Assets, new Progress<string>(s => progress.Report((Busy + " " + s, 0.5))), ct); }
        catch (OperationCanceledException) { return "\nThe shader cache build was cancelled; it is built when you press Play."; }
        if (r.Ok) return "";
        bool fellBack = !r.ThisRunOnly && !ShaderCache.Current && NativeRenderer.Chosen;
        if (fellBack) NativeRenderer.UseEmulated();
        return "\nThe native renderer's shader cache could not be built" + (fellBack ? ", so the renderer is set back to Emulated" : "") +
               ":\n" + r.Message + "\nDetails: launcher-native.log";
    }

    /// <summary>Scans a folder (recursively) for DLC packages; returns (imported, skipped, failed) messages.</summary>
    public static List<string> ImportDlc(string folder, IProgress<(string, double)> progress, CancellationToken ct)
    {
        var log = new List<string>();
        var files = Directory.GetFiles(folder, "*", SearchOption.AllDirectories);
        int ok = 0, i = 0;
        foreach (var path in files)
        {
            ct.ThrowIfCancellationRequested();
            progress.Report((Path.GetFileName(path), (double)i++ / Math.Max(1, files.Length)));
            try
            {
                using var pkg = new Stfs(path);
                if (pkg.ContentType != 2) { log.Add($"skipped (not DLC): {Path.GetFileName(path)}"); continue; }
                var name = Path.GetFileName(path);
                pkg.Extract(Path.Combine(Paths.Dlc, name));
                Costumes.WriteHeader(name, null);
                ok++;
            }
            catch (InvalidDataException ex) when (ex.Message == "not an STFS package") { /* unrelated file */ }
            catch (Exception ex) { log.Add($"failed: {Path.GetFileName(path)} ({ex.Message})"); }
        }
        log.Insert(0, $"{ok} DLC package(s) imported.");
        return log;
    }
}
