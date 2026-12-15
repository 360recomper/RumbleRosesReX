namespace RRXXLauncher.Tabs;

/// <summary>Writes game\RumbleRosesReX.toml. gpu_backend is deliberately never written (the F4 menu owns it).</summary>
public class SettingsTab : ILauncherTab
{
    readonly Panel root = new() { Dock = DockStyle.Fill, BackColor = Theme.Bg };
    readonly ComboBox menuScale = Combo("Auto", "100%", "125%", "150%", "200%", "250%", "300%");
    readonly ComboBox scale = Combo("1 - 720p", "2", "3 - 4K-class", "4", "5", "6 - 8K");
    readonly ComboBox upscale = Combo("Off (bilinear)", "FSR (sharper at low scale)", "CAS (sharpen only)");
    readonly ComboBox nativeScale = Combo("Auto", "Bilinear", "FSR 1");
    readonly ComboBox sharp = Combo("0 (strongest)", "0.5", "1 (default)", "1.5", "2 (weakest)");
    readonly ComboBox temporal = Combo("Off", "DLAA", "DLAA + DLSS 5");
    readonly Label modeInfo = Ui.Text("");
    readonly Label effectLabel = Ui.Text("Emulated upscaler", true);
    static readonly string[] NativeValues = { "auto", "bilinear", "fsr" };
    bool editedEffect, editedScaling, editedMode;
    readonly ComboBox bloom = Combo("Off", "Reduced", "Original glow");
    readonly CheckBox blur = new DarkCheck { Text = "Background blur (on = like the original)", AutoSize = true };
    readonly ComboBox aniso = Combo("Off", "4x", "8x", "16x");
    readonly List<Action<Toml>> loadOptions = new();
    readonly Label saved = Ui.Text("");
    // Native renderer (RR-NR-11): shown only when the selected game executable has it (NativeRenderer.Available).
    readonly FlowLayoutPanel nativeBox = new() { AutoSize = true, FlowDirection = FlowDirection.TopDown, WrapContents = false, Margin = new Padding(0), BackColor = Theme.Bg };
    readonly ComboBox renderer = Combo("Native (default)", "Emulated (fallback)");
    readonly Label rendererHint = Ui.Text("");
    readonly ComboBox gpu = new DarkCombo { Width = Theme.S(380) };
    readonly List<string> gpuValues = new();
    readonly Button rebuild;
    bool buildingCache;

    static readonly int[] MenuScaleValues = { 0, 100, 125, 150, 200, 250, 300 };
    int savedMenuScaleIndex;
    static readonly int[] AnisoValues = { 0, 3, 4, 5 };
    static readonly string[] EffectValues = { "bilinear", "fsr", "cas" };

    public string Title => "Settings";
    public Control View => root;

    static ComboBox Combo(params string[] items)
    {
        var c = new DarkCombo { Width = Theme.S(280) };
        c.Items.AddRange(items);
        return c;
    }

