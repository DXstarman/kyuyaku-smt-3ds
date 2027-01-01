// Game 1's animated logo. One letter turns at a time, so only that letter's pictures are kept, plus the finished word.
using System; using System.Collections.Generic; using System.IO; using System.Linq;
static class Boot {
    public const int FADE = 736, SPUN = 303, HELD = SPUN + 80, LENGTH = HELD + 38, TOP = 80, HIGH = 46;
    static readonly int[] end = { 47, 79, 111, 138, 172, 207 }, starts = { 0, 127, 248, 369, 490, 606 };   // where each letter ends; when each letter's turn starts
    public static Pic Page = new Pic(512, 256); public static List<int[]> Cels = new List<int[]>();   // frame, x, y, width, screen x, finished letters
    static int px, py; static Dictionary<string, int[]> have = new Dictionary<string, int[]>();
    static int[] Store(Pic p) { string key = string.Join(",", p.P) + "/" + p.W; int[] at; if (have.TryGetValue(key, out at)) return at; if (px + p.W > 512) { px = 0; py += HIGH; } if (py + HIGH > 256) throw new Exception("logo page is full"); Page.Put(p, px, py); at = new[] { px, py }; px += p.W; return have[key] = at; }
    public static void Load(string dir) {
        var f = Enumerable.Range(1, 740).AsParallel().AsOrdered().Select(i => Pic.Load(dir + "/f" + i.ToString("000000") + ".png").Cut(0, TOP, 256, HIGH, c => c.R + c.G + c.B > 0)).ToArray(); var full = f[699];
        for (int k = 0; k < 5; k++) { int w = end[k + 1] - end[k]; var at = Store(full.Cut(end[k] + 1, 0, w, HIGH, c => true)); Cels.Add(new[] { -1, at[0], at[1], w, end[k] + 1, 0 }); }
        for (int i = 0; i < FADE - 1; i++) { if (i > 0 && f[i].P.SequenceEqual(f[i - 1].P)) continue;
            int t = i + 1, k = 0; while (k < 5 && t >= starts[k + 1]) k++; int x0 = 999, x1 = -1; for (int y = 0; y < HIGH; y++) for (int x = end[k] + 1; x < 256; x++) if (f[i][x, y] != 0) { x0 = Math.Min(x0, x); x1 = Math.Max(x1, x); }
            if (x1 < 0) { Cels.Add(new[] { t, 0, 0, 0, 0, k }); continue; } var at = Store(f[i].Cut(x0, 0, x1 - x0 + 1, HIGH, c => true)); Cels.Add(new[] { t, at[0], at[1], x1 - x0 + 1, x0, k }); }
        for (int t = 1; t < FADE; t++) { var o = new Pic(256, HIGH); Draw(o, t, 0, 0, 1); for (int i = 0; i < o.P.Length; i++) if (((o.P[i] ^ f[t - 1].P[i]) & 0xFFFFFF) != 0) throw new Exception("logo frame " + t + " differs"); }
        Console.WriteLine("logo: {0} pictures, all {1} frames equal to the game", Cels.Count - 5, FADE - 1); }
    public static int Game(int t) { return t < SPUN ? 2 * t + 1 : t < HELD ? FADE - 1 : FADE + t - HELD; }   // our frame to the game's: the letters turn twice as fast
    public static void Draw(Pic o, int t, int dx, int dy, double light) {
        int[] c = null; foreach (var q in Cels.Skip(5)) if (q[0] <= t) c = q; if (c == null || light <= 0) return;
        for (int k = 0; k <= c[5]; k++) { var q = k < c[5] ? Cels[k] : c; o.Over(Page.Cut(q[1], q[2], q[3], HIGH, v => true), q[4] + dx, dy, light); } }
}
