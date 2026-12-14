namespace RRXXLauncher.Tabs;

public class SetupTab : ILauncherTab
{
    readonly Panel root = new() { Dock = DockStyle.Fill, BackColor = Theme.Bg };
    readonly Label status = Ui.Text("");
    readonly ProgressBar bar = new PinkBar { Width = Theme.S(540), Height = Theme.S(18), Maximum = 1000 };
    readonly Label current = Ui.Text("");
    readonly Label tu2Status = Ui.Text("");
    readonly Button isoBtn, tu2Btn, removeTu2Btn, dlcBtn, cancelBtn;
    CancellationTokenSource? cts;

    public string Title => "Setup";
    public Control View => root;
    public event Action? InstallChanged;

    public SetupTab()
    {
        var col = Ui.Column();
        col.Controls.Add(Ui.Head("Game files"));
        col.Controls.Add(Ui.Text("Choose your own Rumble Roses XX disc image (.iso). The launcher checks the version and copies the game files (about 3.6 GB) into game\\assets."));
        isoBtn = Ui.Primary(Ui.Btn("Choose game ISO...", async (_, _) => await RunIso()));
        col.Controls.Add(isoBtn);
        col.Controls.Add(Ui.Head("Game update (optional)"));
        col.Controls.Add(Ui.Text("Choose the folder with your Xbox 360 Title Update 2 files or ZIPs. Setup checks subfolders for the update matching your USA or Japanese disc. "
            + "With the Digital Camera from the Shop, pause a match and press Back, then A to save a photo."));
        col.Controls.Add(tu2Status);
        tu2Btn = Ui.Btn("Choose update folder...", async (_, _) => await RunTu2());
        removeTu2Btn = Ui.Btn("Remove update", async (_, _) => await Run((_, ct) =>
        {
            ct.ThrowIfCancellationRequested();
            TitleUpdate.Remove();
            return "Game update removed. Play starts the original game.";
        }));
        col.Controls.Add(tu2Btn);
        col.Controls.Add(removeTu2Btn);
        col.Controls.Add(Ui.Head("DLC (optional)"));
        col.Controls.Add(Ui.Text("Choose the folder holding your Xbox 360 DLC packages. They are unpacked into your saves folder; official DLC costumes then appear under Others > Locker Room."));
        dlcBtn = Ui.Btn("Choose DLC folder...", async (_, _) => await RunDlc());
        col.Controls.Add(dlcBtn);
        cancelBtn = Ui.Btn("Cancel", (_, _) => cts?.Cancel(), 90);
        cancelBtn.Enabled = false;
        col.Controls.Add(bar);
        col.Controls.Add(current);
        col.Controls.Add(cancelBtn);
        col.Controls.Add(status);
        status.ForeColor = Theme.Ink;
        root.Controls.Add(col);
        RefreshTitleUpdate();
    }

    /// <summary>--screenshot-all: the page as during an ISO import.</summary>
    internal void PreviewBusy()
    {
        isoBtn.Enabled = tu2Btn.Enabled = removeTu2Btn.Enabled = dlcBtn.Enabled = false;
        cancelBtn.Enabled = true;
        bar.Value = 420; current.Text = @"pac\_startup_usa.pac";
        status.Text = "Copying game files...";
    }

    public void OnShown()
    {
        status.Text = Paths.IsInstalled
            ? Paths.InstalledRegion == DiscRegion.Japan ? "Game files: Japanese disc." : "Game files: USA disc."
            : "Game files: not installed yet. Choose your ISO to begin.";
        RefreshTitleUpdate();
    }

    void RefreshTitleUpdate()
    {
        tu2Btn.Enabled = cts == null && Paths.IsInstalled && File.Exists(Paths.Tu2Exe);
        removeTu2Btn.Enabled = cts == null && TitleUpdate.IsInstalled;
        removeTu2Btn.Visible = TitleUpdate.IsInstalled;
        tu2Status.Text = TitleUpdate.CanPlay ? "Game update installed." : TitleUpdate.IsInstalled
            ? "The game update is incomplete or does not match this disc. Remove it to play the original game."
            : !Paths.IsInstalled ? "Install the game files first."
            : !File.Exists(Paths.Tu2Exe) ? "Install a Recomp release that supports Title Update 2."
            : "";
        tu2Status.Visible = tu2Status.Text.Length > 0;
    }

    async Task Run(Func<IProgress<(string, double)>, CancellationToken, string> work)
    {
        cts = new CancellationTokenSource();
        isoBtn.Enabled = tu2Btn.Enabled = removeTu2Btn.Enabled = dlcBtn.Enabled = false;
        cancelBtn.Enabled = true;
        var prog = new Progress<(string name, double frac)>(p =>
        {
            bar.Value = (int)Math.Clamp(p.frac * 1000, 0, 1000);
            current.Text = p.name;
        });
        string message;
        try
        {
            message = await Task.Run(() => work(prog, cts.Token));
        }
        catch (OperationCanceledException) { message = "Cancelled. Run it again to continue where it stopped."; }
        catch (Exception ex) { message = "Error: " + ex.Message; }
        finally
        {
            cts.Dispose();
            cts = null;
            isoBtn.Enabled = dlcBtn.Enabled = true; cancelBtn.Enabled = false;
            RefreshTitleUpdate();
            bar.Value = 0; current.Text = "";
            InstallChanged?.Invoke();
        }
        status.Text = message;
    }

    Task RunTu2()
    {
        using var dlg = new FolderBrowserDialog { Description = "Folder with your Xbox 360 game update files" };
        if (dlg.ShowDialog() != DialogResult.OK) return Task.CompletedTask;
        var folder = dlg.SelectedPath;
        return Run((p, ct) =>
        {
            TitleUpdate.Install(folder, p, ct);
            return "Choose Play to start the updated game.";
        });
    }

    Task RunIso()
    {
        using var dlg = new OpenFileDialog { Title = "Rumble Roses XX disc image", Filter = "Disc image (*.iso)|*.iso|All files|*.*" };
        if (dlg.ShowDialog() != DialogResult.OK) return Task.CompletedTask;
        var iso = dlg.FileName;
        bool repair = Paths.IsInstalled;     // re-import over a working install = repair: rewrite every file
        return Run((p, ct) =>
        {
            Setup.ImportIso(iso, p, ct, repair);
            return "Game files installed. You can press Play." + Setup.BuildShaderCacheAfterImport(p, ct);
        });
    }

    Task RunDlc()
    {
        using var dlg = new FolderBrowserDialog { Description = "Folder with your Xbox 360 DLC packages" };
        if (dlg.ShowDialog() != DialogResult.OK) return Task.CompletedTask;
        var dir = dlg.SelectedPath;
        return Run((p, ct) => string.Join("\n", Setup.ImportDlc(dir, p, ct)));
    }
}
