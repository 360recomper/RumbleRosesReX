$ErrorActionPreference='Stop'
$lab=Join-Path (Resolve-Path "$PSScriptRoot/../..") "out/graphics/settings-test"
New-Item -ItemType Directory -Force $lab | Out-Null
@'
<Project Sdk="Microsoft.NET.Sdk">
<PropertyGroup><OutputType>Exe</OutputType><TargetFramework>net8.0-windows</TargetFramework>
<SelfContained>true</SelfContained><RuntimeIdentifier>win-x64</RuntimeIdentifier><UseWindowsForms>true</UseWindowsForms><ImplicitUsings>enable</ImplicitUsings></PropertyGroup>
<ItemGroup><ProjectReference Include="../../../launcher/RRXXLauncher.csproj" /></ItemGroup></Project>
'@ | Set-Content "$lab/test.csproj"
@'
using RRXXLauncher;
using System.Globalization;
CultureInfo.CurrentCulture=new CultureInfo("fr-FR");
void Check(bool ok,string why) { if(!ok) throw new Exception(why); }
Directory.CreateDirectory(Paths.Game);
File.WriteAllText(Paths.Toml,"present_effect = \"fsr3\"\nunknown = 43\n");
Check(Dlss5.EmulationNotice(DiscRegion.Usa, false) == null, "base game supports native");
Check(Dlss5.EmulationNotice(DiscRegion.Usa, true)?.Contains("TU2") == true, "legacy TU2 explains emulation");
Check(Dlss5.EmulationNotice(DiscRegion.Japan, false) == null, "Japanese base supports native");
Check(Dlss5.EmulationNotice(DiscRegion.Japan, true)?.Contains("TU2") == true, "Japanese legacy TU2 explains emulation");
var t=new Toml();
Check(!t.BackgroundBlur,"blur off by default");
t.Set("blur",true);
t.Save();
Check(new Toml().BackgroundBlur,"explicit blur retained");
Check(t.GetStr("rrxx_temporal","off")=="off","defaults");
Dlss5.SaveGraphics(t,"dlaa",true,"auto",1.5);
t.Save();
t=new Toml();
Check(t.GetBool("rrxx_dlss5",false) && t.Get("rrxx_native_sharpness")=="1.5","roundtrip");
Dlss5.SaveGraphics(t,"off",true,"bilinear",1);
t.Save();
t=new Toml();
Check(t.Get("present_effect")=="fsr3" && t.Get("unknown")=="43","preserve");
Check(!t.GetBool("rrxx_dlss5",true),"off clears NR");
Check(Dlss5.ReadStatus(Paths.Toml)==null,"bad status");
File.Delete(Paths.GameExe);
Check(!Dlss5.Available,"old binary");
File.WriteAllText(Paths.GameExe, "RRXX_GRAPHICS_V1");
Check(Dlss5.Available && !Dlss5.CanInstall, "graphics marker alone cannot enable emulated rendering");
File.AppendAllText(Paths.GameExe, "native: renderer on (");
Check(!Dlss5.CanInstall, "native graphics require an installed disc");
var pins=Directory.CreateDirectory(Path.Combine(Dlss5.Root,"games")).FullName;
var hash=Convert.ToHexString(System.Security.Cryptography.SHA256.HashData(File.ReadAllBytes(Paths.GameExe)));
File.WriteAllText(Path.Combine(pins,"rumble_roses_xx_alt.exe.sha256"),hash);
var pin=Path.Combine(pins,Path.GetFileName(Paths.GameExe)+".sha256");
File.Delete(pin);
Check(!Dlss5.MatchesGame(),"unlisted game");
File.WriteAllText(pin,hash);
Check(Dlss5.MatchesGame(),"matching game");
File.AppendAllText(Paths.GameExe,"changed");
Check(!Dlss5.MatchesGame(),"mismatched game");
string Status(int pid, string extra) {
    var path=Path.Combine(Directory.CreateDirectory(Path.Combine(Paths.Game,$"{pid}-test")).FullName,"status.json");
    File.WriteAllText(path, $"{{\"schema\":1,\"pid\":{pid},\"width\":1280,\"height\":720,\"state\":\"Closed\"{extra}}}");
    return path;
}
Check(Dlss5.ReadStatus(Status(1,"")) is { Reason: null }, "legacy status");
Check(Dlss5.ReadStatus(Status(2,",\"reason\":\"RTX 4090 requires FP16.\""))?.Reason=="RTX 4090 requires FP16.", "fallback");
File.WriteAllText(Paths.GameExe, "old");

try { Dlss5.SaveGraphics(t,"dlaa",true,"fsr",1.5); }
catch (ArgumentException) { Console.Error.WriteLine("FSR conflict"); Environment.Exit(1); }
Check(t.GetStr("rrxx_temporal","")=="off" && !t.GetBool("rrxx_dlss5",true),"FSR clears temporal");
Console.WriteLine("graphics settings OK");
'@ | Set-Content "$lab/Program.cs"
dotnet run --project "$lab/test.csproj" -c Release
if ($LASTEXITCODE) {throw 'settings test failed'}
