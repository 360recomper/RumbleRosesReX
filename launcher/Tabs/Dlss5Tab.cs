namespace RRXXLauncher.Tabs;

public class Dlss5Tab : ILauncherTab
{
    readonly FlowLayoutPanel col = Ui.Column();
    readonly Label models = Ui.Text("");
    readonly Label last = Ui.Text("");
    readonly Label info = Ui.Text("");
    readonly Button setup;
    CancellationTokenSource? running;
    string? fp16, signed, local;
    public Control View => col;
    public string Title => "DLSS";

    public Dlss5Tab()
    {
        col.Controls.Add(Ui.Head("Native graphics setup"));
        col.Controls.Add(Ui.Text("Choose the matching graphics ZIP to install or repair DLAA. For DLSS 5, supply your own neural runtime. Existing models are kept during repair."));
        col.Controls.Add(models);
        col.Controls.Add(Ui.AutoBtn("Choose RTX 4090 FP16…", (_,_) => { fp16 = Pick("Neural runtime|nvngx_dlssnr.dll"); OnShown(); }));
        col.Controls.Add(Ui.AutoBtn("Choose RTX 5090 signed…", (_,_) => { signed = Pick("Neural runtime|nvngx_dlssnr.dll"); OnShown(); }));
        col.Controls.Add(Ui.AutoBtn("Offline components folder…", (_,_) => {
            using var dialog = new FolderBrowserDialog();
            if (dialog.ShowDialog(col) == DialogResult.OK) local = dialog.SelectedPath;
            info.Text = local ?? "Use online downloads.";
        }));
        setup = Ui.AutoBtn("Install or repair from ZIP…", async (_,_) => await Install());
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
        string State(bool fp, string? path) => path != null ? "selected" : Dlss5.HasModel(fp) ? "installed" : "absent";
        models.Text = $"FP16 {State(true,fp16)} · Signed {State(false,signed)}";
        last.Text = Dlss5.LastRun();
        setup.Enabled = running == null && Dlss5.Pin?.Length == 64;
        if (Dlss5.Pin?.Length != 64) info.Text = "This build has no matching optional package.";
    }
    async Task Install()
    {
        if (running != null || Pick("Graphics package|*.zip") is not string zip) return;
        setup.Enabled = false;
        running = new();
        try
        {
            await Dlss5.RunSetup(zip,fp16,signed,local,new Progress<string>(s => info.Text = s),running.Token);
            signed = fp16 = null;
            info.Text = "Installed. Choose graphics options in Settings.";
        }
        catch (OperationCanceledException) { info.Text = "Setup cancelled."; }
        catch (Exception ex) { info.Text = ex.Message; }
        finally { running.Dispose(); running = null; OnShown(); }
    }
}
