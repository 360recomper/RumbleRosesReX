using System.Diagnostics;
using System.Globalization;
using System.Reflection;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;

namespace RRXXLauncher;

public record GraphicsStatus(int Schema, int Pid, string State, int Width, int Height,
                             int RequestedNr, long Delivered, long Timeouts, string? Reason = null);
public static class Dlss5
{
    public static string Root => Path.Combine(Paths.Root, "rrxx-graphics");
    public static bool Installed => File.Exists(Path.Combine(Root, "manifest.txt"));
    public static bool HasModel(bool fp16) =>
        File.Exists(Path.Combine(Root, "models", fp16 ? "fp16" : "", "nvngx_dlssnr.dll"));

    static bool Marker(string value)
    {
        try { return NativeRenderer.ExeHasMarker(NativeRenderer.ActiveGameExe, Encoding.ASCII.GetBytes(value)); }
        catch (IOException) { return false; }
        catch (UnauthorizedAccessException) { return false; }
    }
    public static bool Available => Marker("RRXX_GRAPHICS_V1");
    public static bool CanInstall => NativeRenderer.Available && Available;
    public static string? EmulationNotice(DiscRegion? region, bool emulatedTu2) => region switch
    {
        DiscRegion.Usa when emulatedTu2 => "Play uses the emulated TU2 build. DLAA and DLSS 5 require the native USA renderer.",
        DiscRegion.Japan => "The Japanese edition uses emulation. DLAA and DLSS 5 require the native USA renderer.",
        _ => null
    };
    public static string? PlayNotice => EmulationNotice(Paths.InstalledRegion, TitleUpdate.IsInstalled && !NativeRenderer.Available);
    public static bool Bundled => typeof(Dlss5).Assembly.GetManifestResourceInfo("Graphics.Package") != null;

    public static bool MatchesGame()
    {
        try
        {
            using var game = File.OpenRead(NativeRenderer.ActiveGameExe);
            var expected = File.ReadAllText(Path.Combine(Root, "games", Path.GetFileName(game.Name) + ".sha256"));
            return Convert.ToHexString(SHA256.HashData(game)) == expected;
        }
        catch (Exception e) when (e is IOException or UnauthorizedAccessException) { return false; }
    }

    public static string? Pin => typeof(Dlss5).Assembly.GetCustomAttributes<AssemblyMetadataAttribute>()
        .FirstOrDefault(a => a.Key == "GraphicsPackageSha256")?.Value;

    public static void SaveGraphics(Toml t, string temporal, bool nr, string nativeMode, double sharpness)
    {
        if (temporal is not ("off" or "dlaa") || nativeMode is not ("auto" or "fsr" or "bilinear")
            || !double.IsFinite(sharpness) || sharpness < 0 || sharpness > 2)
            throw new ArgumentException("Unsupported graphics setting.");
        if (nativeMode == "fsr") temporal = "off";
        t.SetStr("rrxx_native_upscale", nativeMode);
        t.Set("rrxx_native_sharpness", sharpness.ToString("0.0###", CultureInfo.InvariantCulture));
        t.SetStr("rrxx_temporal", temporal);
        t.Set("rrxx_dlss5", temporal == "dlaa" && nr);
    }

    public static GraphicsStatus? ReadStatus(string path)
    {
        try
        {
            var s = JsonSerializer.Deserialize<GraphicsStatus>(File.ReadAllText(path),
                new JsonSerializerOptions { PropertyNameCaseInsensitive = true });
            return s is { Schema: 1, Pid: > 0, Width: > 0, Height: > 0, State: not null } &&
                Path.GetFileName(Path.GetDirectoryName(path))!.StartsWith($"{s.Pid}-") ? s : null;
        }
        catch (Exception e) when (e is JsonException or IOException or UnauthorizedAccessException) { return null; }
    }

    public static string LastRun()
    {
        try
        {
            var dir = new DirectoryInfo(Path.Combine(Root,"sessions"));
            var last = dir.EnumerateDirectories().MaxBy(d => d.CreationTimeUtc);
            if (last != null && ReadStatus(Path.Combine(last.FullName, "status.json")) is { } s)
                return $"Last session {s.State} · {s.Width}×{s.Height} · {s.Delivered} frames · {s.Timeouts} timeouts {s.Reason}".TrimEnd();
        }
        catch (Exception e) when (e is IOException or UnauthorizedAccessException) { }
        return "No verified session yet.";
    }

