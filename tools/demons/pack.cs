// Cuts the portraits out of the pictures make.sh took and writes demons.bin: for each game 255 pictures of 80x92,
// each as 32 colours (RGB5A1) and one byte a pixel.
using System; using System.Collections.Generic; using System.Drawing; using System.IO;
class Pack { static int Main(string[] a) { int bad = 0, blank = 0; using (var o = new BinaryWriter(File.Create(a[1]))) for (int g = 1; g < 3; g++) for (int d = 0; d < 255; d++) {
  int x0 = g == 1 ? 152 : 40, y0 = g == 1 ? 11 : 111, h = g == 1 ? 92 : 88; var pal = new List<int>(); var px = new int[80 * 92];
  using (var b = new Bitmap(string.Format("{0}/{1}_{2:X2}.png", a[0], g, d))) for (int y = 0; y < h; y++) for (int x = 0; x < 80; x++) {
    Color c = b.GetPixel(x0 + x, y0 + y); int v = c.R >> 3 << 11 | c.G >> 3 << 6 | c.B >> 3 << 1 | 1, i = pal.IndexOf(v); if (i < 0) { i = pal.Count; pal.Add(v); } px[(y + (92 - h) / 2) * 80 + x] = i; }
  if (h < 92) for (int y = 0; y < 92; y++) if (y < 2 || y >= 90) for (int x = 0; x < 80; x++) px[y * 80 + x] = px[2 * 80];
  if (pal.Count > 32) { Console.WriteLine("game {0} demon {1:X2}: {2} colours", g, d, pal.Count); bad++; } if (pal.Count < 5) { Console.WriteLine("game {0} demon {1:X2}: only {2} colours", g, d, pal.Count); blank++; }
  for (int i = 0; i < 32; i++) o.Write((ushort)(i < pal.Count ? pal[i] : 1)); for (int i = 0; i < px.Length; i++) o.Write((byte)px[i]); }
  Console.WriteLine("too many colours {0}, nearly empty {1}", bad, blank); return bad; } }
