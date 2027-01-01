// The HOME Menu banner (256x128), its sound and the icon (48x48), made from the owner's own ROMs.
// usage: draw colour.png folder [final.png title.wav]   colour.png: game 1's insignia, from the lab's "mode7". final.png and title.wav come from
// tools/title; without them the title is plain lettering and the banner is silent.
using System; using System.Drawing; using System.Drawing.Drawing2D; using System.Drawing.Imaging; using System.Drawing.Text; using System.IO;
static class Banner {
    static Bitmap New(int w, int h) { return new Bitmap(w, h, PixelFormat.Format32bppArgb); }
    static Bitmap Cut(Bitmap b, Rectangle r) { var o = New(r.Width, r.Height); for (int y = 0; y < r.Height; y++) for (int x = 0; x < r.Width; x++) o.SetPixel(x, y, b.GetPixel(r.X + x, r.Y + y)); return o; }
    static Graphics On(Bitmap b) { var g = Graphics.FromImage(b); g.InterpolationMode = InterpolationMode.HighQualityBicubic; g.PixelOffsetMode = PixelOffsetMode.Half; g.SmoothingMode = SmoothingMode.AntiAlias; g.TextRenderingHint = TextRenderingHint.AntiAliasGridFit; return g; }
    static Bitmap Shade(Bitmap b, float f) {
        var o = New(b.Width, b.Height);
        for (int y = 0; y < b.Height; y++) for (int x = 0; x < b.Width; x++) { var c = b.GetPixel(x, y); o.SetPixel(x, y, Color.FromArgb(c.A, Math.Min(255, (int)(c.R * f)), Math.Min(255, (int)(c.G * f)), Math.Min(255, (int)(c.B * f)))); }
        return o;
    }
    // The letters of one colour of the title screen (twice its size in the picture), cut to what is there.
    static Bitmap Letters(Bitmap big, int x0, int y0, int w, int h, bool red, ref int bottom) {
        var o = New(w, h); int a = w, b = h, c = -1, d = -1;
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            var p = big.GetPixel(2 * (x0 + x), 2 * (y0 + y));
            if (red ? p.R > 120 && p.G < 70 && p.B < 80 : p.R > 170 && p.G > 170 && p.B < 110) { o.SetPixel(x, y, p); a = Math.Min(a, x); b = Math.Min(b, y); c = Math.Max(c, x); d = Math.Max(d, y); }
        }
        if (c < 0) return null;
        bottom = y0 + d + 1; return Cut(o, Rectangle.FromLTRB(a, b, c + 1, d + 1));
    }
    static Bitmap Edge(Bitmap b) {   // two pixels of black around the letters
        var o = New(b.Width + 4, b.Height + 4);
        for (int y = 0; y < o.Height; y++) for (int x = 0; x < o.Width; x++) {
            bool near = false; for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) { int u = x - 2 + i, v = y - 2 + j; if (i * i + j * j <= 5 && u >= 0 && v >= 0 && u < b.Width && v < b.Height && b.GetPixel(u, v).A > 0) near = true; }
            if (near) o.SetPixel(x, y, Color.Black);
        }
        for (int y = 0; y < b.Height; y++) for (int x = 0; x < b.Width; x++) { var c = b.GetPixel(x, y); if (c.A > 0) o.SetPixel(x + 2, y + 2, c); }
        return o;
    }
    static void Beam(Graphics g, int x0, int y0, int x1, int y1, float w) {
        for (int i = 6; i > 0; i--) using (var p = new Pen(Color.FromArgb(38, 20, 90 + 10 * (6 - i), 220), w * i / 3)) g.DrawLine(p, x0, y0, x1, y1);
        using (var p = new Pen(Color.FromArgb(200, 120, 190, 255), w / 5)) g.DrawLine(p, x0, y0, x1, y1);
    }
    static void Plain(Graphics g, string s, float size, float y, Color c) {
        using (var path = new GraphicsPath()) using (var f = new FontFamily("Georgia")) using (var centre = new StringFormat { Alignment = StringAlignment.Center }) using (var pen = new Pen(Color.Black, 4) { LineJoin = LineJoin.Round }) using (var b = new SolidBrush(c)) {
            path.AddString(s, f, (int)FontStyle.Bold, size, new PointF(128, y), centre); g.DrawPath(pen, path); g.FillPath(b, path);
        }
    }
    static void Sound(string title, string to) {   // 2.9 s of the title's sound from the frame where the beam fires, faded out
        const int N = 92800; var s = new short[N * 2];
        if (title != null) {
            var raw = File.ReadAllBytes(title); int from = 44 + (int)(1822 * 533.2) * 4;
            if (raw.Length >= from + N * 4) Buffer.BlockCopy(raw, from, s, 0, N * 4);
        }
        double top = 14000; var v = new double[N * 2];
        for (int i = 0; i < N; i++) for (int k = 0; k < 2; k++) { double f = i < 320 ? i / 320.0 : 1; int left = N - i; if (left < 38400) f *= Math.Pow(left / 38400.0, 1.5); v[2 * i + k] = s[2 * i + k] * f; top = Math.Max(top, Math.Abs(v[2 * i + k])); }
        using (var w = new BinaryWriter(File.Create(to))) {
            w.Write(0x46464952); w.Write(36 + N * 4); w.Write(0x45564157); w.Write(0x20746D66); w.Write(16); w.Write((short)1); w.Write((short)2); w.Write(32000); w.Write(128000); w.Write((short)4); w.Write((short)16); w.Write(0x61746164); w.Write(N * 4);
            foreach (var d in v) w.Write((short)(d * 14000 / top));
        }
    }
    static void Main(string[] a) {
        string d = a[1] + "/"; var seal = Cut(new Bitmap(a[0]), new Rectangle(62, 30, 132, 132));
        for (int y = 0; y < 132; y++) for (int x = 0; x < 132; x++) { var c = seal.GetPixel(x, y); if (c.A == 0 || c.R > 250 && c.G > 250 && c.B > 250) seal.SetPixel(x, y, Color.Transparent); }
        var o = New(256, 128); using (var g = On(o)) {
            g.Clear(Color.Black); Beam(g, 18, 140, 238, -12, 5); g.FillEllipse(Brushes.Black, 64, 0, 128, 128); g.DrawImage(Shade(seal, .8f), 64, 0, 128, 128);
            Bitmap title = null, sub = null; int at = 0;
            if (a.Length > 2) using (var big = new Bitmap(a[2])) { title = Letters(big, 0, 40, 400, 105, true, ref at); if (title != null) sub = Letters(big, 90, at, 240, 24, false, ref at); }
            if (title != null && sub != null) { title = Edge(title); sub = Edge(sub); int h = title.Height * 250 / title.Width; g.DrawImage(title, 3, 62 - h / 2, 250, h); g.DrawImage(sub, 38, 66 + h / 2 - 4, 180, sub.Height * 180 / sub.Width); }
            else { Plain(g, "KYUYAKU", 22, 34, Color.FromArgb(200, 20, 40)); Plain(g, "SHIN MEGAMI TENSEI", 19, 62, Color.FromArgb(200, 20, 40)); }
        }
        o.Save(d + "banner.png");
        var icon = New(48, 48); using (var g = On(icon)) { g.Clear(Color.Black); g.DrawImage(Shade(seal, 1.5f), 1, 1, 46, 46); }
        icon.Save(d + "icon.png"); Sound(a.Length > 3 ? a[3] : null, d + "banner.wav"); Console.WriteLine("drawn");
    }
}
