using System.IO.Compression;
using RRXXLauncher;

static class Tu2Test
{
    static void Check(bool ok, string name)
    {
        if (!ok) throw new Exception(name);
        Console.WriteLine("PASS " + name);
    }

    static void LoadingSettings()
    {
        var tab = new RRXXLauncher.Tabs.SettingsTab();
        using var view = tab.View;
        static IEnumerable<Control> Descendants(Control parent)
        {
            foreach (Control child in parent.Controls)
            {
                yield return child;
                foreach (Control nested in Descendants(child)) yield return nested;
            }
        }
        CheckBox Toggle(string label) => Descendants(view).OfType<CheckBox>().Single(c => c.Text == label);
        tab.OnShown();
        var io = Toggle("Faster file loading");
        var locker = Toggle("Faster character and costume loading");
        var bpe = Toggle("Native asset decompression");
        Check(!io.Checked && !locker.Checked && !bpe.Checked, "loading defaults off");
        File.WriteAllText(Paths.Toml, "gpu_backend = \"vulkan\"\nfast_io_worker = true\n");
        locker.Checked = true;
        var saved = new Toml();
        Check(saved.GetBool("fast_io_worker", false), "kept F4 file loading");
        Check(saved.GetBool("fast_locker_load", false), "saved locker preference");
        Check(!saved.GetBool("fast_bpe", false), "native decode remains off");
        Check(saved.Get("gpu_backend") == "vulkan", "preserved backend");
        tab.OnShown();
        Check(io.Checked && locker.Checked, "reloaded F4 and launcher changes");
        bpe.Checked = true;
        io.Checked = false;
        saved = new Toml();
        Check(!saved.GetBool("fast_io_worker", true) && saved.GetBool("fast_bpe", false)
            && saved.GetBool("fast_locker_load", false), "independent reset");
        using var locked = File.Open(Paths.Toml, FileMode.Open, FileAccess.Read, FileShare.Read);
        bpe.Checked = false;
        Check(bpe.Checked, "restored setting when write failed");
    }

    [STAThread]
    static void Main(string[] args)
    {
        bool loading = args.Length == 1 && args[0] == "loading";
        if (!loading && args.Length != 3) throw new ArgumentException("Expected USA default.xex, Japan default.xex and mixed TU2 ZIP.");
        if (Directory.Exists(Paths.Game)) throw new IOException("Use a fresh test build directory.");
        Directory.CreateDirectory(Paths.Assets);
        try
        {
            if (loading) { LoadingSettings(); return; }
            File.WriteAllText(Paths.GameExe, "RRXX_GRAPHICS_V1 native: renderer on (");
            File.Copy(Paths.GameExe, Paths.Tu2Exe);
            var mixed = Directory.CreateDirectory(Path.Combine(Paths.Game, "mixed")).FullName;
            var loose = Directory.CreateDirectory(Path.Combine(Paths.Game, "loose", "nested")).FullName;
            File.Copy(args[2], Path.Combine(mixed, "updates.zip"));
            using var zip = ZipFile.OpenRead(args[2]);
            var progress = new Progress<(string, double)>();
            void Install(string path) => TitleUpdate.Install(path, progress, CancellationToken.None);
            foreach (var (disc, id, other, patch) in new[] {
                (args[1], "638D2D9F", "1A6D4362", "e54b68923479cb68de3c29fcae35f658f37a398af17756209b6c08ce2010ae4c"),
                (args[0], "1A6D4362", "638D2D9F", "e95b624196e630e81505062aef595e4686e759b0855bd19d869787a39fb8083e")
            })
            {
                var installed = Path.Combine(Paths.Assets, "default.xex");
                File.Copy(disc, installed, true);
                Paths.InvalidateRegion();
                string update = Path.Combine(Paths.Tu2Assets, "default.xexp");
                void Select(string media) => zip.Entries.Single(e => e.Length == 376832 && e.FullName.Contains(media))
                    .ExtractToFile(Path.Combine(loose, "renamed"), true);
                void Reject()
                {
                    try { Install(loose); }
                    catch (InvalidDataException ex) when (ex.Message.Contains(id)) { return; }
                    throw new Exception("Accepted wrong package for " + id);
                }
                Select(other);
                Reject();
                Check(!TitleUpdate.IsInstalled, id + " rejected other region");
                Install(mixed);
                Check(TitleUpdate.CanPlay && Updater.Sha256(update) == patch &&
                    Updater.Sha256(Path.Combine(Paths.Tu2Assets, "default.xex")) == Updater.Sha256(disc),
                    id + " selected matching pair from ZIP");
                Check(NativeRenderer.Available, id + " renderer");
                Check(Dlss5.CanInstall && Dlss5.PlayNotice == null, id + " graphics availability notice");
                Reject();
                Check(TitleUpdate.CanPlay && Updater.Sha256(update) == patch, id + " kept installed update");
                File.WriteAllText(update, "bad patch");
                Check(!TitleUpdate.CanPlay, id + " refused damaged patch");
                TitleUpdate.Remove();
                Check(!TitleUpdate.IsInstalled && Paths.IsInstalled && NativeRenderer.ActiveGameExe == Paths.GameExe,
                    id + " removal restored base game");
                Select(id);
                Install(Path.GetDirectoryName(loose)!);
                Check(TitleUpdate.CanPlay && Updater.Sha256(update) == patch, id + " nested loose package");
                var timestamp = File.GetLastWriteTimeUtc(installed);
                File.Copy(args[disc == args[0] ? 1 : 0], installed, true);
                File.SetLastWriteTimeUtc(installed, timestamp);
                Check(!TitleUpdate.CanPlay, id + " refused update from another disc");
                TitleUpdate.Remove();
            }
        }
        catch (Exception ex) { Console.Error.WriteLine(ex); Environment.ExitCode = 1; }
        finally { Directory.Delete(Paths.Game, recursive: true); }
    }
}
