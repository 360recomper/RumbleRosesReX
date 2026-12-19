namespace RRXXLauncher.Tabs;

public class Dlss5Tab : ILauncherTab
{
    readonly FlowLayoutPanel col = Ui.Column();
    readonly Label models = Ui.Text("");
    readonly Label last = Ui.Text("");
    readonly Label info = Ui.Text("");
    readonly Label playNotice = Ui.Text("");
    readonly Button setup;
    CancellationTokenSource? running;
    string? fp16, signed, local;
    public Control View => col;
    public string Title => "DLSS";

    public Dlss5Tab()
    {
        col.Controls.Add(Ui.Head("Native graphics setup"));
        col.Controls.Add(Ui.Text("Install DLAA here. For DLSS 5, choose the nvngx_dlssnr.dll for your GPU. Repair keeps existing models."));
        col.Controls.Add(playNotice);
        col.Controls.Add(models);
        col.Controls.Add(Ui.AutoBtn("Choose RTX 4090 FP16…", (_,_) => { fp16 = Pick("Neural runtime|nvngx_dlssnr.dll"); OnShown(); }));
        col.Controls.Add(Ui.AutoBtn("Choose RTX 5090 signed…", (_,_) => { signed = Pick("Neural runtime|nvngx_dlssnr.dll"); OnShown(); }));
        col.Controls.Add(Ui.AutoBtn("Offline components folder…", (_,_) => {
            using var dialog = new FolderBrowserDialog();
            if (dialog.ShowDialog(col) == DialogResult.OK) local = dialog.SelectedPath;
            info.Text = local ?? "Use online downloads.";
        }));
        setup = Ui.AutoBtn(Dlss5.Bundled ? "Install or repair" : "Install or repair from ZIP…", async (_,_) => await Install());
        col.Controls.Add(setup);
        col.Controls.Add(Ui.AutoBtn("Cancel setup", (_,_) => running?.Cancel()));
        col.Controls.Add(info);
        col.Controls.Add(last);
        col.Controls.Add(Ui.Text("Select a mode in Settings. The game checks the active GPU and uses stock rendering if the host is unavailable. Estimated motion can affect text and moving edges."));
    }

    string? Pick(string filter)
    {
        using var d = new OpenFileDialog { Filter = filter, CheckFileExists = true };
        return d.ShowDialog(col) == DialogResult.OK ? d.FileName : null;
    }
    public void OnShown()
    {
        playNotice.Text = Dlss5.PlayNotice ?? "";
        playNotice.Visible = playNotice.Text.Length > 0;
        string State(bool fp, string? path) => path != null ? "selected" : Dlss5.HasModel(fp) ? "installed" : "absent";
        models.Text = $"FP16 {State(true,fp16)} · Signed {State(false,signed)}";
        bool supported = Dlss5.CanInstall;
        last.Text = !supported ? "DLAA and DLSS 5 require a game with native rendering support." :
            Dlss5.Installed && !Dlss5.MatchesGame()
            ? "Game updated. Repair graphics components." : Dlss5.LastRun();
        setup.Enabled = supported && running == null && Dlss5.Pin?.Length == 64;
        if (Dlss5.Pin?.Length != 64) info.Text = "This build has no matching optional package.";
    }
    async Task Install()
    {
        if (running != null) return;
        var zip = Dlss5.Bundled ? null : Pick("Graphics package|*.zip");
        if (!Dlss5.Bundled && zip == null) return;
        setup.Enabled = false;
        running = new();
        try
        {
            var log = new Progress<string>(s => info.Text = s);
            if (zip == null) await Dlss5.RunBundledSetup(fp16, signed, local, log, running.Token);
            else await Dlss5.RunSetup(zip, fp16, signed, local, log, running.Token);
            signed = fp16 = null;
            info.Text = "Installed. Choose graphics options in Settings.";
        }
        catch (OperationCanceledException) { info.Text = "Setup cancelled."; }
        catch (Exception ex)
        {
            if (ex.Message == Dlss5.InvalidFp16) fp16 = null;
            if (ex.Message == Dlss5.InvalidSigned) signed = null;
            info.Text = ex.Message;
        }
        finally { running.Dispose(); running = null; OnShown(); }
    }
}