    public SettingsTab()
    {
        var col = Ui.Column();
        saved.ForeColor = Theme.PinkText;
        void Row(string label, Control c)
        {
            col.Controls.Add(Ui.Text(label, true));
            c.Margin = new Padding(0, Theme.S(2), 0, Theme.S(10));
            col.Controls.Add(c);
        }
        nativeBox.Controls.Add(Ui.Head("Renderer"));
        renderer.Margin = gpu.Margin = new Padding(0, Theme.S(2), 0, Theme.S(6));
        nativeBox.Controls.Add(renderer);
        nativeBox.Controls.Add(rendererHint);
        nativeBox.Controls.Add(Ui.Text("Graphics card (native renderer only)", true));
        nativeBox.Controls.Add(gpu);
        nativeBox.Controls.Add(Ui.Text("Automatic picks the dedicated (high-performance) graphics card on laptops that also have built-in graphics. Pick a card by name to override it."));
        rebuild = Ui.AutoBtn("Rebuild shader cache", async (_, _) => await BuildCache(true));
        nativeBox.Controls.Add(rebuild);
        col.Controls.Add(nativeBox);
        renderer.SelectedIndexChanged += async (_, _) =>
        {
            if (loading || buildingCache) return;
            bool native = renderer.SelectedIndex == 0;
            ShowGraphics(native);
            try { NativeRenderer.SetChoice(native); }
            catch (Exception ex) { saved.Text = "Could not save: " + ex.Message; return; }
            saved.Text = native ? "Saved: Native renderer." : "Saved: Emulated renderer.";
            if (native) await BuildCache(false);
        };
        gpu.SelectedIndexChanged += (_, _) =>
        {
            if (loading || gpu.SelectedIndex < 0) return;
            try { var t = new Toml(); t.SetStr(Gpu.TomlKey, gpuValues[gpu.SelectedIndex]); t.Save(); saved.Text = "Saved. Restart the game to use it."; }
            catch (Exception ex) { saved.Text = "Could not save: " + ex.Message; }
        };
        col.Controls.Add(Ui.Head("Graphics"));
        Row("F4 menu scale", menuScale);
        col.Controls.Add(Ui.Text("Auto sizes the in-game menu to your window. Choose a larger size for TV play."));
        menuScale.SelectionChangeCommitted += (_, _) =>
        {
            if (loading || menuScale.SelectedIndex < 0) return;
            try
            {
                var t = new Toml();
                t.Set("rrxx_menu_scale", MenuScaleValues[menuScale.SelectedIndex]);
                t.Save();
                savedMenuScaleIndex = menuScale.SelectedIndex;
                saved.Text = "Saved. The menu size applies next time you start the game.";
            }
            catch (Exception ex)
            {
                menuScale.SelectedIndex = savedMenuScaleIndex;
                saved.Text = "Could not save: " + ex.Message;
                col.ScrollControlIntoView(saved);
            }
        };
        Row("Render scale (higher = sharper, slower; 1 = fastest, for laptops / older GPUs)", scale);
        col.Controls.Add(effectLabel);
        col.Controls.Add(upscale);
        nativeBox.Controls.Add(Ui.Text("Native scaling", true));
        nativeBox.Controls.Add(nativeScale);
        nativeBox.Controls.Add(Ui.Text("FSR 1 sharpness in stops", true));
        nativeBox.Controls.Add(sharp);
        nativeBox.Controls.Add(temporal);
        nativeBox.Controls.Add(modeInfo);
        nativeScale.SelectedIndexChanged += (_,_) => {
            if (loading) return;
            editedScaling = true;
            if (nativeScale.SelectedIndex == 2) temporal.SelectedIndex = 0;
        };
        sharp.SelectedIndexChanged += (_,_) => { if (!loading) editedScaling = true; };
        temporal.SelectedIndexChanged += (_,_) => {
            if (loading) return;
            editedMode = true;
            if (temporal.SelectedIndex > 0 && nativeScale.SelectedIndex == 2) nativeScale.SelectedIndex = 0;
        };
        upscale.SelectionChangeCommitted += (_,_) => editedEffect = true;
        Row("Bloom", bloom);
        Row("Anisotropic filtering", aniso);
        col.Controls.Add(blur);
        var tip = DarkTip.Create();
        var low = Ui.AutoBtn("Low-end PC preset", (_, _) =>
        {
            scale.SelectedIndex = 0;
            if (NativeRenderer.Selected) nativeScale.SelectedIndex = 2;
            else { upscale.SelectedIndex = 1; editedEffect = true; }
            aniso.SelectedIndex = 1;
            Save();
            if (saved.Text == "Saved.") saved.Text = "Low-end preset applied: scale 1, FSR upscaler, 4x filtering. Restart the game to use it.";
        });
        tip.SetToolTip(low, "Render scale 1 + FSR upscaling + 4x filtering. Much lighter on the GPU; bloom and blur are left as they are.");
        col.Controls.Add(low);

        static FlowLayoutPanel Stack(FlowDirection direction = FlowDirection.TopDown) => new()
        {
            AutoSize = true, AutoSizeMode = AutoSizeMode.GrowAndShrink,
            FlowDirection = direction, WrapContents = false, Margin = Padding.Empty, BackColor = Theme.Bg,
        };

        void AddToggle(Control parent, string key, string label, bool defaultValue = false)
        {
            var check = new DarkCheck { Text = label, AutoSize = true };
            loadOptions.Add(t => check.Checked = t.GetBool(key, defaultValue));
            parent.Controls.Add(check);
            check.CheckedChanged += (_, _) =>
                SaveOption(t => t.Set(key, check.Checked), () => check.Checked = !check.Checked);
        }

        FlowLayoutPanel AddGroup(string name)
        {
            var rows = Stack();
            rows.Visible = false;
            rows.Margin = new Padding(Theme.S(14), 0, 0, 0);
            col.Controls.Add(Ui.AutoBtn("+ " + name, (sender, _) =>
            {
                rows.Visible = !rows.Visible;
                ((Button)sender!).Text = (rows.Visible ? "− " : "+ ") + name;
            }));
            col.Controls.Add(rows);
            return rows;
        }

        var performance = AddGroup("Loading");
        AddToggle(performance, "fast_io_worker", "Faster file loading");
        AddToggle(performance, "fast_locker_load", "Faster character and costume loading");
        AddToggle(performance, "fast_bpe", "Native asset decompression");

        var group = AddGroup("Cheats");
        AddToggle(group, "unlock_all", "Unlock everything (costumes, items, characters)");
        AddToggle(group, "infinite_money", "Infinite money");
        AddToggle(group, "infinite_time", "Infinite time");
        var autoSs = new DarkCheck { Text = "Keep Super Star unlocked (launcher only)", AutoSize = true };
        loadOptions.Add(_ => autoSs.Checked = Config.Load().AutoSuperStar);
        autoSs.CheckedChanged += (_, _) =>
        {
            if (loading) return;
            try
            {
                var config = Config.Load();
                config.AutoSuperStar = autoSs.Checked;
                config.Save();
                saved.Text = autoSs.Checked ? SavesTab.ApplySuperStar() : "Saved.";
            }
            catch (Exception ex)
            {
                loading = true;
                autoSs.Checked = !autoSs.Checked;
                loading = false;
                saved.Text = "Could not save the launcher settings: " + ex.Message;
            }
        };
        group.Controls.Add(autoSs);
        group.Controls.Add(Ui.Text("On by default. The launcher backs up saves and sets every wrestler's popularity to 100% when you enable this option and at startup. "
            + "Super Star unlocks at 80%. In character select, press left/right on \"Normal\" for \"Superstar\"."));
        AddToggle(group, "team_cheats_enabled", "Enable cheats", defaultValue: true);
        group.Controls.Add(Ui.Text("Applies only to Player 1 and Player 2, including CPU wrestlers and tag partners."));
        var teams = Stack(FlowDirection.LeftToRight);
        group.Controls.Add(teams);
        void AddTeam(string title, string prefix)
        {
            var team = Stack();
            team.AccessibleName = title;
            team.Margin = new Padding(0, 0, Theme.S(20), 0);
            teams.Controls.Add(team);
            team.Controls.Add(Ui.Head(title));
            AddToggle(team, prefix + "infinite_health", "Infinite health");
            AddToggle(team, prefix + "infinite_finishing_moves", "Infinite finishing moves");
            AddToggle(team, prefix + "infinite_submission_endurance", "Infinite submission endurance");

            string key = prefix + "humiliation_gain";
            var gain = Combo("Off", "x2", "x4", "Max");
            gain.Width = Theme.S(90);
            gain.AccessibleName = title + " Humiliation gain";
            var gainRow = Stack(FlowDirection.LeftToRight);
            gainRow.Controls.Add(Ui.Text("Humiliation gain", true));
            gainRow.Controls.Add(gain);
            team.Controls.Add(gainRow);
            int previous = 0;
            loadOptions.Add(t =>
            {
                int index = t.GetInt(key, 0);
                gain.SelectedIndex = index >= 0 && index < gain.Items.Count ? index : 0;
            });
            gain.SelectedIndexChanged += (_, _) =>
            {
                if (gain.SelectedIndex < 0) return;
                SaveOption(t => t.Set(key, gain.SelectedIndex), () => gain.SelectedIndex = previous);
                previous = gain.SelectedIndex;
            };

            AddToggle(team, prefix + "prevent_humiliation", "Prevent humiliation");
            AddToggle(team, prefix + "prevent_ko", "Prevent KO");
            AddToggle(team, prefix + "prevent_pinfall", "Prevent pinfall");
            AddToggle(team, prefix + "prevent_submission", "Prevent submission");
            AddToggle(team, prefix + "instant_pin_escape", "Instant pin escape");
            AddToggle(team, prefix + "instant_submission_escape", "Instant submission escape");
            AddToggle(team, prefix + "auto_reversal", "Auto reversal");
            AddToggle(team, prefix + "prevent_reversals", "Prevent reversals");
            AddToggle(team, prefix + "prevent_grapple_escape", "Prevent grapple escape");
            AddToggle(team, prefix + "prevent_pin_escape", "Prevent pin escape");
            AddToggle(team, prefix + "prevent_submission_escape", "Prevent submission escape");
        }
        AddTeam("Player 1", "p1_");
        AddTeam("Player 2", "p2_");
        col.Controls.Add(Ui.Primary(Ui.Btn("Save settings", (_, _) => Save())));
        col.Controls.Add(saved);
        col.Controls.Add(Ui.Head("Bug report"));
        col.Controls.Add(Ui.Text("Something wrong? Collect the game and launcher logs (no saves) into one zip on your Desktop to attach to a bug report."));
        col.Controls.Add(Ui.Btn("Save logs for a bug report", (_, _) =>
        {
            try
            {
                var z = BugReport.Create();
                saved.Text = "Saved to your Desktop: " + Path.GetFileName(z);
                System.Diagnostics.Process.Start("explorer.exe", "/select,\"" + z + "\"");
            }
            catch (Exception ex) { saved.Text = "Could not save logs: " + ex.Message; }
        }));
        col.Controls.Add(Ui.Text("Graphics backend, sharpening and the Mods switch are in-game too: press F4 (the graphics backend applies to the Emulated renderer only).\nSettings are stored in game\\RumbleRosesReX.toml."));
        root.Controls.Add(col);
    }

