using System.IO.Compression;
using System.Security.Cryptography;

namespace RRXXLauncher;

static class TitleUpdate
{
    sealed record Update(string MediaId, string PackageHash, string PatchHash);
    static readonly Update Usa = new("1A6D4362",
        "A0CA0320202D0263D94C889F8F8D30F07AA2C04672EDBD520C77FBF046050B31",
        "e95b624196e630e81505062aef595e4686e759b0855bd19d869787a39fb8083e");
    static readonly Update Japan = new("638D2D9F",
        "3FE7B98A346CA736D5D4070632B90F51060728C519D5A9520D09045C2C570E2D",
        "e54b68923479cb68de3c29fcae35f658f37a398af17756209b6c08ce2010ae4c");

    static Update ForDisc(DiscRegion region) => region switch
    {
        DiscRegion.Usa => Usa,
        DiscRegion.Japan => Japan,
        _ => throw new InvalidDataException("No game update for this disc.")
    };

    const int PackageSize = 376832;
    const string Xex = "default.xex";
    const string Patch = "default.xexp";

    public static bool IsInstalled => Directory.Exists(Paths.Tu2Assets);
    public static bool CanPlay => Paths.IsInstalled && File.Exists(Paths.Tu2Exe) &&
        Paths.InstalledRegion is { } region && Matches(Paths.Tu2Assets, region);

    public static void Install(string folder, IProgress<(string, double)> progress, CancellationToken ct)
    {
        if (!Paths.IsInstalled) throw new InvalidOperationException("Install the game files first.");
        if (!File.Exists(Paths.Tu2Exe)) throw new InvalidOperationException("Install a Recomp release that supports Title Update 2.");
        RequireGameClosed();
        var region = Disc.Installed(Paths.Assets);
        var update = ForDisc(region);

        string stage = Path.Combine(Paths.Assets, $".tu2-install-{Guid.NewGuid():N}");
        Directory.CreateDirectory(stage);
        try
        {
            progress.Report(("Looking for the game update...", 0));
            string package = Path.Combine(stage, "update.stfs");
            CopyMatchingPackage(folder, package, update, ct);
            using (var stfs = new Stfs(package))
            {
                if (stfs.ContentType != 0x000B0000 || stfs.Extract(stage) != 1)
                    throw new InvalidDataException("Unexpected game update package contents.");
            }
            File.Delete(package);
            File.Copy(Path.Combine(Paths.Assets, Xex), Path.Combine(stage, Xex));
            if (!Matches(stage, region)) throw new InvalidDataException("The game update files failed verification.");
            ct.ThrowIfCancellationRequested();

            if (IsInstalled)
            {
                if (!Matches(Paths.Tu2Assets, region))
                    throw new InvalidOperationException("Remove the incomplete or mismatched game update before installing it again.");
                return;
            }

            RequireGameClosed();
            ct.ThrowIfCancellationRequested();
            Directory.Move(stage, Paths.Tu2Assets);
            progress.Report(("Game update installed.", 1));
        }
        finally { CleanStage(stage); }
    }

    public static void Remove()
    {
        RequireGameClosed();
        if (!IsInstalled) return;

        string stage = Path.Combine(Paths.Assets, $".tu2-remove-{Guid.NewGuid():N}");
        Directory.Move(Paths.Tu2Assets, stage);
        CleanStage(stage);
    }

    static void CopyMatchingPackage(string folder, string destination, Update update, CancellationToken ct)
    {
        var options = new EnumerationOptions { RecurseSubdirectories = true, AttributesToSkip = FileAttributes.ReparsePoint };
        byte[] bytes = new byte[PackageSize];
        foreach (string path in Directory.EnumerateFiles(folder, "*", options))
        {
            ct.ThrowIfCancellationRequested();
            if (!TryReadPackage(path, bytes, update, ct)) continue;
            ct.ThrowIfCancellationRequested();
            File.WriteAllBytes(destination, bytes);
            return;
        }
        throw new InvalidDataException($"No verified Title Update 2 package for Media ID {update.MediaId} was found in this folder.");
    }

    static bool TryReadPackage(string path, byte[] bytes, Update update, CancellationToken ct)
    {
        try
        {
            var file = new FileInfo(path);
            if (file.Length == PackageSize)
            {
                using var source = file.OpenRead();
                if (IsMatchingPackage(source, bytes, update)) return true;
            }

            if (!file.Extension.Equals(".zip", StringComparison.OrdinalIgnoreCase)) return false;
            using var archive = ZipFile.OpenRead(path);
            foreach (var entry in archive.Entries)
            {
                ct.ThrowIfCancellationRequested();
                if (entry.Length != PackageSize) continue;
                try
                {
                    using var source = entry.Open();
                    if (IsMatchingPackage(source, bytes, update)) return true;
                }
                catch (InvalidDataException) { /* other entries can still contain the update */ }
            }
        }
        catch (Exception ex) when (ex is IOException or InvalidDataException or UnauthorizedAccessException)
        {
            // An unreadable file or broken ZIP can sit next to the matching package.
        }
        return false;
    }

    static bool IsMatchingPackage(Stream source, byte[] bytes, Update update) =>
        source.ReadAtLeast(bytes, bytes.Length, throwOnEndOfStream: false) == bytes.Length &&
        source.ReadByte() == -1 && Convert.ToHexString(SHA256.HashData(bytes)) == update.PackageHash;

    static bool Matches(string directory, DiscRegion region)
    {
        string patch = Path.Combine(directory, Patch);
        try
        {
            return File.Exists(patch) && Disc.Installed(Paths.Assets) == region && Disc.Installed(directory) == region &&
                Updater.Sha256(patch) == ForDisc(region).PatchHash;
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException or InvalidDataException)
        {
            return false;
        }
    }

    static void RequireGameClosed()
    {
        if (Updater.GameRunning()) throw new InvalidOperationException("Close the game first.");
    }

    static void CleanStage(string stage)
    {
        try { if (Directory.Exists(stage)) Directory.Delete(stage, recursive: true); }
        catch (IOException ex) { NativeRenderer.Log("TU2 cleanup: " + ex.Message); }
        catch (UnauthorizedAccessException ex) { NativeRenderer.Log("TU2 cleanup: " + ex.Message); }
    }
}
