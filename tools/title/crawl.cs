// The opening text in the old game's handwriting. Its font sits uncompressed at 23F000 in the owner's ROM, but only has the letters
// its own text needed, so I, G, M, H, F and p are drawn here in the same style.
using System; using System.Collections.Generic; using System.Linq;
static class Crawl {
    public static readonly string[] Text = {
        "In the beginning, a covenant", "was made between God and man.", "Man broke it.", "He carved a seal, spoke a name,", "and something answered.",
        "Fire fell upon the city.", "Then came the water.", "And those who were left", "prayed for a savior,", "never asking who would answer.",
        "This is the old testament", "of those who chose." };   // the last two are the closing line, over the insignia
    static readonly Dictionary<char, string[]> own = new Dictionary<char, string[]> {
        { 'I', new[] { "", "", "", "...+#####+..", ".....+#.....", ".....#+.....", ".....#......", "....+#......", "....#+......", "....#.......", "...+#.......", ".+#####+...." } },
        { 'H', new[] { "", "", "..........+#", "..+##.....#+", ".+#.#+...+#.", ".#..#....#+.", ".+.+#....#..", "...#+#####..", "...#....+#..", "..+#....#+..", "..#+....#..#", ".##+....+##+" } },
        { 'M', new[] { "", "", "............+#", "..+##....+##+.", ".+#.#+..+#+#..", ".#..##..#.+#..", ".+.+##.#+.#+..", "...#.###..#...", "...#.+#+..#...", "..+#..+..+#...", "..#+.....#+.#.", ".##+.....+##+." } },
        { 'G', new[] { "", "", "", "...+####+..", "..+#+..+#..", ".+#.....+..", ".#+........", ".#.........", ".#...+####+", ".#+....+#..", ".+#+..+#+..", "..+####+..." } },
        { 'F', new[] { "", "", "...........#.", "..+#######+..", ".+#+..#......", ".#+..+#......", ".#...#+......", ".+..+#####+..", "....#+.......", "....#........", "...+#........", "..####+......" } },
        { 'p', new[] { "", "", "", "", "", ".##+##..", "#+##..#.", ".##...#.", ".#+...#.", ".#...+#.", "+#...#+.", "#+###+..", "#.......", "#.......", "##+....." } } };
    // letter: first tile, tiles wide, first and last column used
    static readonly Dictionary<char, int[]> old = new Dictionary<char, int[]> { { 'A', new[] { 0, 2, 4, 14 } }, { 'B', new[] { 2, 2, 5, 14 } }, { 'T', new[] { 4, 2, 4, 14 } }, { 'm', new[] { 0x21, 2, 0, 9 } }, { 'w', new[] { 0x2A, 2, 4, 15 } } };
    static int Tile(char c) {
        int i = "abcdefghik".IndexOf(c); if (i >= 0) return 6 + i;
        switch (c) { case 'l': return 0x20; case 'n': return 0x23; case 'o': return 0x24; case 'r': return 0x25; case 's': return 0x26; case 't': return 0x27; case 'u': return 0x28; case 'v': return 0x29; case 'y': return 0x2C; case ',': return 0x2D; case '.': return 0x2E; }
        throw new Exception("no letter " + c); }
    public static Pic Line(byte[] rom, string s) {
        int white = unchecked((int)0xFFE6E6E6), grey = unchecked((int)0xFF838383); var p = new Pic(320, 16); int x = 0;
        foreach (char c in s) {
            string[] g; int[] o; if (c == ' ') { x += 7; continue; }
            if (own.TryGetValue(c, out g)) { for (int j = 0; j < g.Length; j++) for (int i = 0; i < g[j].Length; i++) if (g[j][i] != '.') p[x + i, j] = g[j][i] == '#' ? white : grey; x += c == 'p' ? 8 : g.Max(r => r.Length); continue; }
            if (!old.TryGetValue(c, out o)) o = new[] { Tile(c), 1, 0, 7 };
            for (int j = 0; j < 16; j++) for (int i = o[2]; i <= o[3]; i++) { int k = 0x23F000 + (o[0] + i / 8) * 16 + (j > 7 ? 0x100 : 0) + 2 * (j & 7), b = 7 - (i & 7), v = (rom[k] >> b & 1) | (rom[k + 1] >> b & 1) * 2; if (v != 0) p[x + i - o[2], j] = v == 3 ? white : grey; }
            x += o[3] - o[2] + 1; }
        if (x > 256) throw new Exception("line too wide: " + s);
        return p.Cut(0, 0, x, 16, q => true); }
}
