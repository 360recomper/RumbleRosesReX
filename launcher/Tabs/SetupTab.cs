namespace RRXXLauncher.Tabs;

public class SetupTab : ILauncherTab
{
    readonly Panel root = new() { Dock = DockStyle.Fill, BackColor = Theme.Bg };
    readonly Label status = Ui.Text("");
    readonly ProgressBar bar = new PinkBar { Width = Theme.S(540), Height = Theme.S(18), Maximum = 1000 };
    readonly Label current = Ui.Text("");
    readonly Button isoBtn, dlcBtn, cancelBtn;
    readonly CheckBox voices = new DarkCheck { Text = "Use Japanese voices", AutoSize = true };
    readonly Label mediaInfo = Ui.Text("");
    readonly FlowLayoutPanel sources = new() { AutoSize = true, WrapContents = false };
    bool needSource;
    CancellationTokenSource? cts;

    public string Title => "Setup";
    public Control View => root;
    public event Action? InstallChanged;

    public SetupTab()
    {
        var col = Ui.Column();
        col.Controls.Add(Ui.Head("Game files"));
        col.Controls.Add(Ui.Text("Choose your USA or Japanese Rumble Roses XX ISO to install the base game. To add Japanese voices to a USA game, use the option below."));
        isoBtn = Ui.Primary(Ui.Btn("Choose game ISO...", async (_, _) => await RunIso()));
        col.Controls.Add(isoBtn);
        col.Controls.Add(Ui.Head("Japanese voices (optional)"));
        voices.Click += async (_, _) => await ChangeVoicesAsync(voices.Checked);
        col.Controls.Add(voices);
        col.Controls.Add(mediaInfo);
        sources.Controls.Add(Ui.Btn("Choose Japanese ISO...", async (_, _) =>
        {
            using var dlg = new OpenFileDialog { Title = "Japanese Rumble Roses XX disc", Filter = "Disc image (*.iso)|*.iso" };
            if (dlg.ShowDialog() == DialogResult.OK) await ChangeVoicesAsync(true, dlg.FileName);
        }));
        sources.Controls.Add(Ui.Btn("Choose extracted folder...", async (_, _) =>
        {
            using var dlg = new FolderBrowserDialog { Description = "Japanese disc folder containing pac and movies" };
            if (dlg.ShowDialog() == DialogResult.OK) await ChangeVoicesAsync(true, dlg.SelectedPath);
        }));
        col.Controls.Add(sources);
        RefreshMedia();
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
    }

    /// <summary>--screenshot-all: the page as during an ISO import.</summary>
    internal void PreviewBusy()
    {
        voices.Enabled = sources.Enabled = isoBtn.Enabled = dlcBtn.Enabled = false; cancelBtn.Enabled = true;
        bar.Value = 420; current.Text = @"pac\_startup_usa.pac";
        status.Text = "Copying game files...";
    }

    public void OnShown()
    {
        if (cts != null) return;
        if (status.Text.Length == 0)
            status.Text = Paths.IsInstalled ? "Game files installed." : "Choose your game ISO to begin.";
        RefreshMedia();
    }

    void RefreshMedia()
    {
        var region = Paths.IsInstalled ? Paths.InstalledRegion : null;
        voices.Enabled = region != null && cts == null;
        try { voices.Checked = region != null && JapaneseMedia.Selected(Paths.Game, region.Value); }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
        {
            voices.Checked = voices.Enabled = sources.Visible = false;
            mediaInfo.Text = ex.Message;
            return;
        }
        sources.Visible = region == DiscRegion.Usa && needSource;
        sources.Enabled = cts == null;
        mediaInfo.Text = region switch
        {
            DiscRegion.Japan => "Japanese game installed. Both voice tracks are included. The opening and credits stay Japanese. Uses the emulated renderer.",
            DiscRegion.Usa when needSource => "Choose your Japanese ISO or its extracted folder containing pac and movies.",
            DiscRegion.Usa => "USA game installed. Japanese voices include the Japanese opening and credits. Changes apply next launch.",
            _ => "Install the base game first."
        };
    }

    async Task ChangeVoicesAsync(bool enabled, string? source = null)
    {
        await Run((progress, ct) =>
        {
            needSource = !Setup.ChangeVoices(enabled, source, progress, ct);
            return needSource ? "Choose the Japanese disc or folder above." : "Voice selection saved for the next launch.";
        });
        if (needSource) sources.Focus();
    }

    async Task Run(Func<IProgress<(string, double)>, CancellationToken, string> work)
    {
        if (cts != null) return;
        cts = new CancellationTokenSource();
        voices.Enabled = sources.Enabled = false;
        isoBtn.Enabled = dlcBtn.Enabled = false; cancelBtn.Enabled = true;
        var prog = new Progress<(string name, double frac)>(p =>
        {
            bar.Value = (int)Math.Clamp(p.frac * 1000, 0, 1000);
            current.Text = p.name;
        });
        try
        {
            var msg = await Task.Run(() => work(prog, cts.Token));
            status.Text = msg;
        }
        catch (OperationCanceledException) { status.Text = "Cancelled. Run it again to continue where it stopped."; }
        catch (Exception ex) { status.Text = "Error: " + ex.Message; }
        finally
        {
            isoBtn.Enabled = dlcBtn.Enabled = true; cancelBtn.Enabled = false;
            bar.Value = 0; current.Text = "";
            cts.Dispose();
            cts = null;
            RefreshMedia();
            InstallChanged?.Invoke();
        }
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
