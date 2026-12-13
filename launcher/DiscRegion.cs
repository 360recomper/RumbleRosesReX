namespace RRXXLauncher;

public enum DiscRegion { Usa, Japan }

public static class Disc
{
    const string JapanSha1 = "f2eaed0952654911835737b87a9d714ebe66329a";

    public static DiscRegion Identify(string xexSha1) => xexSha1.ToLowerInvariant() switch
    {
        Xgd.XexSha1 => DiscRegion.Usa,
        JapanSha1 => DiscRegion.Japan,
        _ => throw new InvalidDataException("Choose a supported USA or Japanese Rumble Roses XX disc.")
    };

    public static DiscRegion Installed(string assets)
    {
        using var file = File.OpenRead(Path.Combine(assets, "default.xex"));
        return Identify(Convert.ToHexString(System.Security.Cryptography.SHA1.HashData(file)));
    }

    public static void CheckRepair(DiscRegion installed, DiscRegion incoming)
    {
        if (installed != incoming)
            throw new InvalidDataException($"This installation uses the {installed} disc. Use the same region to repair it or install the other region separately.");
    }

    public static DiscRegion Read(Xgd image)
    {
        var roots = image.Entries.Where(e => !e.IsDir &&
            e.Path.Equals("default.xex", StringComparison.OrdinalIgnoreCase)).ToList();
        if (roots.Count != 1) throw new InvalidDataException("Expected exactly one default.xex at the disc root.");
        return Identify(image.Sha1(roots[0]));
    }
}
