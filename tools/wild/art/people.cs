// The pictures that are built from the games' own sprites, taken from the owner's ROMs (tools/vision, build/demons): the students, the
// shrine, the idols, the mural and the sleeper. Everything is brought to the colour steps both games use for people.
using System; using System.Collections.Generic; using System.Drawing; using System.Drawing.Drawing2D; using System.Drawing.Imaging;
class Art {   // a picture as colours, -1 = nothing
    public int W, H; public int[] P; public Art(int w, int h) { W = w; H = h; P = new int[w * h]; for (int i = 0; i < P.Length; i++) P[i] = -1; }
    public int this[int x, int y] { get { return x < 0 || y < 0 || x >= W || y >= H ? -1 : P[y * W + x]; } set { if (x >= 0 && y >= 0 && x < W && y < H) P[y * W + x] = value; } }
    public static Art Of(Bitmap b, Rectangle r, bool key) { Art a = new Art(r.Width, r.Height); int bg = key ? b.GetPixel(r.Right - 3, r.Y + 3).ToArgb() & 0xFFFFFF : -2; for (int y = 0; y < r.Height; y++) for (int x = 0; x < r.Width; x++) { Color c = b.GetPixel(r.X + x, r.Y + y); int v = c.ToArgb() & 0xFFFFFF; a[x, y] = c.A < 128 || v == bg ? -1 : v; } return a; }
    public static Art Load(string f) { using (Bitmap b = new Bitmap(f)) return Of(b, new Rectangle(0, 0, b.Width, b.Height), false); }
    public Art Map(Func<int, int, int, int> f) { Art a = new Art(W, H); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (this[x, y] >= 0) a[x, y] = f(this[x, y], x, y); return a; }
    public Art Flip() { Art a = new Art(W, H); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) a[x, y] = this[W - 1 - x, y]; return a; }
    public Art Trim() { int x0 = W, x1 = 0, y0 = H, y1 = 0; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (this[x, y] >= 0) { x0 = Math.Min(x0, x); x1 = Math.Max(x1, x); y0 = Math.Min(y0, y); y1 = Math.Max(y1, y); } Art a = new Art(x1 - x0 + 1, y1 - y0 + 1); a.Put(this, -x0, -y0); return a; }
    public void Put(Art o, int x0, int y0) { for (int y = 0; y < o.H; y++) for (int x = 0; x < o.W; x++) if (o[x, y] >= 0) this[x0 + x, y0 + y] = o[x, y]; }
    public Art Twice() { Art a = new Art(2 * W, 2 * H); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int p = this[x, y], u = this[x, y - 1], d = this[x, y + 1], l = this[x - 1, y], r = this[x + 1, y]; bool ok = u != d && l != r; a[2 * x, 2 * y] = ok && l == u ? l : p; a[2 * x + 1, 2 * y] = ok && u == r ? r : p; a[2 * x, 2 * y + 1] = ok && l == d ? l : p; a[2 * x + 1, 2 * y + 1] = ok && d == r ? r : p; } return a; }
    public Bitmap Bmp() { Bitmap b = new Bitmap(W, H, PixelFormat.Format32bppArgb); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (this[x, y] >= 0) b.SetPixel(x, y, Color.FromArgb(255, Color.FromArgb(this[x, y]))); return b; }
    public static int Lum(int c) { return ((c >> 16) * 77 + (c >> 8 & 255) * 150 + (c & 255) * 29) >> 8; }
    static readonly int[] Steps = { 0, 0x20, 0x41, 0x62, 0x83, 0xA4, 0xC5, 0xE6 };
    static int Snap(double v) { int b = 0; for (int i = 0; i < 8; i++) if (Math.Abs(Steps[i] - v) < Math.Abs(Steps[b] - v)) b = i; return Steps[b]; }
    public static int Snap(double r, double g, double b) { return Snap(r) << 16 | Snap(g) << 8 | Snap(b); }
    public Art Grim(double sat, double gain, int colours) {   // duller and darker, in the games' steps, with no more than so many colours
        Art a = Map((c, x, y) => { double l = Lum(c), k = gain * (0.72 + 0.28 * l / 255); return Snap((l + ((c >> 16) - l) * sat) * k, (l + ((c >> 8 & 255) - l) * sat) * k, (l + ((c & 255) - l) * sat) * k); });
        for (; ; ) { var n = new Dictionary<int, int>(); foreach (int c in a.P) if (c >= 0) { int v; n.TryGetValue(c, out v); n[c] = v + 1; } if (n.Count <= colours) return a; int least = -1; foreach (var p in n) if (least < 0 || p.Value < n[least]) least = p.Key; int to = -1, bd = 1 << 30; foreach (int c in n.Keys) if (c != least) { int dr = (c >> 16) - (least >> 16), dg = (c >> 8 & 255) - (least >> 8 & 255), db = (c & 255) - (least & 255), d = 2 * dr * dr + 4 * dg * dg + db * db; if (d < bd) { bd = d; to = c; } } for (int i = 0; i < a.P.Length; i++) if (a.P[i] == least) a.P[i] = to; }
    }
}
static partial class Draw {
    static string V = "build/vision/", V2 = "build/vis2/art/", DM = "build/demons/";
    static Art Demon(int id) { using (Bitmap b = new Bitmap(DM + "2_" + id.ToString("X2") + ".png")) return Art.Of(b, new Rectangle(41, 114, 74, 82), true); }
    static Art Text(string[] rows, Dictionary<char, int> pal) { Art a = new Art(rows[0].Length, rows.Length); for (int y = 0; y < rows.Length; y++) { if (rows[y].Length != a.W) throw new Exception("row " + y + " has " + rows[y].Length); for (int x = 0; x < a.W; x++) if (rows[y][x] != '.') a[x, y] = pal[rows[y][x]]; } return a; }
    // uniform: jacket dark, mid, light; tie; plaid of four; hair dark, light; button
    static Art Girl(int[] u, int sock, bool ribbon) {
        Art a = Art.Load(V + "p4B.png"); string[] top = {
            "....DDweewDD....", "..LBBDWeeWDBBL..", ".LBBBDWWWWDBBBL.", ".LBBBDWRRWDBBBL.", ".LDBBBRRRRBBBDL.", ".BDBBBDRrDBBBDB.", ".BDBLBBrrBBLBDB.", ".BDBLBBWDBBLBDB.",
            ".BDBBBBDDBBBBDB.", ".BDBBBBgDBBBBDB.", ".BaDBBBBDBBBDaB.", ".DBaDBBBDBBDaBD.", ".aDaaBBgDBBaaDa.", ".akaaBBBDBBaaka.", "..aaaDBBDBDaaa..", "...aaDDDDDDaa..." };
        if (!ribbon) { top[3] = ".LBBBDWRRWDBBBL."; top[4] = ".LDBBBDRRDBBBDL."; top[5] = ".BDBBBDRrDBBBDB."; top[6] = ".BDBLBBDrBBLBDB."; }
        var p = new Dictionary<char, int> { { 'D', u[0] }, { 'B', u[1] }, { 'L', u[2] }, { 'R', u[3] }, { 'r', (u[3] >> 1) & 0x7F7F7F }, { 'W', 0xE6E6E6 }, { 'w', 0xA4A4C5 }, { 'e', 0x836241 }, { 'a', 0 }, { 'g', u[10] }, { 'k', 0x412020 } };
        a = a.Map((c, x, y) => {
            if (y < 10 && c == 0) return y < 6 && (x == 6 || x == 7 || (y < 3 && x == 8)) ? u[9] : y > 0 && ((x + y) % 3 != 0) && y < 8 ? u[8] : 0;
            if (y >= 27 && y < 39) return c == 0x000020 ? u[4] : c == 0x414162 ? u[5] : c == 0x8383A4 ? u[6] : c == 0xA4C5E6 ? u[7] : c;
            if (sock > 0 && y >= sock && y < 55) { bool white = u[11] > 0x808080; return c == 0x836241 ? u[11] : c == 0x412020 ? 0x202020 : white ? 0x8383A4 : 0; }
            if (y >= 55 && (c == 0x000041 || c == 0x0000A4 || c == 0x000020)) return c == 0x0000A4 ? 0x624120 : 0x412020; return c; });
        for (int y = 11; y < 27; y++) for (int x = 0; x < 16; x++) a[x, y] = -1; a.Put(Text(top, p), 0, 11); return a;
    }
    static Art Boy(int[] u, int trousers) {   // trousers: 0 plain, 1 checked, 2 striped across
        return Art.Load(V + "p4E.png").Map((c, x, y) => {
            if (y < 7 && (c == 0x834100 || c == 0xC58300)) return c == 0x834100 ? 0 : x < 13 && y < 3 ? u[9] : u[8];
            if (y >= 12 && y < 19 && (x == 12 || x == 13) && c == 0) return y == 18 ? (u[3] >> 1) & 0x7F7F7F : u[3];
            if (y >= 11 && y < 38) return c == 0x000020 ? u[0] : c == 0x002020 ? u[1] : c == 0x002041 ? u[2] : c == 0x414162 ? u[10] : c == 0xA4C5E6 ? 0xE6E6E6 : c;
            if (y >= 38 && y < 62 && c != 0) { int b = c == 0x002041 ? 2 : c == 0x002020 ? 1 : 0, q = (y - 38) % 6;
                if (trousers == 2) return q < 2 ? u[6] : q == 2 ? u[7] : q == 3 ? u[5] : u[4]; if (trousers == 1) return q == 0 ? u[6] : x % 3 == 0 ? u[5] : u[4]; return b == 2 ? u[5] : b == 1 ? u[5] : u[4]; }
            return y >= 61 && c != 0 ? 0x412020 : c; });
    }
    static Art Pair(int[] u, int sock, bool ribbon, int trousers) { Art a = new Art(50, 64); a.Put(Girl(u, sock, ribbon), 0, 5); a.Put(Boy(u, trousers), 21, 0); return a; }
    static Art Ramp(Art a, params int[] r) { return a.Map((c, x, y) => r[Math.Min(r.Length - 1, Art.Lum(c) * r.Length / 232)]); }
    static Art Shrine2() {
        Pic p = new Pic("s", 116, 92, "000000 200000 410000 620000 830000 A42020 C54141"); p.Space(1, 0, 0);
        p.Poly("200000", "14,24 102,24 106,92 10,92"); for (int i = 0; i < 7; i++) p.Line("000000", 1, Pt(18 + i * 13.4f, 26) + Pt(16 + i * 14, 80));
        p.Poly("410000", "3,11 12,7 104,7 113,11 109,16 7,16"); p.Poly("830000", "0,7 11,3 105,3 116,7 112,11 104,7 12,7 4,11"); p.Line("C54141", 1, "11,3.5 105,3.5"); p.Box("620000", 12, 21, 92, 4); p.Box("A42020", 12, 21, 92, 1);
        foreach (float x in new float[] { 15, 94 }) { p.Box("620000", x, 16, 7, 70); p.Box("A42020", x + 1, 16, 2, 70); p.Box("200000", x + 5, 16, 2, 70); p.Box("000000", x - 1, 82, 9, 6); }
        p.Poly("410000", "30,92 33,80 83,80 86,92"); p.Box("830000", 31, 79, 54, 2); p.Box("200000", 32, 84, 52, 1); Art a = Art.Of(p.Done(false), new Rectangle(0, 0, 116, 92), false);
        Art jack = Demon(0x8E).Trim(); Art j = new Art(jack.W, jack.H); for (int y = 0; y < 47 && y < jack.H; y++) for (int x = 0; x < jack.W; x++) j[x, y] = jack[x, y]; j = j.Trim().Twice(); a.Put(j, 58 - j.W / 2 + 2, 80 - j.H);
        Art fairy = Ramp(Demon(0x90).Trim(), 0x200000, 0x620000, 0xA42020, 0xE64141, 0xE68362), f = new Art(fairy.W, fairy.H); f.Put(fairy, 0, 0); 
        a.Put(f, 0, 91 - f.H); a.Put(f.Flip(), 116 - f.W, 91 - f.H); return a;
    }
    static Art Idols() {
        Art[] who = { Art.Load(V2 + "p0F.png"), Art.Load(V2 + "p156.png"), Art.Load(V + "pBC.png") }; int[] X = { 20, 50, 85 }, Y = { 18, 10, 24 };
        Pic p = new Pic("i", 120, 90, "000000 000020 002041 004162 202020 414141 626262 838383"); p.Space(1, 0, 0); p.Poly("202020", "3,10 110,2 118,90 6,90"); p.Poly("414141", "3,10 110,2 110,4 5,12"); p.Line("626262", 1, "3,10 110,2"); p.Poly("000020", "8,15 106,7.5 112,90 11,90"); p.Poly("002041", "13,19 101,12 107,90 15,90"); p.Oval("004162", 62, 48, 34, 34);
        p.Poly("000000", "106,7.5 88,9 92,18 97,16 99,28 104,26 108,38"); Art a = Art.Of(p.Done(false), new Rectangle(0, 0, 120, 90), false);
        for (int i = 0; i < 3; i++) { Art g = i == 1 ? Ramp(who[i], 0x002041, 0x4183A4, 0x62C5C5, 0xA4E6E6, 0xE6E6E6) : Ramp(who[i], 0x000041, 0x204183, 0x4183A4, 0x62A4C5, 0xA4E6E6); for (int y = 0; y < g.H; y++) { int at = Y[i] + y, s = at >= 36 && at < 39 ? 5 : at >= 52 && at < 56 ? -7 : at >= 66 && at < 68 ? 9 : 0; if (at % 6 == 5) continue; for (int x = 0; x < g.W; x++) if (g[x, y] >= 0 && y < g.H - 1 && a[X[i] + x + s, at] != 0) a[X[i] + x + s, at] = g[x, y]; } }
        for (int x = 14; x < 40; x++) a[x, 37] = 0x62C5C5; for (int x = 78; x < 106; x++) a[x, 54] = 0xA4E6E6;
        Pic q = new Pic("r", 120, 90, "000000 202020 414141 626262 838383"); q.Space(1, 0, 0); q.Blob("202020", "-4,96 0,77 16,72 34,76 54,71 76,74 96,69 110,67 124,74 126,96"); Rubble(q, 2, 118, 83, 10, "000000", "414141", "838383", 34); q.Box("202020", 0, 88, 120, 2); a.Put(Art.Of(q.Done(false), new Rectangle(0, 0, 120, 90), false), 0, 0);
        string[] fo = { "XXX.XXX.XXX.XXX.X.X.XXX.XXX", "X...X.X.X.X..X..X.X.X.X.X.X", "XX..X.X.XX...X..X.X.X.X.XXX", "X...X.X.X.X..X..X.X.X.X.X.X", "X...XXX.X.X..X..XXX.X.X.X.X" }; for (int y = 0; y < 5; y++) for (int x = 0; x < fo[0].Length; x++) if (fo[y][x] == 'X') a[17 + x, 19 + y - x / 13] = 0xE6A420;
        return a;
    }
    static Art Mural2() {   // a figure of SMT II in the wall, in the way of the game's own man in stone
        Art stone = Art.Load(V2 + "pB3.png"), a = new Art(100, 84); int[] ry = new int[84]; Random r = new Random(3);
        for (int y = 0; y < 84; y++) for (int x = 0; x < 100; x++) { int sx = x % 64; if (sx > 31) sx = 63 - sx; int e = sx % 32; if (e > 3) e = e % 4; int c = stone[e, 2 + (y * 1 + x / 8 * 13) % 70]; a[x, y] = c < 0 ? 0x83A4A4 : c; }
        Pic p = new Pic("m", 100, 84, "010101 000041 203062 4162A4 A4C5E6 E6E6E6"); p.Space(1, 0, 0);   // hair and blade
        p.Blob("000041", "42,6 33,20 30,38 20,54 9,62 18,66 12,78 30,80 38,64 44,40"); p.Blob("000041", "58,6 67,20 69,36 78,52 91,64 82,68 88,80 70,80 62,64 56,40");
        foreach (string s in new[] { "42,10 35,28 27,48 12,63", "43,14 38,36 30,58 17,76", "44,18 41,42 36,62 29,78", "58,10 65,28 73,48 88,64", "57,14 62,36 70,56 84,77", "56,18 59,42 64,62 72,78" }) { p.Taper("203062", 6, 1.4f, s); p.Taper("4162A4", 2.4f, .8f, s); }
        p.Poly("A4C5E6", "69,41 78,33 98,4 95,18 81,36 73,45"); p.Poly("E6E6E6", "72,40 80,32 97,6 91,20 78,36"); Art o = Art.Of(p.Done(false), new Rectangle(0, 0, 100, 84), false);
        Art man = Art.Load(V2 + "p7D.png").Trim(); man = man.Map((c, x, y) => y >= man.H - 1 ? -1 : c);
        man = man.Map((c, x, y) => c == 0x006220 ? 0x202041 : c == 0x004120 || c == 0x002041 ? 0x000020 : c == 0x002000 || c == 0x002020 ? 0 : c);
        for (int y = 0; y < 26; y++) for (int x = 0; x < 6; x++) if (x < 10 - y / 2) man[x, y] = y > 14 ? man[x, y] : -1;   // his sword
        Art hero = new Art(100, 84); hero.Put(man, 50 - man.W / 2, 12); 
        for (int y = 8; y < 24; y++) for (int x = 40; x < 61; x++) { double dx = (x - 50) / 7.5, dy = (y - 17) / 8.6; if (dx * dx + dy * dy < 1 && y < 17 + Math.Abs(x - 50) / 2 && (y < 16 || Math.Abs(x - 50) > 4)) hero[x, y] = y < 11 || x == 46 ? 0x4162A4 : 0x203062; }   // his fringe
        for (int i = 0; i < 12; i++) { hero[62 + i, 41 - i / 6] = 0x202041; hero[62 + i, 42 - i / 6] = 0x000020; hero[62 + i, 43 - i / 6] = 0; }   // the arm that holds the blade
        o.Put(hero, 0, 0); int[] st = { 0x002020, 0x204141, 0x414141, 0x628383, 0x83A4A4, 0xA4C5C5, 0xC5E6E6 };
        for (int y = 0; y < 84; y++) for (int x = 0; x < 100; x++) { int c = o[x, y]; if (c < 0) continue; int l = Art.Lum(c), h = (x * 7 + y * 13 + (x * y) % 11) % 17; if (h == 0 || (h == 5 && (y / 9 + x / 13) % 3 == 0)) continue;   // flaked off
            bool blue = (c & 255) > (c >> 16) + 0x20 && c != 0x202041 && c != 0x000020 && c != 0xA4C5E6; a[x, y] = c == 0xE6E6E6 ? 0xC5E6E6 : c == 0xA4C5E6 ? 0x83C5C5 : blue ? (l < 20 ? 0x204162 : l < 60 ? 0x416283 : 0x6283A4) : st[Math.Min(6, l / 28)]; }
        int cx = 74; for (int y = 0; y < 60; y++) { cx += r.Next(3) - 1; a[cx, y] = 0x002020; if (y % 3 == 0) a[cx + 1, y] = 0x414141; } int cy = 60; for (int x = 0; x < 34; x++) { cy += r.Next(3) - 1; a[x, cy] = 0x002020; }
        for (int x = 0; x < 100; x++) { a[x, 0] = 0xA4C5C5; a[x, 83] = 0x414141; } for (int y = 0; y < 84; y++) { a[0, y] = 0xA4C5C5; a[99, y] = 0x414141; } return a;
    }
    static Art Sleeper() {   // SMT NINE: asleep in a shelter, awake in Idea Space
        Art b = Art.Load(V2 + "p14C.png").Trim(); b = b.Map((c, x, y) => x < 30 && y > 14 && (c == 0xE6E6E6 || c == 0xA4C5E6) ? (c == 0xE6E6E6 ? 0x628362 : 0x416241) : x < 30 && y > 14 && c == 0x8383A4 ? 0x204120 : c);
        Art a = new Art(b.W + 26, b.H); a.Put(b, 0, 0); int X = b.W + 2, Y = 6;   // and a screen of its own
        for (int y = 0; y < 24; y++) for (int x = 0; x < 24; x++) { bool e = x < 2 || y < 2 || x > 21 || y > 21; a[X + x, Y + y] = e ? (y < 1 || x < 1 ? 0xA4C5E6 : x > 22 || y > 22 ? 0x202041 : 0x626283) : y % 2 == 0 ? 0x002000 : 0x002020; }
        int[] sky = { 6, 9, 4, 12, 7, 14, 14, 5, 10, 8, 3, 7, 11, 11, 6, 4 }; for (int i = 0; i < 16; i++) for (int y = 0; y < sky[i]; y++) a[X + 4 + i, Y + 20 - y] = y == sky[i] - 1 ? 0x83E683 : (i + y) % 3 == 0 ? 0x41A441 : 0x006220;   // the city before the war
        for (int y = 0; y < b.H - 31; y++) for (int x = 0; x < 6; x++) a[X + 9 + x, Y + 24 + y] = x == 0 ? 0x626283 : x == 5 ? 0x000020 : 0x414162; for (int x = 0; x < 20; x++) { a[X + 2 + x, b.H - 2] = 0x202041; a[X + 1 + x, b.H - 1] = 0; } return a;
    }
}
