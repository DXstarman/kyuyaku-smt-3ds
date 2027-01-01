// A small AVI writer (JPEG pictures and plain sound), for previews. tools/title/film.ps1 turns the result into an MP4.
using System; using System.Collections.Generic; using System.Drawing; using System.Drawing.Drawing2D; using System.Drawing.Imaging; using System.IO; using System.Linq;
static class Film {
    static void C(BinaryWriter o, string s) { o.Write(s.ToCharArray()); }
    static byte[] Jpg(Pic p) { using (var big = new Bitmap(p.W * 3, p.H * 3, PixelFormat.Format24bppRgb)) using (var g = Graphics.FromImage(big)) using (var b = p.Bmp()) using (var m = new MemoryStream()) { g.InterpolationMode = InterpolationMode.NearestNeighbor; g.PixelOffsetMode = PixelOffsetMode.Half; g.DrawImage(b, 0, 0, big.Width, big.Height); var q = new EncoderParameters(1); q.Param[0] = new EncoderParameter(Encoder.Quality, 93L); big.Save(m, ImageCodecInfo.GetImageEncoders().First(e => e.MimeType == "image/jpeg"), q); return m.ToArray(); } }
    public static void Write(string file, string wav, int count, double quiet, Func<int, Pic> scene) {   // 30 pictures a second, every second frame
        var pics = Enumerable.Range(0, count).AsParallel().AsOrdered().Select(i => Jpg(scene(i))).ToArray(); var snd = File.ReadAllBytes(wav); int pad = (int)(quiet * 32000) * 4; var w = new byte[snd.Length + pad]; Array.Copy(snd, 0, w, pad, snd.Length); Array.Clear(w, pad, 44); int at = 44, W = 1200, H = 720;
        using (var o = new BinaryWriter(File.Create(file))) {
            C(o, "RIFF"); o.Write(0); C(o, "AVI LIST"); long hl = o.BaseStream.Position; o.Write(0); C(o, "hdrlavih"); o.Write(56);
            foreach (int v in new[] { 33333, 8000000, 0, 0x110, count, 0, 2, 1 << 20, W, H, 0, 0, 0, 0 }) o.Write(v);
            C(o, "LIST"); o.Write(4 + 8 + 56 + 8 + 40); C(o, "strlstrh"); o.Write(56); C(o, "vidsMJPG"); foreach (int v in new[] { 0, 0, 0, 1, 30, 0, count, 1 << 20, -1, 0, 0, W | H << 16 }) o.Write(v);
            C(o, "strf"); o.Write(40); o.Write(40); o.Write(W); o.Write(H); o.Write((short)1); o.Write((short)24); C(o, "MJPG"); o.Write(W * H * 3); o.Write(0); o.Write(0); o.Write(0); o.Write(0);
            C(o, "LIST"); o.Write(4 + 8 + 56 + 8 + 16); C(o, "strlstrh"); o.Write(56); C(o, "auds"); foreach (int v in new[] { 0, 0, 0, 0, 4, 128000, 0, (w.Length - 44) / 4, 1 << 17, -1, 4, 0, 0 }) o.Write(v);
            C(o, "strf"); o.Write(16); o.Write((short)1); o.Write((short)2); o.Write(32000); o.Write(128000); o.Write((short)4); o.Write((short)16);
            long e = o.BaseStream.Position; o.BaseStream.Position = hl; o.Write((int)(e - hl - 4)); o.BaseStream.Position = e;
            C(o, "LIST"); long ml = e + 4; o.Write(0); C(o, "movi"); var ix = new List<int[]>(); long bs = ml + 4;
            Action<string, byte[], int, int> put = (id, d, from, n) => { ix.Add(new[] { id == "00dc" ? 0 : 1, (int)(o.BaseStream.Position - bs), n }); C(o, id); o.Write(n); o.Write(d, from, n); if (n % 2 == 1) o.Write((byte)0); };
            for (int i = 0; i < count; i++) { int to = 44 + (int)((long)(i + 1) * 32000 / 30) * 4; int n = Math.Min(to, w.Length) - at; if (n > 0) { put("01wb", w, at, n); at += n; } put("00dc", pics[i], 0, pics[i].Length); }
            e = o.BaseStream.Position; o.BaseStream.Position = ml; o.Write((int)(e - ml - 4)); o.BaseStream.Position = e;
            C(o, "idx1"); o.Write(ix.Count * 16); foreach (var x in ix) { C(o, x[0] == 0 ? "00dc" : "01wb"); o.Write(16); o.Write(x[1]); o.Write(x[2]); }
            e = o.BaseStream.Position; o.BaseStream.Position = 4; o.Write((int)(e - 8)); } }
}