    bool loading;

    public void OnShown()
    {
        loading = true;
        var t = new Toml();
        savedMenuScaleIndex = Math.Max(0, Array.IndexOf(MenuScaleValues, t.GetInt("rrxx_menu_scale", 0)));
        menuScale.SelectedIndex = savedMenuScaleIndex;
        scale.SelectedIndex = Math.Clamp(t.GetInt("resolution_scale", 1), 1, 6) - 1;
        bloom.SelectedIndex = Math.Clamp(t.GetInt("bloom", 2), 0, 2);
        editedEffect = editedMode = editedScaling = false;
        int e = Array.IndexOf(EffectValues, t.GetStr("present_effect", "bilinear"));
        nativeScale.SelectedIndex = Math.Max(0, Array.IndexOf(NativeValues,t.GetStr("rrxx_native_upscale","auto")));
        sharp.SelectedIndex = double.TryParse(t.Get("rrxx_native_sharpness"), System.Globalization.NumberStyles.Float,
            System.Globalization.CultureInfo.InvariantCulture, out var stops) && double.IsFinite(stops)
            ? (int)Math.Round(Math.Clamp(stops,0,2)*2) : 2;
        temporal.SelectedIndex = t.GetStr("rrxx_temporal","off") == "dlaa" ? (t.GetBool("rrxx_dlss5",false) ? 2 : 1) : 0;
        upscale.SelectedIndex = e < 0 ? 0 : e;
        blur.Checked = t.BackgroundBlur;
        int i = Array.IndexOf(AnisoValues, t.GetInt("anisotropic_override", 3));
        aniso.SelectedIndex = i < 0 ? 1 : i;
        foreach (var load in loadOptions) load(t);
        saved.Text = "";
        bool native = NativeRenderer.Available;
        nativeBox.Visible = native;
        if (native)
        {
            renderer.SelectedIndex = NativeRenderer.Chosen ? 0 : 1;
            renderer.Enabled = rebuild.Enabled = !buildingCache;
            rendererHint.Text = !ShaderCache.ToolsPresent
                ? "The shader cache tools are missing from the game folder, so Native can't be used (re-install this release)."
                : "Native draws the game directly with Direct3D 12 and ignores the F4 graphics backend. It needs a shader cache built from your game files (once, and again after an update; Play does it automatically). If Native can't start on your PC, the game restarts on Emulated. Emulated = the older Xenos GPU emulation (uses the F4 graphics backend).";
            var savedGpu = t.GetStr(Gpu.TomlKey, "");
            gpu.Items.Clear(); gpuValues.Clear();
            gpu.Items.Add("Automatic (default)"); gpuValues.Add("");
            foreach (var n in Gpu.AdapterNames()) { gpu.Items.Add(n); gpuValues.Add(n); }
            if (savedGpu.Length > 0 && !gpuValues.Contains(savedGpu)) { gpu.Items.Add(savedGpu + " (not found)"); gpuValues.Add(savedGpu); }
            gpu.SelectedIndex = Math.Max(0, gpuValues.IndexOf(savedGpu));
        }
        ShowGraphics(NativeRenderer.Selected);
        loading = false;
    }

