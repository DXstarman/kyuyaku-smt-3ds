// Pictures for Wild Wasteland, drawn anew (nothing is copied from another picture; official art was only looked at).
// Every shape is drawn eight times as large, averaged down to Super Famicom pixels, and brought to a palette of at most 15 colours.
// draw.exe outfolder screens...   writes one png for each picture, and mock-ups in the given screens
using System; using System.Collections.Generic; using System.Drawing; using System.Drawing.Drawing2D; using System.Drawing.Imaging; using System.Globalization;
class Pic {
    const int Z = 8; public int W, H; Bitmap big; public Graphics g; public Bitmap res; float k = 1, ox, oy; Color[] pal; public string name;
    public Pic(string n, int w, int h, string palette) {
        name = n; W = w; H = h; big = new Bitmap(w * Z, h * Z, PixelFormat.Format32bppArgb); g = Graphics.FromImage(big); g.SmoothingMode = SmoothingMode.AntiAlias; g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.AntiAlias;
        string[] p = palette.Split(' '); pal = new Color[p.Length]; for (int i = 0; i < p.Length; i++) pal[i] = C(p[i]); if (pal.Length > 15) throw new Exception(n + ": " + pal.Length + " colours"); Space(1, 0, 0);
    }
    public static Color C(string s) { int v = Convert.ToInt32(s.Substring(0, 6), 16), a = s.Length > 6 ? Convert.ToInt32(s.Substring(6), 16) : 255; return Color.FromArgb(a, v >> 16, v >> 8 & 255, v & 255); }
    public void Space(float scale, float x, float y) { k = scale; ox = x; oy = y; g.ResetTransform(); g.ScaleTransform(Z, Z); g.TranslateTransform(ox, oy); g.ScaleTransform(k, k); }
    public void Turn(float deg, float x, float y) { g.TranslateTransform(x, y); g.RotateTransform(deg); g.TranslateTransform(-x, -y); }
    public static PointF[] P(string s) { string[] a = s.Split(new[] { ' ', ',' }, StringSplitOptions.RemoveEmptyEntries); PointF[] r = new PointF[a.Length / 2]; for (int i = 0; i < r.Length; i++) r[i] = new PointF(F(a[2 * i]), F(a[2 * i + 1])); return r; }
    static float F(string s) { return float.Parse(s, CultureInfo.InvariantCulture); }
    public static Brush B(string c) { string[] a = c.Split('>'); if (a.Length == 1) return new SolidBrush(C(c)); string[] q = a[1].Split(':'); PointF[] p = P(q[1]); return new LinearGradientBrush(p[0], p[1], C(a[0]), C(q[0])) { WrapMode = WrapMode.TileFlipXY }; }   // "col>col:x,y x,y"
    public void Poly(string c, string pts) { g.FillPolygon(B(c), P(pts)); }
    public void Blob(string c, string pts) { g.FillClosedCurve(B(c), P(pts), FillMode.Winding, 0.45f); }
    public void Line(string c, float w, string pts) { using (Pen p = new Pen(C(c), w) { StartCap = LineCap.Round, EndCap = LineCap.Round, LineJoin = LineJoin.Round }) { PointF[] q = P(pts); if (q.Length == 2) g.DrawLine(p, q[0], q[1]); else g.DrawCurve(p, q, 0.5f); } }
    public void Edge(string c, float w, string pts) { using (Pen p = new Pen(C(c), w) { LineJoin = LineJoin.Round }) g.DrawPolygon(p, P(pts)); }
    public void Taper(string c, float w0, float w1, string pts) {   // a lock of hair: thick to thin along a curve
        PointF[] q = P(pts); GraphicsPath gp = new GraphicsPath(); gp.AddCurve(q, 0.5f); gp.Flatten(null, 0.05f); PointF[] f = gp.PathPoints; int n = f.Length; PointF[] o = new PointF[2 * n];
        for (int i = 0; i < n; i++) { PointF a = f[Math.Max(0, i - 1)], b = f[Math.Min(n - 1, i + 1)]; float dx = b.X - a.X, dy = b.Y - a.Y, l = (float)Math.Sqrt(dx * dx + dy * dy) + 1e-4f, w = (w0 + (w1 - w0) * i / (n - 1)) / 2; o[i] = new PointF(f[i].X - dy / l * w, f[i].Y + dx / l * w); o[2 * n - 1 - i] = new PointF(f[i].X + dy / l * w, f[i].Y - dx / l * w); }
        g.FillPolygon(B(c), o, FillMode.Winding);
    }
    public void Oval(string c, float x, float y, float rx, float ry) { g.FillEllipse(B(c), x - rx, y - ry, 2 * rx, 2 * ry); }
    public void Ring(string c, float w, float x, float y, float rx, float ry) { using (Pen p = new Pen(C(c), w)) g.DrawEllipse(p, x - rx, y - ry, 2 * rx, 2 * ry); }
    public void Box(string c, float x, float y, float w, float h) { g.FillRectangle(B(c), x, y, w, h); }
    public void Text(string c, string font, float size, float x, float y, string s, float wide = 1, string edge = null, float ew = 0) {
        GraphicsPath gp = new GraphicsPath(); gp.AddString(s, new FontFamily(font), (int)FontStyle.Bold, size, new PointF(0, 0), StringFormat.GenericTypographic); Matrix m = new Matrix(wide, 0, 0, 1, x, y); gp.Transform(m);
        if (edge != null) using (Pen p = new Pen(C(edge), ew) { LineJoin = LineJoin.Round }) g.DrawPath(p, gp); g.FillPath(B(c), gp);
    }
    public void Clear(string pts) { g.CompositingMode = CompositingMode.SourceCopy; g.FillPolygon(Brushes.Transparent, P(pts)); g.CompositingMode = CompositingMode.SourceOver; }
    public Bitmap Big { get { return big; } }
    public Bitmap Done(bool outline, string line = null) {
        res = new Bitmap(W, H, PixelFormat.Format32bppArgb); bool[,] on = new bool[W, H];
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
            double r = 0, gr = 0, b = 0, al = 0; for (int j = 0; j < Z; j++) for (int i = 0; i < Z; i++) { Color c = big.GetPixel(x * Z + i, y * Z + j); al += c.A; r += c.R * c.A; gr += c.G * c.A; b += c.B * c.A; }
            if (al < 255 * Z * Z * 0.5) continue; on[x, y] = true; res.SetPixel(x, y, Near(r / al, gr / al, b / al));
        }
        if (outline) { Color o = line == null ? pal[0] : C(line); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (!on[x, y] && (On(on, x - 1, y) || On(on, x + 1, y) || On(on, x, y - 1) || On(on, x, y + 1))) res.SetPixel(x, y, o); }
        return res;
    }
    bool On(bool[,] a, int x, int y) { return x >= 0 && y >= 0 && x < W && y < H && a[x, y]; }
    Color Near(double r, double g2, double b) { Color best = pal[0]; double d = 1e9; foreach (Color c in pal) { double rm = (r + c.R) / 2, dr = r - c.R, dg = g2 - c.G, db = b - c.B, e = (2 + rm / 256) * dr * dr + 4 * dg * dg + (2 + (255 - rm) / 256) * db * db; if (e < d) { d = e; best = c; } } return best; }
}
static partial class Draw {
    static Random rnd = new Random(7);
    static void Rubble(Pic p, float x0, float x1, float y, float h, string dark, string mid, string light, int n) {   // broken stones along the bottom
        for (int i = 0; i < n; i++) { float t = (float)rnd.NextDouble(), x = x0 + (x1 - x0) * t, s = h * (0.35f + 0.65f * (float)rnd.NextDouble()) * (1 - 0.5f * Math.Abs(2 * t - 1)), yy = y - s * 0.4f * (float)rnd.NextDouble();
            string a = Pt(x - s, yy + s * .5f) + Pt(x - s * .7f, yy - s * .3f) + Pt(x - s * .1f, yy - s * .6f) + Pt(x + s * .7f, yy - s * .25f) + Pt(x + s, yy + s * .5f); p.Poly(mid, a); p.Poly(light, Pt(x - s * .7f, yy - s * .3f) + Pt(x - s * .1f, yy - s * .6f) + Pt(x + s * .7f, yy - s * .25f) + Pt(x, yy)); p.Poly(dark, Pt(x + s * .7f, yy - s * .25f) + Pt(x + s, yy + s * .5f) + Pt(x + s * .1f, yy + s * .5f) + Pt(x, yy)); }
    }
    static string Pt(float x, float y) { return x.ToString(CultureInfo.InvariantCulture) + "," + y.ToString(CultureInfo.InvariantCulture) + " "; }
    static void Specks(Pic p, string c, int n, float x0, float y0, float x1, float y1, float s) { for (int i = 0; i < n; i++) { float x = x0 + (x1 - x0) * (float)rnd.NextDouble(), y = y0 + (y1 - y0) * (float)rnd.NextDouble(), a = s * (0.5f + (float)rnd.NextDouble()); p.Oval(c, x, y, a, a * .7f); } }

