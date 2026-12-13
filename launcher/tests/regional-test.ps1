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
foreach (var region in new[] { DiscRegion.Usa, DiscRegion.Japan }) {
    using var disc = new Xgd(Iso(region == DiscRegion.Usa ? "US" : "JP"));
    using (var output = File.Create(exe)) disc.CopyEntry(disc.Find("default.xex"), output, ct);
    Check(Paths.IsInstalled && Disc.Installed(Paths.Assets) == region, "Edition mismatch");
    Check(NativeRenderer.Available == (region == DiscRegion.Usa), "Native cache eligibility");
    Reject(() => Setup.ImportIso(Iso(region == DiscRegion.Usa ? "JP" : "US"), progress, ct, true));
    Check(!File.Exists(Paths.ImportMarker) && Disc.Installed(Paths.Assets) == region, "Repair changed region");
    File.WriteAllText(Paths.ImportMarker, region.ToString());
    Check(!Paths.IsInstalled, "Interrupted setup allowed Play");
    File.Delete(Paths.ImportMarker);
}
File.WriteAllText(exe, "unknown");
Reject(() => Disc.Installed(Paths.Assets));
File.Delete(Paths.GameExe);
Check(!Paths.IsInstalled, "Missing game program");
Console.WriteLine("PASS " + args[0]);
'@ | Set-Content "$work/Program.cs"
dotnet run --project "$work/Check.csproj" -p:NuGetAudit=false -- $Suite
if ($LASTEXITCODE) { throw 'Regional checks failed' }