    void ShowGraphics(bool native)
    {
        upscale.Visible = effectLabel.Visible = !native;
        nativeScale.Visible = sharp.Visible = native;
        modeInfo.Visible = Dlss5.Available;
        temporal.Visible = native && Dlss5.Available;
        bool installed = Dlss5.Installed;
        bool ready = installed && Dlss5.MatchesGame();
        temporal.Enabled = ready || temporal.SelectedIndex > 0;
        modeInfo.Text = Dlss5.PlayNotice is { } notice ? notice :
            !native ? "DLAA and DLSS 5 require the native renderer." :
            !installed ? "Install components on the DLSS tab first." :
            !ready ? "Repair components on the DLSS tab." :
            "Temporal mode (experimental). Match render size to output for DLAA. Higher scale downsamples. Use F4 to switch live. " +
            (Dlss5.HasModel(true) || Dlss5.HasModel(false) ? "" : "No model installed. DLSS 5 falls back to DLAA. ") + Dlss5.LastRun();
    }

    /// <summary>Native was just picked (or Rebuild pressed). Without game files there's nothing to build from yet: Play
    /// builds the cache later. A failed build puts the dropdown back on Emulated.</summary>
    async Task BuildCache(bool force)
    {
        if (!force && ShaderCache.Current) { saved.Text = "Saved: Native renderer. The shader cache is ready."; return; }
        if (!Paths.IsInstalled) { saved.Text = "Saved. The shader cache gets built when you press Play after setting up the game files (Setup tab)."; return; }
        buildingCache = true;
        renderer.Enabled = rebuild.Enabled = false;
        saved.Text = "Building the native renderer's shader cache from your game files. This only happens once...";
        var p = new Progress<string>(s => saved.Text = "Building the shader cache: " + s);
        ShaderCache.Result r;
        try { r = await Task.Run(() => force ? ShaderCache.Build(Paths.Assets, p) : ShaderCache.EnsurePresent(Paths.Assets, p)); }
        catch (Exception ex) { r = new ShaderCache.Result(false, ex.Message); }
        buildingCache = false;
        string keep;
        if (r.Ok) keep = "Shader cache built.";
        else if (NativeRenderer.Chosen && !r.ThisRunOnly)
        {
            NativeRenderer.UseEmulated();
            DarkBox.Show(NativeRenderer.FallbackText(r.Message), "RRXX Launcher", MessageBoxButtons.OK, MessageBoxIcon.Warning);
            keep = "Renderer set back to Emulated: the shader cache could not be built.";
        }
        else keep = "The shader cache could not be built: " + r.Message;
        OnShown();
        saved.Text = keep;
    }

