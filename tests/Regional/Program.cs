using RRXXLauncher;

static void Equal<T>(T expected, T actual)
{
    if (!EqualityComparer<T>.Default.Equals(expected, actual))
        throw new Exception($"Expected {expected}, got {actual}");
}

static void Throws<T>(Action action) where T : Exception
{
    try { action(); }
    catch (T) { return; }
    throw new Exception($"Expected {typeof(T).Name}");
}

static string Image(string name) => Environment.GetEnvironmentVariable(name)
    ?? throw new Exception($"Set {name} to the local disc image.");

try
{
    foreach (var suite in args)
    {
        switch (suite)
        {
            case "disc":
                Equal(DiscRegion.Usa, Disc.Identify("78c5df22b3ed4527cc9f8b1f43321a46b62d9ddf"));
                Equal(DiscRegion.Japan, Disc.Identify("F2EAED0952654911835737B87A9D714EBE66329A"));
                Throws<InvalidDataException>(() => Disc.Identify(new string('0', 40)));
                break;
            case "base":
                Disc.CheckRepair(DiscRegion.Japan, DiscRegion.Japan);
                Disc.CheckRepair(DiscRegion.Usa, DiscRegion.Usa);
                Throws<InvalidDataException>(() => Disc.CheckRepair(DiscRegion.Usa, DiscRegion.Japan));
                Throws<InvalidDataException>(() => Disc.CheckRepair(DiscRegion.Japan, DiscRegion.Usa));
                break;
            case "media":
            case "media-real":
            {
                var root = Directory.CreateTempSubdirectory("rrxx-media-").FullName;
                var progress = new Progress<(string, double)>();
                var ct = CancellationToken.None;
                try
                {
                    var cache = Path.Combine(root, "japanese-media");
                    if (Environment.GetEnvironmentVariable("RRXX_TEST_LINK") is { } link)
                        Throws<InvalidDataException>(() => JapaneseMedia.Import(link, root, progress, ct));
                    var folder = Path.Combine(root, "disc");
                    Directory.CreateDirectory(folder);
                    Throws<InvalidDataException>(() => JapaneseMedia.Import(folder, root, progress, ct));
                    Equal(false, Directory.Exists(cache));
                    // Minimal XDVDFS table with one file whose range extends past EOF.
                    var iso = Path.Combine(root, "short.iso");
                    using (var stream = File.Create(iso))
                    using (var w = new BinaryWriter(stream))
                    {
                        stream.Position = 32 * 2048;
                        w.Write("MICROSOFT*XBOX*MEDIA"u8);
                        w.Write(33); w.Write(32);
                        stream.Position = 33 * 2048;
                        w.Write(0); w.Write(34); w.Write(32);
                        w.Write((byte)0); w.Write((byte)4); w.Write("test"u8);
                        stream.SetLength(34 * 2048);
                    }
                    using (var bad = new Xgd(iso))
                        Throws<InvalidDataException>(() => bad.CopyEntry(bad.Find("test")!, Stream.Null, ct));
                    if (suite == "media") break;
                    Throws<InvalidDataException>(() => JapaneseMedia.Import(Image("RRXX_US_ISO"), root, progress, ct));
                    JapaneseMedia.Import(Image("RRXX_JP_ISO"), root, progress, ct);
                    Equal(true, JapaneseMedia.Ready(root));
                    Equal(3, Directory.GetFiles(cache, "*", SearchOption.AllDirectories).Length);
                    Directory.Delete(folder);
                    Directory.Move(cache, folder);
                    using var stop = new CancellationTokenSource();
                    Throws<OperationCanceledException>(() => JapaneseMedia.Import(folder, root, new CancelLast(stop), stop.Token));
                    Equal(false, Directory.Exists(cache));
                    JapaneseMedia.Import(folder, root, progress, ct);
                    Equal(true, JapaneseMedia.Ready(root));
                    var credits = Path.Combine(folder, "movies/movie001.wmv");
                    using (var file = File.OpenWrite(credits)) file.WriteByte(0);
                    File.Delete(Path.Combine(cache, "pac/sound.pac"));
                    Throws<InvalidDataException>(() => JapaneseMedia.Import(folder, root, progress, ct));
                    Equal(true, File.Exists(Path.Combine(cache, "movies/movie001.wmv")));
                    File.WriteAllText(Path.Combine(cache, "keep.txt"), "other");
                    Throws<InvalidDataException>(() => JapaneseMedia.Import(folder, root, progress, ct));
                    Equal("other", File.ReadAllText(Path.Combine(cache, "keep.txt")));
                }
                finally { Directory.Delete(root, true); }
                break;
            }
            case "selection":
            {
                var game = Directory.CreateTempSubdirectory("rrxx-choice-").FullName;
                try
                {
                    Equal(false, JapaneseMedia.Selected(game, DiscRegion.Usa));
                    Equal(true, JapaneseMedia.Selected(game, DiscRegion.Japan));
                    Throws<InvalidDataException>(() => JapaneseMedia.Select(game, DiscRegion.Usa, true));
                    JapaneseMedia.Select(game, DiscRegion.Japan, false);
                    Equal(false, JapaneseMedia.Selected(game, DiscRegion.Japan));
                    Equal(false, JapaneseMedia.Selected(game, DiscRegion.Usa));
                    File.WriteAllText(Path.Combine(game, "japanese-voices.txt"), "bogus");
                    Equal(true, JapaneseMedia.Selected(game, DiscRegion.Japan));
                    var mods = Directory.CreateDirectory(Path.Combine(game, "other-mods", "pac"));
                    File.WriteAllText(Path.Combine(mods.FullName, "sound_e.pac"), "other");
                    Equal(true, JapaneseMedia.CheckLaunch(game, DiscRegion.Japan, mods.Parent!.FullName)!.Contains("sound_e.pac"));
                    Equal(true, JapaneseMedia.CheckLaunch(game, DiscRegion.Japan, null)?.Contains("sound.pac") == true);
                    Throws<InvalidDataException>(() => JapaneseMedia.Select(game, DiscRegion.Japan, true));
                    Throws<InvalidDataException>(() => JapaneseMedia.Select(game, DiscRegion.Japan, true, mods.Parent.FullName));
                    Equal("bogus", File.ReadAllText(Path.Combine(game, "japanese-voices.txt")));
                }
                finally { Directory.Delete(game, true); }
                break;
            }
            case "stage-real":
                using (var us = new Xgd(Image("RRXX_US_ISO")))
                using (var japan = new Xgd(Image("RRXX_JP_ISO")))
                {
                    Equal(DiscRegion.Usa, Disc.Read(us));
                    Equal(DiscRegion.Japan, Disc.Read(japan));
                    foreach (var (disc, path) in new[] { (japan, "out/jp-src"), (us, "out/us-src") })
                    {
                        var root = Path.Combine(path, "assets");
                        foreach (var dir in new[] { "out", path, root })
                            Equal(false, File.GetAttributes(dir).HasFlag(FileAttributes.ReparsePoint));
                        Equal(false, Directory.EnumerateFileSystemEntries(root).Any(p => Path.GetFileName(p) != "README.md"));
                        disc.ExtractAll(root, new Progress<(string, double)>(), CancellationToken.None);
                        Console.WriteLine("Staged " + path);
                    }
                }
                break;
            case "discs-real":
                using (var usa = new Xgd(Image("RRXX_US_ISO")))
                using (var jp = new Xgd(Image("RRXX_JP_ISO")))
                {
                    Equal(DiscRegion.Usa, Disc.Read(usa));
                    Equal(DiscRegion.Japan, Disc.Read(jp));
                    jp.Entries.Add(jp.Find("default.xex")!);
                    Throws<InvalidDataException>(() => Disc.Read(jp));
                    usa.Entries.Clear();
                    Throws<InvalidDataException>(() => Disc.Read(usa));
                }
                break;
            default: throw new Exception("Unknown suite: " + suite);
        }
        Console.WriteLine("PASS " + suite);
    }
    return args.Length == 0 ? 1 : 0;
}
catch (Exception error)
{
    Console.Error.WriteLine(error);
    return 1;
}

sealed class CancelLast(CancellationTokenSource stop) : IProgress<(string, double)>
{
    public void Report((string, double) value)
    {
        if (value.Item1.EndsWith("movie001.wmv")) stop.Cancel();
    }
}