    public static async Task<int> RunBundledSetup(string? fp16, string? signed, string? localFiles,
        IProgress<string> log, CancellationToken ct)
    {
        using var input = typeof(Dlss5).Assembly.GetManifestResourceStream("Graphics.Package")
            ?? throw new InvalidOperationException("Graphics package missing.");
        var package = Path.Combine(Path.GetTempPath(), $"rrxx-{Guid.NewGuid():N}.zip");
        try
        {
            await using (var output = new FileStream(package, FileMode.CreateNew, FileAccess.Write))
                await input.CopyToAsync(output, ct);
            return await RunSetup(package, fp16, signed, localFiles, log, ct);
        }
        finally { File.Delete(package); }
    }

    public const string InvalidFp16 = "FP16 DLL rejected.";
    public const string InvalidSigned = "NVIDIA-signed 310.9.16 DLL required.";

    public static async Task<int> RunSetup(string package, string? fp16, string? signed, string? localFiles,
        IProgress<string> log, CancellationToken ct)
    {
        if (!CanInstall || Pin is not { Length: 64 } pin) throw new InvalidOperationException("Matching package unavailable.");
        if (Updater.GameRunning()) throw new InvalidOperationException("Close the game first.");
        using var archive = File.OpenRead(package);
        if (!Convert.ToHexString(await SHA256.HashDataAsync(archive, ct)).Equals(pin, StringComparison.OrdinalIgnoreCase))
            throw new InvalidDataException("This graphics package does not match the launcher.");
        var script = Path.Combine(Path.GetTempPath(), $"rrxx-{Guid.NewGuid():N}.ps1");
        try
        {
            using (var input = typeof(Dlss5).Assembly.GetManifestResourceStream("Graphics.Setup")!)
            using (var output = new FileStream(script, FileMode.CreateNew))
                await input.CopyToAsync(output, ct);
            var psi = new ProcessStartInfo(Path.Combine(Environment.SystemDirectory, @"WindowsPowerShell\v1.0\powershell.exe"))
            {
                UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, RedirectStandardError = true
            };
            // A launcher started from PowerShell 7 can inherit incompatible module versions.
            psi.Environment["PSModulePath"] = Path.Combine(Path.GetDirectoryName(psi.FileName)!, "Modules");
            foreach (var arg in new[] { "-NoProfile", "-NonInteractive", "-File", script,
                "-Package", package, "-ExpectedSha256", pin, "-Destination", Root, "-NoPause" })
                psi.ArgumentList.Add(arg);
            foreach (var (name,path) in new[] { ("-Fp16",fp16), ("-Signed",signed), ("-LocalFiles",localFiles) })
                if (!string.IsNullOrEmpty(path)) { psi.ArgumentList.Add(name); psi.ArgumentList.Add(path); }
            ct.ThrowIfCancellationRequested();
            using var child = Process.Start(psi) ?? throw new IOException("Setup failed to start.");
            // Setup checks cancellation before entering its directory swap.
            using var cancel = ct.Register(() => {
                try { File.WriteAllText(script + ".cancel", ""); }
                catch (Exception e) when (e is IOException or UnauthorizedAccessException) { }
            });
            var error = child.StandardError.ReadToEndAsync();
            while (await child.StandardOutput.ReadLineAsync() is { } line) log.Report(line);
            await child.WaitForExitAsync();
            if (child.ExitCode != 0) ct.ThrowIfCancellationRequested();
            if (child.ExitCode != 0)
            {
                var detail = await error;
                var messageText = string.Join(" ", detail.Split((char[]?)null, StringSplitOptions.RemoveEmptyEntries));
                if (messageText.Contains("PSSecurityException") || messageText.Contains("running scripts is disabled"))
                    throw new IOException("Windows PowerShell policy blocked setup. Ask your administrator to allow the installer.", new IOException(detail));
                foreach (var message in new[] { InvalidFp16, InvalidSigned })
                    if (messageText.Contains(message)) throw new InvalidDataException(message, new IOException(detail));
                throw new IOException(detail);
            }
            return child.ExitCode;
        }
        finally { File.Delete(script); File.Delete(script + ".cancel"); }
    }
}
