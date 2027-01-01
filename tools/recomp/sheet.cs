// sheet: tiles PNG screenshots into one image. usage: sheet dir out.png columns
using System; using System.Drawing; using System.IO;
static class Sheet { static void Main(string[] a) {
    string[] f = Directory.GetFiles(a[0], "*.png"); Array.Sort(f); int c = int.Parse(a[2]), r = (f.Length + c - 1) / c;
    Bitmap o = new Bitmap(c * 260, r * 240); Graphics g = Graphics.FromImage(o); g.Clear(Color.DimGray); Font t = new Font("Consolas", 8);
    for (int i = 0; i < f.Length; i++) using (Bitmap b = new Bitmap(f[i])) { g.DrawImage(b, i % c * 260 + 2, i / c * 240, 256, 224); g.DrawString(Path.GetFileNameWithoutExtension(f[i]), t, Brushes.White, i % c * 260 + 2, i / c * 240 + 225); }
    o.Save(a[1]); } }