    // Read again on each change. F4 may have changed other keys.
    void SaveOption(Action<Toml> update, Action restore)
    {
        if (loading) return;
        try
        {
            var t = new Toml();
            update(t);
            t.Save();
            saved.Text = "Saved.";
        }
        catch (Exception ex)
        {
            loading = true;
            restore();
            loading = false;
            saved.Text = "Could not save the settings: " + ex.Message;
        }
    }

    void Save()
    {
        try { SaveToml(); saved.Text = "Saved."; }
        catch (Exception ex) { saved.Text = "Could not save the settings: " + ex.Message; }
    }

    void SaveToml()
    {
        var t = new Toml();
        t.Set("resolution_scale", scale.SelectedIndex + 1);
        t.Set("bloom", bloom.SelectedIndex);
        t.SetStr("readback_resolve", "some"); // photo shoot needs resolves copied to guest memory (none = garbage photos)
        // Keep an unknown value (fsr2/fsr3 set in F4) unless the user picked something here.
        if (editedEffect && !NativeRenderer.Selected)
            t.SetStr("present_effect", EffectValues[upscale.SelectedIndex]);
        if (NativeRenderer.Selected && (editedMode || editedScaling))
            Dlss5.SaveGraphics(t, temporal.SelectedIndex == 0 ? "off" : "dlaa",
                temporal.SelectedIndex == 2, NativeValues[nativeScale.SelectedIndex], sharp.SelectedIndex * 0.5);
        t.Set("blur", blur.Checked);
        t.Set("anisotropic_override", AnisoValues[aniso.SelectedIndex]);
        t.Save();
    }
}
