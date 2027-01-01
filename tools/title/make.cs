// Builds the title screen from graphics captured out of the owner's own ROMs.
// Usage: make.exe captures-folder output-folder   (see tools/title/make.sh)
using System; using System.Collections.Generic; using System.Drawing; using System.Drawing.Drawing2D; using System.IO; using System.Linq;
class Pic {   // premade pixels, 0xAARRGGBB
    public int W, H; public int[] P;
    public Pic(int w, int h) { W = w; H = h; P = new int[w * h]; }
    public int this[int x, int y] { get { return x < 0 || y < 0 || x >= W || y >= H ? 0 : P[y * W + x]; } set { if (x >= 0 && y >= 0 && x < W && y < H) P[y * W + x] = value; } }
    public static Pic Load(string f) { using (var b = new Bitmap(f)) return From(b); }
    public static Pic From(Bitmap b) { var r = new Pic(b.Width, b.Height); var d = b.LockBits(new Rectangle(0, 0, b.Width, b.Height), System.Drawing.Imaging.ImageLockMode.ReadOnly, System.Drawing.Imaging.PixelFormat.Format32bppArgb); System.Runtime.InteropServices.Marshal.Copy(d.Scan0, r.P, 0, r.P.Length); b.UnlockBits(d); return r; }
    public Bitmap Bmp() { var b = new Bitmap(W, H); var d = b.LockBits(new Rectangle(0, 0, W, H), System.Drawing.Imaging.ImageLockMode.WriteOnly, System.Drawing.Imaging.PixelFormat.Format32bppArgb); System.Runtime.InteropServices.Marshal.Copy(P, 0, d.Scan0, P.Length); b.UnlockBits(d); return b; }
    public Pic Cut(int x, int y, int w, int h, Func<Color, bool> keep) { var r = new Pic(w, h); for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { var c = Color.FromArgb(this[x + i, y + j]); if (c.A > 0 && keep(c)) r[i, j] = c.ToArgb(); } return r; }
    public void Put(Pic s, int x, int y) { for (int j = 0; j < s.H; j++) for (int i = 0; i < s.W; i++) if (s[i, j] != 0) this[x + i, y + j] = s[i, j]; }
    public void Blend(int x, int y, int c, double k) { if (x < 0 || y < 0 || x >= W || y >= H || k <= 0) return; int o = P[y * W + x]; Func<int, int> m = s => (int)(((o >> s) & 255) * (1 - k) + ((c >> s) & 255) * k + .5); P[y * W + x] = 255 << 24 | m(16) << 16 | m(8) << 8 | m(0); }
    public void Over(Pic s, int x, int y, double k) { for (int j = 0; j < s.H; j++) for (int i = 0; i < s.W; i++) { int c = s[i, j]; if (c != 0) Blend(x + i, y + j, c, k * ((c >> 24) & 255) / 255.0); } }
    public Pic Outline(int n) {   // a black edge, n pixels wide, so the art reads over the seal
        var r = new Pic(W + 2 * n, H + 2 * n);
        for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) if (this[i, j] != 0) for (int v = -n; v <= n; v++) for (int u = -n; u <= n; u++) if (u * u + v * v <= n * n + 1) r[i + n + u, j + n + v] = 255 << 24;
        r.Put(this, n, n); return r; }
}
class Make {
    const int RED = unchecked((int)0xFFA01020);
    static Pic logo, sub, one1, two1, one, two, orb, copy, blue, colour; static List<double[]> move = new List<double[]>();   // angle, top, bottom, light
    static bool Lit(Color c) { return Math.Max(c.R, Math.Max(c.G, c.B)) >= 100; }
    static Pic Text(string[] rows, int hash, int plus) { var p = new Pic(rows.Max(r => r.Length), rows.Length); for (int j = 0; j < p.H; j++) for (int i = 0; i < rows[j].Length; i++) if (rows[j][i] == '#') p[i, j] = hash; else if (rows[j][i] == '+') p[i, j] = plus; return p; }
    // The one character the old logo does not have, drawn to match its brush.
    static Pic Shin() {
        using (var b = new Bitmap(42 * 4, 46 * 4)) using (var g = Graphics.FromImage(b)) {
            g.SmoothingMode = SmoothingMode.AntiAlias; g.ScaleTransform(4, 4);
            Action<float, float[]> s = (w, q) => { using (var pen = new Pen(Color.White, w) { StartCap = LineCap.Round, EndCap = LineCap.Round, LineJoin = LineJoin.Round }) { var pt = new PointF[q.Length / 2]; for (int i = 0; i < pt.Length; i++) pt[i] = new PointF(q[2 * i], q[2 * i + 1]); g.DrawLines(pen, pt); } };
            s(5.2f, new float[] { 21, 2.5f, 20.5f, 10 }); s(4.4f, new float[] { 5, 7.5f, 14, 6.5f, 27, 7, 37, 6 });
            s(4.8f, new float[] { 10, 13, 10.5f, 22, 10, 32 }); s(4.8f, new float[] { 31, 13, 31.5f, 23, 31, 32 });
            s(3.2f, new float[] { 10, 13, 20, 12.6f, 31, 13 }); s(3.0f, new float[] { 11, 19.4f, 30, 19 }); s(3.0f, new float[] { 11, 25.6f, 30, 25.2f });
            s(4.6f, new float[] { 3, 33.5f, 13, 32.4f, 28, 33, 39, 32.2f });
            s(5.4f, new float[] { 13, 38.5f, 9, 41.5f, 4, 43 }); s(5.6f, new float[] { 28, 38.3f, 33, 41, 37.5f, 42.8f });
            var big = Pic.From(b); var r = new Pic(42, 46);
            for (int j = 0; j < 46; j++) for (int i = 0; i < 42; i++) { int a = 0; for (int v = 0; v < 4; v++) for (int u = 0; u < 4; u++) a += (big[i * 4 + u, j * 4 + v] >> 24) & 255; if (a > 16 * 128) r[i, j] = RED; }
            return r; } }
    static Pic Bare(Pic p) { var r = new Pic(p.W, p.H); for (int i = 0; i < p.P.Length; i++) r.P[i] = p.P[i] == 255 << 24 ? 0 : p.P[i]; return r; }
    static double Sm(double a, double b, double t) { return t <= a ? 0 : t >= b ? 1 : (t - a) / (b - a); }
    public const int SPIN = 240, BEAM = 352 + SPIN, TITLE = 430 + SPIN, DONE = 560 + SPIN, EACH = 105, CRAWL = 1230;   // the app's title.h has the same times
    static Pic[] texts;
    static readonly int[] beamC = { 0x0062C5, 0x0062C5, 0x0041C5, 0x0041C5, 0x002083, 0x002083, 0x002062, 0x002062, 0x000020, 0x000020, 0x000020, 0x000020, 0x000020 };
    static Pic Scene(int t, int choice) {   // t: frames since the app opened
        var o = new Pic(400, 240); for (int i = 0; i < o.P.Length; i++) o.P[i] = 255 << 24;
        if (t < Boot.LENGTH) { int b = Boot.Game(t); Boot.Draw(o, b, 72, Boot.TOP + 8, b < Boot.FADE ? 1 : (Boot.FADE + 28 - b) / 2 / 15.0); return o; } t -= Boot.LENGTH; if (t < 0) return o;
        if (t < CRAWL) { for (int i = 0; i < 10; i++) o.Over(texts[i], 200 - texts[i].W / 2, 38 + 16 * i, Sm(30 + EACH * i, 70 + EACH * i, t) * (1 - Sm(CRAWL - 50, CRAWL - 10, t))); return o; }
        t -= CRAWL;
        double dim = 1 - .52 * Sm(TITLE, TITLE + 40, t); int tip = 330 - (t - BEAM) * 36;
        if (t >= BEAM) for (int y = 0; y < 240; y++) for (int k = -12; k <= 12; k++) { int x = 302 - y + k; if (x > tip) o.Blend(x, y, k == 0 ? 0x62C5E6 : beamC[Math.Abs(k)], dim); }
        var m = move[Math.Min(t < SPIN ? Math.Min(t, 30) : t - SPIN, move.Count - 1)]; double turn = t < SPIN ? move[0][0] - t * (move[0][0] - move[100][0]) / 100 : m[0], light = t < 30 ? m[3] : 1; double cs = Math.Cos(turn), sn = Math.Sin(turn), sy = 141.5 / (m[2] - m[1]), cy = (m[1] + m[2]) / 2 + 8;
        for (int y = 0; y < 240; y++) for (int x = 130; x < 270; x++) {
            double X = (x - 200) * 259 / 256.0, Y = (y - cy) * sy * 231 / 256; double u = X * cs - Y * sn + 64, v = X * sn + Y * cs + 64;
            if (u < 0 || v < 0 || u >= 128 || v >= 128) continue; int c = (t >= BEAM && x > tip ? colour : blue)[(int)u, (int)v]; if (((c >> 24) & 255) > 0) o.Blend(x, y, c, dim * light); }
        for (int i = 0; i < 2; i++) { var l = texts[10 + i]; int n = (int)(16 * Sm(50 + 80 * i, 80 + 80 * i, t)); for (int j = 0; j < n; j++) for (int k = 0; k < l.W; k++) if (l[k, j] != 0) o.Blend(200 - l.W / 2 + k, 62 + 18 * i + j, l[k, j], 1 - Sm(400, 450, t)); }
        o.Over(logo, 200 - logo.W / 2, 76, Sm(TITLE + 20, TITLE + 70, t));
        int half = (int)(158 * Sm(TITLE + 70, TITLE + 100, t)); for (int x = 200 - half; x < 200 + half; x++) { o.Blend(x, 128, 0, 1); o.Blend(x, 129, 0xE6E6E6, 1); o.Blend(x, 130, 0, 1); }
        int rows = (int)(sub.H * Sm(TITLE + 100, TITLE + 120, t)); for (int j = 0; j < rows; j++) for (int i = 0; i < sub.W; i++) if (sub[i, j] != 0) o.Blend(200 - sub.W / 2 + i, 131 + j, sub[i, j], 1);
        double lo = Sm(TITLE + 100, TITLE + 120, t);
        o.Over(copy, 200 - copy.W / 2, 200, lo);
        return o; }
    static void Main(string[] a) {
        string d = a[0] + "/", w = a[1] + "/"; Func<Color, bool> red = c => c.R == 131 && c.G == 16 && c.B == 32, yel = c => c.R == 197 && c.G == 197 || c.R == 82 && c.G == 82 && c.B == 0, num = c => c.R == 230 && c.G == 230 || c.R == 82 && c.G == 82 && c.B == 0;
        var k = Pic.Load(d + "k2/f003840.png"); var s1 = Pic.Load(d + "s2/f005640.png");
        Pic a1 = k.Cut(11, 70, 70, 48, red), dot = k.Cut(81, 70, 12, 48, red), a2 = k.Cut(93, 70, 153, 48, red), sh = Shin();
        var l = new Pic(70 + 2 + 12 + 1 + 42 + 1 + 12 + 1 + 153, 48); l.Put(a1, 0, 0); l.Put(dot, 72, 0); l.Put(sh, 85, 1); l.Put(dot, 128, 0); l.Put(a2, 141, 0); for (int i = 0; i < l.P.Length; i++) if (l.P[i] != 0) l.P[i] = RED; logo = l.Outline(2);
        int Y = Color.FromArgb(230, 230, 24).ToArgb(), y2 = Color.FromArgb(110, 110, 0).ToArgb(); var old = k.Cut(38, 120, 176, 15, yel); for (int i = 0; i < old.P.Length; i++) if (old.P[i] != 0) old.P[i] = Color.FromArgb(old.P[i]).R > 100 ? Y : y2;
        var shin = Text(new[] { ".....###+....+#...........", "....#+..#....#.....+#.....", "...+#........#............", "...+#.......#.............", "....##......#.....#...#.#.", "......##...#+##...#...##.#", "......#+...##.#..+#...#..#", "......#+...#..#..#....#..#", ".#...+#...+#..#..#+..+#..#", ".+###+....#+..##.##..#...##" }, Y, y2);
        var st = new Pic(30 + 176, 15); st.Put(shin, 0, 1); st.Put(old, 28, 0); sub = st.Outline(1);
        one = k.Cut(64, 152, 9, 15, num).Outline(1); two = k.Cut(178, 152, 14, 15, num).Outline(1);
        one1 = Bare(one); two1 = Bare(two); var kb = Pic.Load(d + "k2/f004320.png"); orb = kb.Cut(59, 150, 19, 18, c => c.R > 90 && c.B > 60 && c.G < 60); for (int j = 0; j < orb.H; j++) { int lo = -1, hi = -1; for (int i = 0; i < orb.W; i++) if (orb[i, j] != 0) { if (lo < 0) lo = i; hi = i; } for (int i = lo + 1; lo >= 0 && i < hi; i++) if (orb[i, j] == 0) orb[i, j] = orb[i - 1, j]; }
        // Both years in game 1's digits. Its title has no 4, so that one is copied from its status screen, which uses the same font.
        int W0 = Color.FromArgb(230, 230, 230).ToArgb(); var four = Text(new[] { "#....#", "#....#", "#....#", "#....#", "######", ".....#", ".....#" }, W0, W0);
        var c0 = new Pic(156, 17); c0.Put(s1.Cut(72, 174, 42, 17, Lit), 0, 0); c0[43, 15] = c0[44, 15] = c0[43, 14] = c0[44, 14] = c0[43, 16] = W0;
        c0.Put(s1.Cut(80, 174, 24, 17, Lit), 48, 0); c0.Put(four, 73, 10); c0.Put(s1.Cut(121, 174, 66, 17, Lit), 88, 0); copy = c0.Outline(1);
        Func<Color, bool> all = c => true; blue = Pic.Load(d + "s3/blue.png").Cut(64, 32, 128, 128, all); colour = Pic.Load(d + "s3/colour.png").Cut(64, 32, 128, 128, all);
        Boot.Load(d + "lg");
        var rom = File.ReadAllBytes(d + "k.sfc"); texts = Crawl.Text.Select(s => Crawl.Line(rom, s)).ToArray();
        // The movement: the angle comes from the game's own matrix, top and bottom from its picture.
        var lines = File.ReadAllLines(d + "move.log"); var key = new List<double[]>();   // one entry every two frames
        for (int f = 0; f < lines.Length; f++) { var v = lines[f].Split(' ').Skip(1).Select(int.Parse).Select(q => q > 32767 ? q - 65536 : q).ToArray(); var p = Pic.Load(d + "f2/" + f.ToString("000") + ".png"); int t0 = -1, t1 = 0; for (int y = 0; y < 224; y++) for (int x = 60; x < 196; x++) if ((p[x, y] & 0xFFFFFF) != 0) { if (t0 < 0) t0 = y; t1 = y; break; }
            if (t1 > 170 || (t0 >= 0 && t0 < 22)) break;   // the beam has started
            if (t0 >= 0 && (v[8] & 128) == 0) key.Add(new double[] { Math.Atan2(v[2] / 259.0, v[3] / 231.0), t0, t1 + 1, (v[8] & 15) / 15.0 }); }
        for (int i = 1; i < key.Count; i++) while (key[i][0] - key[i - 1][0] > Math.PI) key[i][0] -= 2 * Math.PI;
        for (int i = 0; i < 2 * key.Count - 1; i++) move.Add(i % 2 == 0 ? key[i / 2] : key[i / 2].Zip(key[i / 2 + 1], (x, y) => (x + y) / 2).ToArray());
        for (int i = 0; i < move.Count; i += 30) Console.Write("{0}:{1:0}/{2}-{3} ", i, move[i][0] * 57.3, move[i][1], move[i][2]); Console.WriteLine();
        // title.bin: ten rectangles, the movement, one 512x256 picture, then the text: twelve widths and a 256x256 picture.
        var parts = new[] { blue, colour, logo, sub, one, two, one1, two1, orb, copy }; int[] px = { 0, 128, 0, 256, 256, 276, 296, 316, 340, 256 }, py = { 0, 0, 132, 24, 48, 48, 48, 48, 48, 0 };
        var atlas = new Pic(512, 256); using (var o = new BinaryWriter(File.Create(w + "title.bin"))) {
            o.Write("KSMTART3".ToCharArray()); for (int i = 0; i < 10; i++) { atlas.Put(parts[i], px[i], py[i]); if (px[i] + parts[i].W > 512 || py[i] + parts[i].H > 256) throw new Exception("part " + i + " does not fit"); foreach (int q in new[] { px[i], py[i], parts[i].W, parts[i].H }) o.Write((ushort)q); }
            o.Write((ushort)move.Count); o.Write((ushort)0); foreach (var q in move) { o.Write((short)(q[0] * 4096)); o.Write((short)(q[1] * 16)); o.Write((short)(q[2] * 16)); o.Write((short)(q[3] * 255)); }
            var words = new Pic(256, 256); for (int i = 0; i < 12; i++) { words.Put(texts[i], 0, 16 * i); o.Write((ushort)texts[i].W); }
            o.Write((ushort)Boot.Cels.Count); foreach (var q in Boot.Cels) foreach (int v in q) o.Write((short)v);
            var word = Scare.Word(File.ReadAllBytes("build/lab2/1.sfc")); words.Put(word, 0, 200);
            if (a.Length > 2 && a[2] == "film") Film.Write(w + "scare.avi", w + "scare.wav", Scare.LENGTH / 2, 0, i => Scare.Scene(word, i * 2));
            foreach (var page in new[] { atlas, words, Boot.Page }) foreach (int c in page.P) o.Write((ushort)((c >> 24 & 255) < 128 ? 0 : (c >> 19 & 31) << 11 | (c >> 11 & 31) << 6 | (c >> 3 & 31) << 1 | 1)); }
        if (a.Length > 2 && a[2] == "film") Film.Write(w + "title.avi", w + "title.wav", 45 * 30, Boot.LENGTH / 60.0, i => Scene(i * 2, 0));
        if (a.Length > 2 && a[2] == "gif") { int go = Boot.LENGTH + CRAWL; int[] at = { 350, Boot.LENGTH + 900, go + 200, go + BEAM - 5, go + BEAM + 6, go + BEAM + 40, go + TITLE + 60, go + DONE + 5 }; var gif = new Gif(w + "title.gif", at.Select(t => Scene(t, 0)), 2); int end = go + DONE; Func<int, int> step = t => t >= Boot.LENGTH && t < go ? 9 : 3; var ts = new List<int>(); for (int t = 0; t < end; t += step(t)) ts.Add(t); ts.Add(end + 5); var pics = ts.AsParallel().AsOrdered().Select(t => Scene(t, 0)).ToArray(); for (int i = 0; i < pics.Length; i++) gif.Add(pics[i], i == pics.Length - 1 ? 300 : step(ts[i]) * 5 / 3); gif.End(); foreach (int t in at) Scene(t, 0).Bmp().Save(w + "at" + t.ToString("0000") + ".png"); }
        var big = new Bitmap(800, 480); using (var g = Graphics.FromImage(big)) { g.InterpolationMode = InterpolationMode.NearestNeighbor; g.PixelOffsetMode = PixelOffsetMode.Half; g.DrawImage(Scene(Boot.LENGTH + CRAWL + DONE + 5, 0).Bmp(), 0, 0, 800, 480); } big.Save(w + "final.png");
    }
}