    static Pic Cat() {   // sits upright, tail up at its side, green eyes
        Pic p = new Pic("cat", 38, 48, "08080C 14141A 202028 2E2E38 40404C 585866 0C4A2C 189050 38D078 B8FFC8 8C8C98 50383C"); p.Space(0.138f, 5, 1.2f);
        p.Taper("202028", 17, 12, "62,292 30,275 20,245 34,205 32,172 6,152"); p.Taper("40404C", 5, 3, "24,262 16,240 29,205 27,174 8,154");
        p.Blob("202028", "92,92 74,140 50,190 40,240 52,288 90,306 140,308 172,290 180,235 178,175 170,120 160,92");      // body
        p.Blob("2E2E38", "96,110 82,150 82,200 100,240 128,244 150,200 156,150 150,112");                                   // chest
        p.Blob("40404C", "100,120 92,150 96,185 110,170 112,140"); p.Blob("14141A", "46,250 62,215 88,215 98,250 90,300 56,290"); p.Line("40404C", 5, "50,240 64,216 86,214");
        p.Blob("2E2E38", "92,200 88,250 92,300 86,318 100,326 116,320 116,250 118,205"); p.Blob("2E2E38", "124,205 126,260 130,305 128,322 144,328 158,320 156,250 152,200"); // front legs
        p.Line("08080C", 5, "121,215 122,262 124,312"); p.Line("585866", 5, "97,216 95,258 98,304"); p.Line("585866", 5, "132,216 134,262 138,306"); p.Blob("40404C", "84,312 92,304 112,308 114,322 98,327"); p.Blob("40404C", "128,316 138,308 156,310 160,322 144,329");
        p.Poly("202028", "78,0 106,34 90,62 80,46"); p.Poly("202028", "182,2 150,34 164,62 178,46"); p.Poly("50383C", "84,14 100,36 90,50"); p.Poly("50383C", "177,15 157,37 169,50");  // ears
        p.Blob("202028", "88,40 78,66 90,96 118,116 140,116 166,94 176,64 164,38 128,28"); p.Blob("2E2E38", "100,40 92,58 108,62 128,52 148,62 164,56 154,38 128,32"); p.Line("40404C", 4, "104,38 128,31 152,38");
        p.Blob("2E2E38", "112,86 128,78 144,86 142,104 128,110 114,104"); p.Oval("8C8C98", 128, 88, 6, 4); p.Line("08080C", 3, "116,100 128,97 140,100");
        p.Blob("189050", "90,68 102,58 117,72 104,80"); p.Blob("189050", "166,68 154,58 139,72 152,80"); p.Blob("38D078", "94,69 103,61 115,72 104,77"); p.Blob("38D078", "162,69 153,61 141,72 152,77");
        p.Box("08080C", 102, 61, 5, 17); p.Box("08080C", 149, 61, 5, 17); p.Oval("B8FFC8", 98, 66, 4, 4); p.Oval("B8FFC8", 145, 68, 4, 4);
        p.Done(false); return p;
    }
    static Pic Leblanc() {   // a cafe's hanging board and its striped awning, eaten by rust
        Pic p = new Pic("leblanc", 112, 86, "0C0806 24140E 3E2214 60341C 8A4C24 B86E34 D89C5C 1E3A2C 34604A 6E9478 C8C0A0 F0E8CC 8C8468 505048"); p.Space(1, 0, 0); p.Turn(-5, 56, 40); p.Poly("24140E", "15,2 19,2 21,92 16,92"); p.Poly("505048", "16,2 17.6,2 19,92 17,92"); p.Poly("24140E", "93,2 97,2 96,92 91,92"); p.Poly("505048", "94,2 95.6,2 94,92 92,92");
        p.Poly("505048", "9,8 103,8 104,11 9,11"); // the rail
        for (int i = 0; i < 9; i++) { float x = 10 + i * 10.3f; bool torn = i == 6; string c = i % 2 == 0 ? "34604A" : "C8C0A0", d = i % 2 == 0 ? "1E3A2C" : "8C8468"; float b = torn ? 17 : 25 - (i == 5 ? 3 : 0); p.Box(c, x, 11, 10.4f, b - 11); p.Oval(c, x + 5.2f, b, 5.2f, 3.6f); p.Box(d, x + 8, 11, 2.4f, b - 11); p.Box(d, x, 11, 10.4f, 2.4f); }
        p.Line("3E2214", 1.4f, "24,26 24,36"); p.Line("3E2214", 1.4f, "88,24 88,36");
        p.Poly("24140E", "11,35 101,35 102,69 86,71 82,68 12,70"); p.Poly("60341C>3E2214:0,35 0,70", "14,38 98,38 99,66 87,68 82,65 15,67"); p.Edge("B86E34", 1, "16,40 96,40 97,64 17,65");
        p.Text("F0E8CC", "Georgia", 16, 19, 46.5f, "Leblanc", 0.86f, "24140E", 1.6f); p.Text("D89C5C", "Georgia", 9, 20, 38.8f, "Cafe", 1.05f);
        p.Blob("F0E8CC", "82,47 93,47 91.6,54 88.6,56.5 86,56.5 83,54"); p.Ring("F0E8CC", 1.4f, 93.4f, 50.5f, 2, 2.2f); p.Line("C8C0A0", 1.2f, "80,58.4 95,58.4"); p.Oval("3E2214", 87.5f, 47.6f, 4.4f, 1.1f); p.Line("8C8468", 1, "85.5,45 86.8,43 85.6,41.4"); p.Line("8C8468", 1, "89.5,45 90.8,43 89.6,41.4");
        p.Blob("8A4C24", "30,60 36,57 40,63 38,67 32,67"); p.Blob("8A4C24", "68,38 78,38 76,44 71,43"); p.Blob("B86E34", "70,38 76,38 74,41"); p.Blob("8A4C24", "14,52 19,50 20,60 15,63"); p.Line("8A4C24", 1.6f, "34,64 34,69"); p.Line("60341C", 1.4f, "72,42 73,52"); p.Blob("B86E34", "53,60 58,59 58,64 54,64"); p.Blob("8A4C24", "43,12 50,11 50,19 45,18"); p.Blob("60341C", "76,12 83,11 82,16");
        Specks(p, "8A4C24", 16, 16, 40, 97, 66, 1); Specks(p, "24140E", 8, 16, 40, 97, 66, .9f);
        p.Space(1, 0, 0); p.Blob("24140E", "0,90 6,79 22,75 40,79 60,77 84,78 98,74 108,80 112,92"); Rubble(p, 6, 106, 82, 8, "24140E", "505048", "8C8468", 26); p.Box("24140E", 0, 84.4f, 112, 2);
        p.Done(true); return p;
    }
    static Pic Burger() {   // the mascot: a burger with a face, a ringed plate round it like a planet, sunk into the ground
        Pic p = new Pic("burger", 100, 84, "100806 341A10 5C2C14 90481C C87024 EC9C38 FFD070 FFF0C0 8C2018 D0402C 4C6428 88A03C 484440 7C766C B0A898"); p.Space(1, 0, 0); p.Turn(-13, 50, 60);
        p.Line("90481C", 2.4f, "50,18 47,10 51,4"); p.Poly("FFD070", "51,-3 53,2 58,2.4 54,6 55.4,11 51,8 46.6,11 48,6 44,2.4 49,2"); p.Poly("EC9C38", "51,8 55.4,11 54,6 58,2.4 53,2");
        p.Oval("341A10", 50, 58, 44, 13); p.Oval("8C2018", 50, 56, 44, 12.5f); p.Oval("D0402C", 50, 54.6f, 43, 11.4f); p.Oval("8C2018", 50, 55, 34, 8.6f);        // the ring, its front half comes later
        foreach (float x in new float[] { 12, 21, 79, 88 }) p.Poly("FFD070", Pt(x, 51) + Pt(x + 1.4f, 54) + Pt(x + 4.4f, 54) + Pt(x + 2, 56) + Pt(x + 3, 59) + Pt(x, 57) + Pt(x - 3, 59) + Pt(x - 2, 56) + Pt(x - 4.4f, 54) + Pt(x - 1.4f, 54));
        p.Blob("90481C", "23,58 27,68 50,72 73,68 77,58 50,60"); p.Blob("C87024", "24,57 30,65 50,68 60,66 52,60");                        // lower bun
        p.Blob("5C2C14", "20,53 24,59 50,63 76,59 80,53 50,50"); p.Blob("341A10", "24,57 50,61 76,57 74,60 50,63.5 26,60");
        p.Blob("88A03C", "17,50 22,55 28,52 34,57 41,53 48,58 55,53 62,57 68,52 75,56 83,50 50,44"); p.Line("4C6428", 1.4f, "20,54 27,53 34,57 41,54 48,58 55,54 62,57 69,53 76,56");
        p.Blob("C87024>EC9C38:0,50 0,18", "19,49 18,36 27,22 50,16 73,22 82,36 81,49 50,53"); p.Blob("EC9C38", "21,46 21,35 30,23 50,18 66,21 60,38 50,48"); p.Blob("FFD070", "26,35 32,25 46,20 50,22 38,28 31,37"); p.Blob("90481C", "81,47 82,36 76,26 77,38 70,47 50,52");
        p.g.SetClip(new RectangleF(-10, 57, 120, 20)); p.Oval("341A10", 50, 58.6f, 44, 13.4f); p.Oval("8C2018", 50, 57.6f, 43.4f, 12.8f); p.Oval("D0402C", 50, 55.8f, 43, 12.2f); p.Oval("5C2C14", 50, 54, 33, 8); p.g.ResetClip();
        foreach (float x in new float[] { 30, 50, 70 }) { float y = 55.8f + 10.2f * (float)Math.Sqrt(1 - (x - 50) * (x - 50) / 1849); p.Poly("FFD070", Pt(x, y - 3) + Pt(x + 1.2f, y - .8f) + Pt(x + 3.8f, y - .6f) + Pt(x + 1.8f, y + .8f) + Pt(x + 2.4f, y + 3) + Pt(x, y + 1.6f) + Pt(x - 2.4f, y + 3) + Pt(x - 1.8f, y + .8f) + Pt(x - 3.8f, y - .6f) + Pt(x - 1.2f, y - .8f)); }
        foreach (float s in new float[] { 0, 21 }) { p.Oval("100806", 40 + s, 36, 4.6f, 5.6f); if (s == 0) p.Oval("B0A898", 40, 36, 1.8f, 2.2f); }
        p.Line("100806", 1.8f, "40,44 45,47.5 51,48.5 57,47.5 62,44"); p.Line("5C2C14", 1.4f, "39,43 37,48 38,53");
        p.Line("341A10", 1, "60,17 62,22 59,26 64,29"); p.Line("341A10", 1, "62,22 67,24"); p.Line("341A10", 1, "24,30 28,34 26,39"); p.Poly("341A10", "70,20 76,24 74,30 69,26");  // cracks and a hole
        p.Space(1, 0, 0); p.Blob("484440", "0,84 4,74 18,70 32,73 48,67 66,70 82,66 96,74 100,86 50,92"); Rubble(p, 4, 96, 79, 9, "341A10", "7C766C", "B0A898", 26); p.Box("484440", 0, 82, 100, 2);
        Specks(p, "484440", 10, 28, 24, 78, 48, .8f);
        p.Done(true); return p;
    }
    static Pic Junes() {   // a shop's sign on its slatted panel, half sunk in sludge
        Pic p = new Pic("junes", 128, 80, "0A0A0C 26262C 505058 86868C B8B8B4 E4E0D4 2C2050 743468 B84C80 E890A8 F0D880 1C3010 3C6418 70A820 C0F050"); p.Space(1, 0, 0); p.Turn(9, 64, 60);
        p.Poly("26262C", "8,8 118,8 118,90 8,90"); p.Poly("B8B8B4", "10,10 116,10 116,90 10,90"); for (int i = 0; i < 20; i++) { p.Box("86868C", 10, 12 + i * 4, 106, 1.3f); p.Box("E4E0D4", 10, 10 + i * 4, 106, 1); }
        p.Poly("26262C", "116,8 104,9 108,16 111,15 112,24 118,26"); p.Line("505058", 1.6f, "24,8 22,1 28,-1"); p.Oval("505058", 29, 0, 3, 2); p.Line("505058", 1.6f, "74,8 72,1 78,-1"); p.Oval("505058", 79, 0, 3, 2);
        string gr = "2C2050>E890A8:0,54 0,14"; string f = "Georgia";
        float[] x = { 13, 33, 54, 75, 92 }, y = { 9, 15, 15, 15, 15 }, z = { 47, 36, 36, 36, 36 }; string t = "JUNES"; for (int i = 0; i < 5; i++) p.Text(gr, f, z[i], x[i], y[i], t[i].ToString(), i == 0 ? 0.95f : 0.72f, "0A0A0C", 2.6f);
        for (int i = 0; i < 5; i++) p.Text("B84C80>E890A8:0,46 0,16", f, z[i], x[i], y[i], t[i].ToString(), i == 0 ? 0.95f : 0.72f);
        for (int i = 0; i < 5; i++) { p.g.SetClip(new RectangleF(0, 38, 128, 60)); p.Text("743468", f, z[i], x[i], y[i], t[i].ToString(), i == 0 ? 0.95f : 0.72f); p.g.ResetClip(); }
        p.Poly("F0D880", "111,34 113,40 119,40.6 114.4,44.4 116,50 111,47 106,50 107.6,44.4 103,40.6 109,40");
        p.Line("505058", 1.2f, "40,12 44,22 41,30"); p.Blob("505058", "88,10 96,11 95,16 90,15"); Specks(p, "505058", 14, 12, 12, 114, 50, .9f);
        p.Space(1, 0, 0); p.Blob("1C3010", "-4,90 -2,58 12,54 28,57 44,53 62,58 80,60 98,64 114,62 132,68 132,92"); p.Blob("3C6418", "-4,92 -2,61 12,57 28,60 44,56 62,61 80,63 98,67 114,65 132,71 132,94");
        p.Line("70A820", 2, "4,64 16,61 30,64"); p.Line("70A820", 2, "38,63 48,60 62,65"); p.Line("70A820", 1.8f, "78,68 92,71 104,70"); p.Line("70A820", 2, "14,72 34,70 50,74"); p.Line("70A820", 1.6f, "64,75 84,74 100,77"); p.Line("C0F050", 1, "8,63 16,61.6 22,62.6"); p.Line("C0F050", 1, "42,61.6 48,60.4 54,62");
        float[] bx = { 26, 58, 88, 110, 70, 8 }, by = { 67, 69, 66, 73, 63, 75 }, br = { 3.4f, 2.6f, 3.2f, 3, 1.8f, 2.4f }; for (int i = 0; i < 6; i++) { p.Oval("1C3010", bx[i], by[i], br[i] + .9f, br[i] + .7f); p.Oval("70A820", bx[i], by[i], br[i], br[i]); p.Oval("C0F050", bx[i] - 1, by[i] - 1, 1, 1); }
        p.Done(true); return p;
    }
    static Pic Shrine() {   // red and black, as on the Virtual Boy; only the lantern is orange
        Pic p = new Pic("shrine", 124, 96, "0A0004 2C0008 58000C 900010 D01018 FF4838 4C2408 A84808 E87810 FFA828 FFE070 203C20 3C7038 E8E8D8 282848"); p.Space(1, 0, 0);
        p.Poly("2C0008", "14,30 110,30 116,96 8,96"); for (int i = 0; i < 6; i++) p.Line("58000C", 1, Pt(18 + i * 17.6f, 32) + Pt(14 + i * 19.2f, 78));  // hall
        p.Poly("900010", "4,12 12,7 112,7 120,12 116,18 8,18"); p.Poly("D01018", "2,9 12,4 112,4 122,9 118,12 112,8 12,8 6,12"); p.Line("FF4838", 1, "12,4.5 112,4.5"); p.Box("900010", 13, 24, 98, 5); p.Box("D01018", 13, 24, 98, 1.6f);   // gate
        foreach (float x in new float[] { 17, 99 }) { p.Box("900010", x, 18, 8, 72); p.Box("D01018", x + 1, 18, 2.4f, 72); p.Box("58000C", x + 6, 18, 2, 72); p.Box("2C0008", x - 1, 86, 10, 6); }
        p.Poly("58000C", "27,96 33,76 91,76 97,96"); p.Poly("900010", "31,80 33,75 91,75 93,80"); p.Line("D01018", 1, "33,75.5 91,75.5"); p.Box("900010", 29, 87, 66, 1.4f);     // altar
        // the lantern: cloak, pumpkin head, tall hat bent at its tip
        p.Blob("282848", "36,64 44,52 62,50 80,52 88,64 80,72 70,68 62,76 54,68 44,72"); p.Line("0A0004", 1.2f, "50,56 46,69"); p.Line("0A0004", 1.2f, "74,56 78,69");
        p.Blob("A84808", "37,46 42,33 62,29 82,33 87,46 80,59 62,63 44,59"); p.Blob("E87810", "39,46 44,34 62,31 78,34 82,45 74,56 60,60 46,56"); p.Blob("FFA828", "43,43 48,35 58,33 56,44 48,51"); p.Line("A84808", 1.2f, "62,31 64,45 62,61"); p.Line("A84808", 1.2f, "51,33 46,45 51,58"); p.Line("A84808", 1.2f, "73,33 78,45 73,58");
        p.Poly("4C2408", "45,42 57,46 55,50 48,49"); p.Poly("4C2408", "79,42 67,46 69,50 76,49"); p.Poly("FFE070", "47,44 56,47 54.4,49 49,48"); p.Poly("FFE070", "77,44 68,47 69.6,49 75,48");
        p.Poly("4C2408", "44,51 50,53.4 53,52 57,54.6 62,53 67,54.6 71,52 74,53.4 80,51 75,58 68,60.6 62,59 56,60.6 49,58"); p.Poly("FFE070", "47,53 50,55 53,53.8 57,56.2 62,54.8 67,56.2 71,53.8 74,55 77,53 73,57 68,59 62,57.4 56,59 51,57");
        p.Blob("203C20", "28,39 46,33 62,32 78,33 97,37 84,42 62,38 42,42"); p.Blob("3C7038", "30,38 46,34 62,33 76,34 60,36 42,40"); p.Poly("203C20", "44,35 52,18 58,2 62,8 74,20 81,35 62,33"); p.Poly("3C7038", "47,34 54,19 58.6,5 60,16 60,33"); p.Poly("E8E8D8", "46,34 49.6,26 60,28 74,24 79.6,33 62,34");  // hat with its pale band
        p.g.TranslateTransform(-3, -5); p.Blob("E8E8D8", "39,62 44,60 47,63 45,67 40,67"); p.Box("E8E8D8", 36, 67, 12, 2); p.Box("4C2408", 37, 69, 10, 9); p.Blob("E87810", "42,69.6 45.6,75 42,78 38.6,75"); p.Blob("FFE070", "42,72 44,76 42,77.6 40.2,76"); p.Box("E8E8D8", 36, 78, 12, 2); p.g.TranslateTransform(3, 5);   // his lamp
        foreach (float x in new float[] { 70, 80 }) { p.Box("E8E8D8", x, 69, 2.4f, 6); p.Oval("FFE070", x + 1.2f, 66.8f, 1.3f, 2.2f); }
        float[] fx = { 16, 36, 88, 108 }; for (int i = 0; i < 4; i++) { float x = fx[i], s = i < 2 ? 1 : -1, y = i % 3 == 0 ? 82 : 86;   // fairies on their knees, seen from behind
            p.Blob("D01018", Pt(x - s * 2, y) + Pt(x - s * 11, y - 10) + Pt(x - s * 10, y - 2) + Pt(x - s * 4, y + 3)); p.Blob("FF4838", Pt(x - s * 3, y - 1) + Pt(x - s * 9.4f, y - 8) + Pt(x - s * 8, y - 3)); p.Blob("D01018", Pt(x - s * 2, y + 3) + Pt(x - s * 9, y + 7) + Pt(x - s * 5, y + 9));
            p.Blob("0A0004", Pt(x - 3.6f, y - 3) + Pt(x + 3.6f, y - 3) + Pt(x + 5.6f, y + 11) + Pt(x - 5.6f, y + 11)); p.Blob("900010", Pt(x - 2.4f, y - 2) + Pt(x + 2.4f, y - 2) + Pt(x + 4.4f, y + 10) + Pt(x - 4.4f, y + 10)); p.Oval("0A0004", x + s, y - 5.4f, 4.2f, 4.2f); p.Oval("FF4838", x + s, y - 5.4f, 3.2f, 3.2f); p.Line("D01018", 1.4f, Pt(x + s * 2, y + 1) + Pt(x + s * 6, y - 3)); }
        p.Done(true); return p;
    }
    static Pic Idol() {   // a billboard that still projects an idol: torn into strips that no longer line up
        Pic p = new Pic("idol", 128, 92, "08080C 20242C 40464E 747A80 0C2C48 145078 2090B0 60D8E8 D8FFFF 0C2830 1C5458 E8A8A0 FFE060 F060A0 5C3440"); p.Space(1, 0, 0);
        p.Turn(-7, 64, 60); p.Poly("20242C", "8,6 120,6 120,100 8,100"); p.Poly("40464E", "8,6 120,6 120,8 10,8 10,100 8,100"); p.Box("747A80", 8, 6, 112, 1); p.Poly("0C2C48>145078:0,10 0,80", "13,11 115,11 115,100 13,100"); p.g.SetClip(new RectangleF(13, 11, 102, 90)); p.Oval("145078", 66, 44, 42, 40); p.Oval("2090B0", 66, 44, 33, 33); p.Oval("60D8E8", 66, 44, 27, 28); p.g.ResetClip(); GraphicsState up = p.g.Save(); p.g.TranslateTransform(12, 6); p.g.ScaleTransform(0.82f, 0.78f);
        // long dark teal hair with clips, bracelets, a hand held out
        p.Blob("0C2830", "48,18 62,12 78,17 88,34 90,56 94,84 82,92 44,92 36,78 40,54 40,34"); p.Taper("1C5458", 7, 3, "45,30 41,56 42,86"); p.Taper("1C5458", 7, 3, "84,30 88,58 89,86"); p.Line("0C2830", 1, "44,34 40,60 41,86"); p.Line("0C2830", 1, "86,34 90,60 90,86");
        p.Poly("E8A8A0", "58,52 71,52 72,64 57,64"); p.Blob("F060A0", "42,72 52,64 64,68 78,64 88,72 92,94 38,94"); p.Blob("0C2830", "56,60 64,62 73,60 73,64 64,66 56,64"); p.Poly("D8FFFF", "60,68 68,68 64,78");
        p.Blob("E8A8A0", "50,36 52,26 64,22 77,26 79,36 76,48 64,56 53,48"); p.Blob("0C2830", "46,38 48,22 64,15 80,21 83,38 77,30 70,26 71,33 62,26 58,33 54,29 50,37"); p.Blob("1C5458", "50,24 62,16 76,20 74,23 62,20 53,27"); p.Line("60D8E8", 1, "55,20.6 63,17.6 72,19.4"); p.Line("D8FFFF", 1.2f, "71,25 77,29"); p.Line("D8FFFF", 1.2f, "72,28.5 77.6,32");
        p.Oval("08080C", 57.4f, 39, 3, 3.4f); p.Oval("08080C", 71.4f, 39, 3, 3.4f); p.Oval("60D8E8", 57.4f, 40.2f, 1.7f, 1.9f); p.Oval("60D8E8", 71.4f, 40.2f, 1.7f, 1.9f); p.Oval("D8FFFF", 56.4f, 37.8f, .9f, 1); p.Oval("D8FFFF", 70.4f, 37.8f, .9f, 1); p.Line("5C3440", 1.2f, "60.8,49 64.4,50.6 68,49"); p.Oval("F060A0", 54, 45, 1.8f, 1); p.Oval("F060A0", 75, 45, 1.8f, 1);
        p.Taper("E8A8A0", 7, 5, "86,80 96,72 101,62"); p.Blob("E8A8A0", "98,62 97,54 101,51 105,53 106,60 102,64"); p.Ring("FFE060", 1.6f, 97, 69, 5, 3); p.Ring("FFE060", 1.6f, 94, 73, 5, 3);
        p.g.Restore(up); p.Text("FFE060", "Arial", 9, 17, 14, "FORTUNA", 0.85f, "0C2C48", 1.4f); p.Poly("F060A0", "20,34 22,38 26,38.6 23,41.4 24,45.6 20,43.4 16,45.6 17,41.4 14,38.6 18,38");
        // the strips
        Bitmap c = (Bitmap)p.Big.Clone(); p.g.ResetTransform(); p.g.CompositingMode = CompositingMode.SourceCopy; int[] ys = { 30, 45, 57, 66 }, hs = { 2, 3, 3, 3 }, ds = { 6, -7, 10, -8 };
        for (int i = 0; i < 4; i++) { Rectangle s = new Rectangle(17 * 8, ys[i] * 8, 94 * 8, hs[i] * 8); p.g.SetClip(new Rectangle(17 * 8, ys[i] * 8, 94 * 8, hs[i] * 8)); p.g.DrawImage(c, new Rectangle(s.X + ds[i] * 8, s.Y, s.Width, s.Height), s, GraphicsUnit.Pixel); p.g.ResetClip(); }
        p.g.CompositingMode = CompositingMode.SourceOver; for (int y = 12; y < 84; y += 4) using (Brush b = new SolidBrush(Color.FromArgb(46, 12, 44, 72))) p.g.FillRectangle(b, 14 * 8, y * 8, 100 * 8, 8);
        p.Space(1, 0, 0); p.Box("60D8E8", 18, 48, 20, 1); p.Box("D8FFFF", 90, 58, 20, 1); p.Turn(-7, 64, 60);
        p.Poly("08080C", "115,11 98,11 101,20 106,18 107,30 112,28 115,38"); p.Line("60D8E8", 1, "100,20 106,18 107,30"); p.Line("747A80", 1, "20,100 26,76 22,66 30,58");
        p.Space(1, 0, 0); p.Blob("20242C", "-4,96 0,78 16,74 34,78 54,73 76,76 96,70 114,68 130,74 132,98"); Rubble(p, 2, 126, 85, 11, "20242C", "40464E", "747A80", 30); p.Box("20242C", 0, 90, 128, 2);
        p.Done(true); return p;
    }
    static Pic Mural() {   // a wall painting, faint and flaking: blue hair, black and white armour, a blade of light growing out of the hand
        Pic p = new Pic("mural", 126, 82, "14161C 24282C 383E40 505856 6C746E 8C9488 B4B8A4 D8DCC4 20284C 303C78 4860A8 7C94C4 A8D0D8 B09048 80583C"); p.Space(1, 0, 0);
        p.Box("505856", 0, 0, 126, 82); for (int r = 0; r < 6; r++) for (int i = -1; i < 7; i++) { float x = i * 22 + (r % 2) * 11, y = r * 14; string c = rnd.Next(3) == 0 ? "6C746E" : "505856"; p.Box(c, x + 1, y + 1, 20.6f, 12.6f); p.Line("383E40", 1, Pt(x, y) + Pt(x + 22, y)); p.Line("383E40", 1, Pt(x, y) + Pt(x, y + 14)); }
        p.Oval("8C9488", 60, 30, 27, 27); p.Oval("6C746E", 60, 30, 23.4f, 23.4f); p.Ring("B09048", 1.2f, 60, 30, 25.2f, 25.2f); for (int i = 0; i < 16; i++) { double a = i * Math.PI / 8; p.Line("B09048", 1.2f, Pt(60 + 29 * (float)Math.Cos(a), 30 + 29 * (float)Math.Sin(a)) + Pt(60 + 33 * (float)Math.Cos(a), 30 + 33 * (float)Math.Sin(a))); }
        // hair: long and heavy, falling to both sides behind the shoulders and out in the wind
        p.Blob("20284C", "49,12 40,26 34,42 22,58 10,66 20,70 12,82 34,86 46,70 50,40"); p.Blob("20284C", "71,12 80,26 84,38 86,54 96,66 108,72 98,76 102,88 80,88 72,66 70,40");
        string[] h = { "48,16 40,34 28,54 12,66", "48,20 42,42 32,62 16,80", "49,24 45,48 40,68 30,84", "72,16 80,34 86,54 104,72", "72,20 79,44 86,64 98,82", "71,24 75,48 80,68 88,84" };
        foreach (string s in h) p.Taper("303C78", 8, 2, s); foreach (string s in h) p.Taper("4860A8", 3.4f, 1, s); p.Line("7C94C4", 1, "44,24 37,40 27,55"); p.Line("7C94C4", 1, "76,24 82,40 89,56");
        // body
        p.Poly("14161C", "50,38 71,38 75,44 70,58 73,84 48,84 52,58 46,44"); p.Line("383E40", 1.2f, "54,50 53,60"); p.Line("383E40", 1.2f, "67,50 68,60"); p.Ring("D8DCC4", 1.6f, 60.5f, 53, 3, 3); p.Line("D8DCC4", 1.6f, "60.5,56 58,64 63,72 62,82"); p.Line("7C94C4", 1.3f, "51,48 54,60 50,70 51,82"); p.Line("7C94C4", 1.3f, "70,48 67,60 71,70 70,82");
        // arms: one at the hip, one stretched out with the blade
        p.Taper("14161C", 8.4f, 6, "47,43 36,51 35,59"); p.Taper("14161C", 6, 5, "35,59 42,65 51,64"); p.Line("D8DCC4", 1.4f, "42,45 33,53 36,61 46,66"); p.Taper("14161C", 8.4f, 6, "74,43 84,47 93,43"); p.Line("D8DCC4", 1.4f, "77,43 85,48 93,45"); p.Blob("4860A8", "91,40 97,39 98,44 93,47");
        p.Poly("A8D0D8", "94,39 101,30 124,3 120,17 105,38 98,44"); p.Poly("D8DCC4", "97,38 104,30 122,6 117,17 103,35 98,41"); p.Line("7C94C4", 1, "98,42 107,37 121,17");
        // the collar, pointed at the shoulders
        p.Poly("B4B8A4", "56,32 65,32 66,40 60.5,43 55,40"); p.Poly("20284C", "38,38 50,36 55,37 60.5,42 66,37 71,36 83,38 78,46 69,45 60.5,51 52,45 43,46"); p.Line("7C94C4", 1.3f, "40,39.4 52,40 60.5,47 69,40 81,39.4");
        // head: a fringe of blue, ears of white metal, golden eyes
        p.Blob("303C78", "47,26 47,12 54,5 61,3.4 68,5 74,12 74,26 70,32 51,32"); p.Poly("D8DCC4", "51.4,17 69.6,17 69.4,27 65.6,33 60.5,36.6 55.4,33 51.6,27"); p.Poly("B4B8A4", "69.6,17 69.4,27 65.6,33 60.5,36.6 64,30 66,24");
        p.Poly("303C78", "50,8 71,8 71.4,21 69,16 67.4,21 64.6,16 63,21.4 60,16 57.6,21.4 55.6,16 53,21 51.4,16 49.6,22"); p.Line("4860A8", 2, "52,12 57,7.6 63,7 69,11"); p.Line("7C94C4", 1.2f, "54,10.4 59,7.8 64,8.2");
        foreach (int s in new int[] { -1, 1 }) { float m = 60.5f; p.Poly("D8DCC4", Pt(m + s * 10, 18) + Pt(m + s * 13, 9) + Pt(m + s * 14, 22) + Pt(m + s * 11, 30)); p.Line("14161C", 1, Pt(m + s * 11.6f, 18) + Pt(m + s * 11.4f, 26)); p.Line("14161C", 1.3f, Pt(m + s * 7.4f, 22) + Pt(m + s * 2.2f, 23.6f)); p.Oval("B09048", m + s * 4.6f, 24.8f, 1.6f, 1.2f); }
        p.Line("8C9488", 1, "60.5,25 60,28.6"); p.Line("80583C", 1.1f, "58.4,31.6 62.8,31.6");
        using (Brush b = new SolidBrush(Color.FromArgb(56, 104, 114, 108))) p.g.FillRectangle(b, 0, 0, 126, 82);   // faded
        // age: flakes, cracks, a missing corner
        string[] fl = { "14,20 22,16 26,24 18,28", "82,54 92,52 94,62 84,64", "44,70 52,68 54,76 46,78", "104,48 112,44 114,54 106,56", "30,6 38,4 38,11 32,12", "74,24 79,22 80,29 75,30" }; foreach (string s in fl) { p.Blob("505856", s); }
        Specks(p, "6C746E", 60, 4, 4, 122, 78, 1); Specks(p, "505856", 50, 4, 4, 122, 78, 1.1f);
        string cr = "88,0 84,12 90,22 85,33 92,46"; p.Line("24282C", 1.2f, cr); p.Line("24282C", 1, "85,33 78,40 80,50"); p.Line("24282C", 1.2f, "0,58 12,56 20,64 32,60"); p.Line("24282C", 1, "20,64 18,74 24,82"); p.Poly("24282C", "126,58 116,64 118,72 106,76 104,82 126,82"); p.Poly("383E40", "126,62 119,66 121,74 110,78 108,82 126,82");
        p.Done(false); return p;
    }
    static void Main(string[] a) {
        string o = a[0] + "/"; var all = new List<KeyValuePair<string, Art>>(); Action<string, Art> add = (n, x) => all.Add(new KeyValuePair<string, Art>(n, x)); Func<Pic, double, double, int, Art> old = (p, s, g1, n) => Art.Of(p.res, new Rectangle(0, 0, p.W, p.H), false).Grim(s, g1, n);
        //                    jacket                        tie       plaid                                    hair                button
        add("karukozaka", Pair(new[] { 0x000041, 0x202083, 0x4141A4, 0x002062, 0x000041, 0x206262, 0x418383, 0xA4C5C5, 0x201000, 0x412000, 0xA48341, 0xE6E6E6 }, 47, false, 1));
        add("shujin", Pair(new[] { 0x000000, 0x202020, 0x414141, 0xA40000, 0x200000, 0x620000, 0x830000, 0x838383, 0x200000, 0x624120, 0xA48341, 0 }, 0, false, 1));
        add("gekkoukan", Pair(new[] { 0x000000, 0x202020, 0x414162, 0xC50000, 0x000000, 0x202020, 0x202020, 0x414141, 0x410000, 0x832000, 0x8383A4, 0x202020 }, 44, true, 0));
        add("cat", old(Cat(), 0.6, 1.0, 11)); add("nine", Sleeper()); add("leblanc", old(Leblanc(), 0.7, 0.86, 15)); add("burger", old(Burger(), 0.62, 0.74, 15)); add("junes", old(Junes(), 0.62, 0.8, 15));
        add("shrine", Shrine2()); add("idols", Idols()); add("mural", Nahobino());
        for (int i = 0; i < 8; i++) { Pic t = i < 4 ? Tv(i) : Screen(i - 4); add(t.name, Art.Of(t.res, new Rectangle(0, 0, t.W, t.H), false)); }
        using (var o2 = new System.IO.BinaryWriter(System.IO.File.Create(a[3]))) for (int gm = 2; gm > 0; gm--) {   // the order of if.bin: game 2 first
            var table = new System.IO.MemoryStream(); var body = new System.IO.MemoryStream(); var names = System.IO.File.ReadAllLines("tools/wild/art/order.txt"); int count = 0; foreach (string l in names) if (l.StartsWith(gm + " ")) count++;
            foreach (string l in names) if (l.StartsWith(gm + " ")) { Art s = null; string nm = l.Split(' ')[1]; foreach (var v in all) if (v.Key == nm) s = v.Value; var cs = new List<int>(); foreach (int c in s.P) if (c >= 0 && !cs.Contains(c)) cs.Add(c);
                int off = count * 8 + (int)body.Length, top = nm == "mural" ? 12 : nm.StartsWith("news") ? 14 : 107 - s.H; table.Write(new byte[] { (byte)off, (byte)(off >> 8), (byte)(off >> 16), (byte)s.W, (byte)s.H, (byte)(128 - s.W / 2), (byte)top, (byte)(cs.Count + 1) }, 0, 8); body.Write(new byte[2], 0, 2);
                foreach (int c in cs) { int v = (c >> 19 & 31) << 11 | (c >> 11 & 31) << 6 | (c >> 3 & 31) << 1 | 1; body.WriteByte((byte)v); body.WriteByte((byte)(v >> 8)); } foreach (int c in s.P) body.WriteByte((byte)(cs.IndexOf(c) + 1)); Console.WriteLine(nm + " " + s.W + "x" + s.H + " " + cs.Count + " colours"); }
            if (table.Length + body.Length > 0x10000) throw new Exception("too big: " + (table.Length + body.Length)); o2.Write(System.Text.Encoding.ASCII.GetBytes("TWG1")); o2.Write(gm == 2 ? 0x298000 : 0x21B000); o2.Write((int)(table.Length + body.Length)); o2.Write(table.ToArray()); o2.Write(body.ToArray()); o2.Write(-1); Console.WriteLine("game " + gm + ": " + (table.Length + body.Length)); }
        Bitmap sheet = new Bitmap(4 * 390, 5 * 366); Graphics g = Graphics.FromImage(sheet); g.Clear(Color.FromArgb(28, 28, 32)); g.InterpolationMode = InterpolationMode.NearestNeighbor; g.PixelOffsetMode = PixelOffsetMode.Half; int k = 0;
        foreach (var v in all) { bool one = k < 5 || k > 10; Art s = v.Value; s.Bmp().Save(o + v.Key + ".png"); Bitmap b = new Bitmap(a[one ? 1 : 2]), c = new Bitmap(256, 224, PixelFormat.Format32bppArgb); Graphics h = Graphics.FromImage(c); h.DrawImage(b, new Rectangle(0, 0, 256, 224)); h.SetClip(new Rectangle(15, 11, 226, 103)); h.DrawImage(s.Bmp(), new Rectangle(128 - s.W / 2, v.Key == "mural" ? 12 : v.Key.StartsWith("news") ? 14 : 107 - s.H, s.W, s.H)); h.ResetClip();
            if (!one) { h.DrawImage(b, new Rectangle(0, 0, 63, 33), new Rectangle(0, 0, 63, 33), GraphicsUnit.Pixel); h.DrawImage(b, new Rectangle(184, 0, 72, 32), new Rectangle(184, 0, 72, 32), GraphicsUnit.Pixel); }
            g.DrawImage(c, new Rectangle(k % 4 * 390, k / 4 * 366, 384, 180 * 2), new Rectangle(0, 0, 256, 240), GraphicsUnit.Pixel); k++; }
        sheet.Save(o + "sheet.png");
    }
}
