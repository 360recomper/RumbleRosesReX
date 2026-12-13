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
