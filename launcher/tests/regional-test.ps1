# Run against a source tree containing the launcher. Uses a private executable directory.
param([ValidateSet('Base','Media')][string]$Suite = 'Base')
$ErrorActionPreference = 'Stop'
$project = Join-Path (Split-Path $PSScriptRoot -Parent) 'RRXXLauncher.csproj'
$work = Join-Path ([IO.Path]::GetTempPath()) ("rrxx-regional-" + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $work | Out-Null
@"
<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup>
    <TargetFramework>net8.0-windows</TargetFramework>
    <OutputType>Exe</OutputType>
    <RuntimeIdentifier>win-x64</RuntimeIdentifier>
    <SelfContained>true</SelfContained>
    <ImplicitUsings>enable</ImplicitUsings>
  </PropertyGroup>
  <ItemGroup><ProjectReference Include="$([Security.SecurityElement]::Escape($project))" /></ItemGroup>
</Project>
"@ | Set-Content "$work/Check.csproj"
@'
using RRXXLauncher;
void Check(bool ok, string message) { if (!ok) throw new Exception(message); }
void Reject(Action action) {
    try { action(); } catch (InvalidDataException) { return; }
    throw new Exception("Invalid input accepted");
}
string Iso(string region) => Environment.GetEnvironmentVariable($"RRXX_{region}_ISO")
    ?? throw new Exception($"Set RRXX_{region}_ISO");
var progress = new Progress<(string, double)>();
var ct = CancellationToken.None;
Directory.CreateDirectory(Paths.Assets);
var exe = Path.Combine(Paths.Assets, "default.xex");
File.WriteAllText(Paths.GameExe, "native: renderer on (");
Check(!Paths.IsInstalled, "Missing XEX");
var orphan = Path.Combine(Paths.Assets, "pac/_startup_jpn.pac");
Directory.CreateDirectory(Path.GetDirectoryName(orphan)!);
File.WriteAllText(orphan, "keep");
Reject(() => Setup.ImportIso(Iso("US"), progress, new CancellationToken(true)));
Check(!File.Exists(Paths.ImportMarker) && File.ReadAllText(orphan) == "keep", "Foreign repair modified assets");
File.Delete(orphan);
foreach (var region in new[] { DiscRegion.Usa, DiscRegion.Japan }) {
    using var disc = new Xgd(Iso(region == DiscRegion.Usa ? "US" : "JP"));
    using (var output = File.Create(exe)) disc.CopyEntry(disc.Find("default.xex"), output, ct);
    Paths.InvalidateRegion();
    string pack = region == DiscRegion.Japan ? "_startup_jpn.pac" : "_startup_usa.pac";
    string path = Path.Combine(Paths.Assets, "pac", pack);
    using (var output = File.Create(path)) disc.CopyEntry(disc.Find("pac/" + pack), output, ct);
    File.WriteAllText(ShaderCache.Tool, "_startup_jpn.pac");
    File.WriteAllText(ShaderCache.CacheFile, "cache");
    File.WriteAllText(ShaderCache.LinkedFile, "linked");
    string stamp = ShaderCache.ExpectedStamp(Paths.Assets);
    Check(stamp.Contains($"source pac/{pack} ") && stamp.Split("source pac/").Length == 2, "correct startup source");
    File.WriteAllText(ShaderCache.StampFile, stamp);
    Check(ShaderCache.Current, "warm cache");
    Check(Paths.IsInstalled && Disc.Installed(Paths.Assets) == region, "Edition mismatch");
    Check(NativeRenderer.Available, "native-capable executable on both discs");
    File.WriteAllText(Paths.GameExe, "emulated");
    Check(!NativeRenderer.Available, "no native renderer marker");
    File.WriteAllText(Paths.GameExe, "native: renderer on (");
    File.WriteAllText(Paths.Toml, "rrxx_renderer = \"emulated\" # keep this choice\n");
    Check(!NativeRenderer.Selected, "explicit Emulated with comment");
    File.Delete(Paths.Toml);
    Check(NativeRenderer.Selected, "default Native");
    Reject(() => Setup.ImportIso(Iso(region == DiscRegion.Usa ? "JP" : "US"), progress, ct, true));
    Check(!File.Exists(Paths.ImportMarker) && Disc.Installed(Paths.Assets) == region, "Repair changed region");
    if (args[0] == "Media") {
        Check(JapaneseMedia.Selected(Paths.Game, region) == (region == DiscRegion.Japan), "Default selection");
        if (region == DiscRegion.Usa) {
            Check(!Setup.ChangeVoices(true, null, progress, ct), "Missing donor should request a source");
            Check(!JapaneseMedia.Selected(Paths.Game, region), "Picker cancellation changed selection");
            Reject(() => Setup.ChangeVoices(true, Iso("US"), progress, ct));
            Check(Setup.ChangeVoices(true, Iso("JP"), progress, ct), "Import failed");
            Check(Setup.ChangeVoices(false, null, progress, ct), "Disable failed");
            Check(Setup.ChangeVoices(true, null, progress, ct), "Offline enable failed");
            Check(Setup.MediaWarning() == null, "Unexpected warning");
            Directory.CreateDirectory(Path.Combine(Paths.Mods, "pac"));
            var mod = Path.Combine(Paths.Mods, "pac/sound_e.pac");
            File.WriteAllText(mod, "keep");
            Check(Setup.MediaWarning()?.Contains("sound_e.pac") == true, "Missing mod warning");
            File.WriteAllText(Paths.Toml, "mods_enabled = false");
            Check(Setup.MediaWarning() == null, "Ignored mods blocked selection");
            Check(File.ReadAllText(mod) == "keep", "Mod changed");
            File.Delete(mod);
            var credits = Path.Combine(Paths.Game, "japanese-media/movies/movie001.wmv");
            using (var file = File.OpenWrite(credits)) file.WriteByte(0);
            Check(Setup.MediaWarning()?.Contains("movie001.wmv") == true, "Same-size corruption not reported");
            Check(JapaneseMedia.Selected(Paths.Game, region), "Fallback changed selection");
            File.Delete(credits);
            Check(Setup.MediaWarning()?.Contains("Setup") == true, "Missing damaged cache warning");
        } else {
            Check(Setup.MediaWarning()?.Contains("sound.pac") == true, "Missing Japanese voice bank");
            var bank = Path.Combine(Paths.Assets, "pac/sound.pac");
            Directory.CreateDirectory(Path.GetDirectoryName(bank)!);
            using (var file = File.Create(bank)) disc.CopyEntry(disc.Find("pac/sound.pac"), file, ct);
            Check(Setup.MediaWarning() == null, "Valid Japanese voice bank rejected");
            Check(Setup.ChangeVoices(false, null, progress, ct), "Disable on Japan");
            Check(Setup.ChangeVoices(true, null, progress, ct), "Japan asked for second disc");
            using (var file = File.Open(bank, FileMode.Open)) { int b = file.ReadByte(); file.Position = 0; file.WriteByte((byte)(b ^ 1)); }
            Check(Setup.MediaWarning()?.Contains("repair", StringComparison.OrdinalIgnoreCase) == true, "Damaged Japanese bank");
        }
    }
    Check(ShaderCache.Current && File.ReadAllText(ShaderCache.StampFile) == stamp, "media changed shader sources");
    var bytes = File.ReadAllBytes(path);
    var time = File.GetLastWriteTimeUtc(path);
    bytes[0] ^= 1;
    File.WriteAllBytes(path, bytes);
    File.SetLastWriteTimeUtc(path, time);
    Check(!ShaderCache.Current, "same-size repair missed");
    bytes[0] ^= 1;
    File.WriteAllBytes(path, bytes);
    void InvalidCache(string why) {
        Check(!ShaderCache.Current && !ShaderCache.EnsurePresent(Paths.Assets).Ok &&
              !ShaderCache.Build(Paths.Assets).Ok, why);
        Check(File.ReadAllText(ShaderCache.CacheFile) == "cache", "destroyed prior cache");
    }
    var original = File.ReadAllBytes(exe);
    string otherPack = region == DiscRegion.Japan ? "_startup_usa.pac" : "_startup_jpn.pac";
    using (var other = new Xgd(Iso(region == DiscRegion.Usa ? "JP" : "US"))) {
        using (var output = File.Create(path)) other.CopyEntry(other.Find("pac/" + otherPack), output, ct);
        Reject(() => ShaderCache.ExpectedStamp(Paths.Assets));
        if (region == DiscRegion.Japan) {
            var nested = Path.Combine(Paths.Assets, "assets");
            Directory.CreateDirectory(Path.Combine(nested, "pac"));
            File.Move(path, Path.Combine(nested, "pac", otherPack));
            using (var output = File.Create(Path.Combine(nested, "default.xex"))) other.CopyEntry(other.Find("default.xex"), output, ct);
            File.WriteAllBytes(path, bytes);
            File.WriteAllText(ShaderCache.Tool, "_startup_usa.pac");
            Check(ShaderCache.StaleReason(Paths.Assets)?.Contains("update", StringComparison.OrdinalIgnoreCase) == true, "old extractor needs update");
            InvalidCache("legacy extractor with nested USA disc");
            File.WriteAllText(ShaderCache.Tool, "_startup_jpn.pac");
            Directory.Delete(nested, true);
        }
        File.WriteAllBytes(path, bytes);
    }
    using (var other = new Xgd(Iso(region == DiscRegion.Usa ? "JP" : "US")))
    using (var output = File.Create(exe)) other.CopyEntry(other.Find("default.xex"), output, ct);
    InvalidCache("wrong pack");
    File.WriteAllBytes(exe, original);
    string foreign = Path.Combine(Paths.Assets, "pac", region == DiscRegion.Japan ? "_startup_usa.pac" : "_startup_jpn.pac");
    File.Copy(path, foreign);
    InvalidCache("both packs");
    File.Delete(foreign);
    File.Delete(path);
    InvalidCache("no pack");
    File.WriteAllText(Paths.ImportMarker, region.ToString());
    Check(!Paths.IsInstalled, "Interrupted setup allowed Play");
    File.Delete(Paths.ImportMarker);
}
File.WriteAllText(exe, "unknown");
Reject(() => Disc.Installed(Paths.Assets));
Check(!Paths.IsInstalled, "Unknown executable allowed Play");
File.Delete(Paths.GameExe);
Check(!Paths.IsInstalled, "Missing game program");
Console.WriteLine("PASS " + args[0]);
'@ | Set-Content "$work/Program.cs"
try {
    dotnet run --project "$work/Check.csproj" -p:NuGetAudit=false -- $Suite
    if ($LASTEXITCODE) { throw 'Regional checks failed' }
} finally {
    if ((Resolve-Path -LiteralPath $work).Path -eq $work) {
        Remove-Item -LiteralPath $work -Recurse -Force
    }
}
