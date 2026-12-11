using System.IO.Compression;
using System.Security.Cryptography;

namespace RRXXLauncher;

static class TitleUpdate
{
    const string MediaId = "1A6D4362";
    const string PackageName = "TU_15KS1UH_000000C000000.00000000000G3";
    const int PackageSize = 376832;
    const string PackageHash = "A0CA0320202D0263D94C889F8F8D30F07AA2C04672EDBD520C77FBF046050B31";
    const string PatchHash = "e95b624196e630e81505062aef595e4686e759b0855bd19d869787a39fb8083e";
    const string Xex = "default.xex";
    const string Patch = "default.xexp";

    public static bool IsInstalled => Directory.Exists(Paths.Tu2Assets);
    public static bool CanPlay => Paths.IsInstalled && File.Exists(Paths.Tu2Exe) &&
        File.Exists(Path.Combine(Paths.Tu2Assets, Xex)) && File.Exists(Path.Combine(Paths.Tu2Assets, Patch));

    public static void Install(string zipPath, IProgress<(string, double)> progress, CancellationToken ct)
    {
        if (!Paths.IsInstalled) throw new InvalidOperationException("Install the game files first.");
        if (!File.Exists(Paths.Tu2Exe)) throw new InvalidOperationException("This release does not include the TU2 game executable.");
        RequireGameClosed();

        string stage = Path.Combine(Paths.Assets, $".tu2-install-{Guid.NewGuid():N}");
        Directory.CreateDirectory(stage);
        try
        {
            progress.Report(("Checking the TU2 ZIP...", 0));
            string package = Path.Combine(stage, "update.stfs");
            CopyMatchingPackage(zipPath, package, ct);
            using (var stfs = new Stfs(package))
            {
                if (stfs.ContentType != 0x000B0000 || stfs.Extract(stage) != 1)
                    throw new InvalidDataException("Unexpected TU2 package contents.");
            }
            File.Delete(package);
            File.Copy(Path.Combine(Paths.Assets, Xex), Path.Combine(stage, Xex));
            if (!Matches(stage)) throw new InvalidDataException("TU2 files failed verification.");
            ct.ThrowIfCancellationRequested();

            if (IsInstalled)
            {
                if (!Matches(Paths.Tu2Assets))
                    throw new InvalidOperationException("TU2 is incomplete. Remove TU2 before reinstalling it.");
                return;
            }

            RequireGameClosed();
            ct.ThrowIfCancellationRequested();
            Directory.Move(stage, Paths.Tu2Assets);
            progress.Report(("TU2 installed", 1));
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

    static void CopyMatchingPackage(string zipPath, string destination, CancellationToken ct)
    {
        using var archive = ZipFile.OpenRead(zipPath);
        byte[] bytes = new byte[PackageSize];
        bool found = false;
        foreach (var entry in archive.Entries)
        {
            ct.ThrowIfCancellationRequested();
            if (entry.Length != PackageSize || !entry.Name.Equals(PackageName, StringComparison.OrdinalIgnoreCase)) continue;
            using var source = entry.Open();
            source.ReadExactly(bytes);
            if (source.ReadByte() != -1 || Convert.ToHexString(SHA256.HashData(bytes)) != PackageHash) continue;
            if (found) throw new InvalidDataException("The ZIP contains duplicate matching TU2 packages.");
            File.WriteAllBytes(destination, bytes);
            found = true;
        }
        if (!found) throw new InvalidDataException($"No verified Rumble Roses XX TU2 package for Media ID {MediaId} was found in the ZIP.");
    }

    static bool Matches(string directory)
    {
        string xex = Path.Combine(directory, Xex);
        string patch = Path.Combine(directory, Patch);
        if (!File.Exists(xex) || !File.Exists(patch)) return false;
        using var source = File.OpenRead(xex);
        return Convert.ToHexString(SHA1.HashData(source)).Equals(Xgd.XexSha1, StringComparison.OrdinalIgnoreCase)
            && Updater.Sha256(patch) == PatchHash;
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
