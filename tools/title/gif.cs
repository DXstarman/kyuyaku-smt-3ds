// A small animated GIF writer: one shared palette, whole frames, for previews.
using System; using System.Collections.Generic; using System.IO; using System.Linq;
class Gif {
    BinaryWriter o; int w, h, z; Dictionary<int, byte> map = new Dictionary<int, byte>(); int[] pal;
    static int Q(int c) { return c & 0xF8F8F8; }
    public Gif(string f, IEnumerable<Pic> sample, int zoom) {
        var n = new Dictionary<int, int>(); foreach (var p in sample) { w = p.W; h = p.H; foreach (int c in p.P) { int k; n.TryGetValue(Q(c), out k); n[Q(c)] = k + 1; } }
        pal = n.OrderByDescending(q => q.Value).Take(256).Select(q => q.Key).ToArray(); z = zoom; o = new BinaryWriter(File.Create(f));
        o.Write("GIF89a".ToCharArray()); o.Write((ushort)(w * z)); o.Write((ushort)(h * z)); o.Write((byte)0xF7); o.Write((ushort)0);
        for (int i = 0; i < 256; i++) { int c = i < pal.Length ? pal[i] : 0; o.Write((byte)(c >> 16)); o.Write((byte)(c >> 8)); o.Write((byte)c); }
        o.Write(new byte[] { 0x21, 0xFF, 11 }); o.Write("NETSCAPE2.0".ToCharArray()); o.Write(new byte[] { 3, 1, 0, 0, 0 }); }
    byte Near(int c) { byte b; c = Q(c); if (map.TryGetValue(c, out b)) return b; int best = int.MaxValue; for (int i = 0; i < pal.Length; i++) { int r = (pal[i] >> 16 & 255) - (c >> 16 & 255), g = (pal[i] >> 8 & 255) - (c >> 8 & 255), l = (pal[i] & 255) - (c & 255), e = r * r + 2 * g * g + l * l; if (e < best) { best = e; b = (byte)i; } } return map[c] = b; }
    public void Add(Pic p, int delay) {
        o.Write(new byte[] { 0x21, 0xF9, 4, 4, (byte)delay, (byte)(delay >> 8), 0, 0, 0x2C, 0, 0, 0, 0 }); o.Write((ushort)(w * z)); o.Write((ushort)(h * z)); o.Write((byte)0); o.Write((byte)8);
        var by = new List<byte>(); int acc = 0, nb = 0, size = 9, next = 258; var d = new Dictionary<int, int>(); Action<int> put = c => { acc |= c << nb; nb += size; while (nb >= 8) { by.Add((byte)acc); acc >>= 8; nb -= 8; } };
        put(256); int cur = -1;
        for (int y = 0; y < h * z; y++) for (int x = 0; x < w * z; x++) { int k = Near(p.P[y / z * w + x / z]); if (cur < 0) { cur = k; continue; } int e; if (d.TryGetValue(cur << 8 | k, out e)) { cur = e; continue; }
            put(cur); if (next < 4096) { d[cur << 8 | k] = next; if (next == 1 << size && size < 12) size++; next++; } else { put(256); d.Clear(); size = 9; next = 258; } cur = k; }
        put(cur); put(257); if (nb > 0) by.Add((byte)acc);
        for (int i = 0; i < by.Count; i += 255) { int n = Math.Min(255, by.Count - i); o.Write((byte)n); o.Write(by.GetRange(i, n).ToArray()); } o.Write((byte)0); }
    public void End() { o.Write((byte)0x3B); o.Close(); }
}
