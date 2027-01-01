// Takes the demons that only the GBA version of game 2 has out of the owner's own GBA ROM and writes gba.bin: pieces of data with
// the place where they go in the image of game 2 (free space only), in the formats of the Super Famicom game.
// usage: pack game2.gba game2.sfc gba.bin preview.png id=Name=motion ...      ids are the GBA game's, 16A-17B
// GBA: stats $19CB75 + id*$60 (class at -1; one byte more than game 2's 32-byte row, at 26). Pictures $72C774 + id*28: flags, palette,
// layout, up to four pictures (Huffman, then LZ77; 128 tiles, 32 in a row). Layout + 4 -> steps of 8 bytes -> pointer -> count and sprites.
// Image: $260000 "GBA1", then 32 bytes per demon from $260010 (number $135 + id - $16A): 1, class, name, colours, tiles, bank, motion, script.
// then, for the Repair Garage: memory chips needed, two demons that must not be with the player, the demon that must be known from game 1.
using System; using System.IO; using System.Collections.Generic; using System.Drawing;
static class Pack {
    static byte[] g; static BinaryWriter o; static int W(int p) { return BitConverter.ToInt32(g, p) & 0x1FFFFFF; } static int H(int p) { return g[p] | g[p + 1] << 8; }
    static byte[] Huf(int p) {
        int bits = g[p] & 15, n = g[p+1] | g[p+2] << 8 | g[p+3] << 16, tree = p + 5, d = p + 4 + (g[p+4] + 1) * 2, k = 0, half = 0, node = tree, left = 0; uint w = 0; var r = new byte[n];
        while (k < n) {
            if (left == 0) { w = BitConverter.ToUInt32(g, d); d += 4; left = 32; }
            int b = (int)(w >> 31), v = g[node], nx = (node & ~1) + (v & 63) * 2 + 2 + b; w <<= 1; left--;
            if ((v & (b == 0 ? 128 : 64)) == 0) { node = nx; continue; }
            if (bits == 8) r[k++] = g[nx]; else { if (half == 0) r[k] = g[nx]; else r[k++] |= (byte)(g[nx] << 4); half ^= 1; }
            node = tree;
        }
        return r;
    }
    static byte[] Lz(byte[] s) {
        int n = s[1] | s[2] << 8 | s[3] << 16, k = 0, p = 4; var r = new byte[n];
        while (k < n) { int f = s[p++]; for (int b = 0; b < 8 && k < n; b++, f <<= 1) if ((f & 128) == 0) r[k++] = s[p++]; else { int c = s[p] << 8 | s[p+1], l = (c >> 12) + 3, d = (c & 4095) + 1; p += 2; while (l-- > 0 && k < n) { r[k] = r[k - d]; k++; } } }
        return r;
    }
    static int[] SW = { 8,16,32,64, 16,32,32,64, 8,8,16,32 }, SH = { 8,16,32,64, 8,8,16,32, 16,32,32,64 };
    // The standing picture on a field of 128 x 128, its middle at 64 and the ground at 112; colour numbers
    static byte[] Picture(int rec) {
        var f = new byte[128 * 128]; byte[] t = Huf(W(rec + 12)); if (t[0] == 0x10) t = Lz(t); int list = W(W(W(W(rec + 8) + 4))), n = H(list);
        for (int k = n - 1; k >= 0; k--) {
            int e = list + 2 + k * 6, a0 = H(e), a1 = H(e + 2), a2 = H(e + 4), s = (a0 >> 14) * 4 + (a1 >> 14), y0 = (sbyte)(a0 & 255), x0 = ((a1 & 511) ^ 256) - 256, w = SW[s], h = SH[s];
            for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
                int sx = (a1 & 0x1000) != 0 ? w - 1 - x : x, sy = (a1 & 0x2000) != 0 ? h - 1 - y : y, at = ((a2 & 1023) + sy / 8 * 32 + sx / 8) * 32 + (sy & 7) * 4 + (sx & 7) / 2, v = at < t.Length ? t[at] >> (sx & 1) * 4 & 15 : 0;
                if (v != 0) f[(112 + y0 + y) * 128 + 64 + x0 + x] = (byte)v;
            }
        }
        return f;
    }
    static void Put(int at, byte[] d) { o.Write(at); o.Write(d.Length); o.Write(d); }
    static bool Any(byte[] f, int x, int y) { for (int j = Math.Max(0, y); j < Math.Min(128, y + 16); j++) for (int i = Math.Max(0, x); i < Math.Min(128, x + 16); i++) if (f[j * 128 + i] != 0) return true; return false; }
    static int Main(string[] a) {
        g = File.ReadAllBytes(a[0]); byte[] s = File.ReadAllBytes(a[1]); int layAt = 0, num = a.Length - 4; var bm = new Bitmap(num * 128, 128); Graphics.FromImage(bm).Clear(Color.DimGray);
        if (System.Text.Encoding.ASCII.GetString(g, 0xA0, 12).Trim('\0', ' ').Length == 0 || s.Length != 0x280000) { Console.WriteLine("wrong ROMs"); return 1; }
        foreach (int[] z in new int[][]{ new int[]{ 0xCFBF2, 18 * 32 }, new int[]{ 0x37B00, 0x46E }, new int[]{ 0x260000, 0x18000 } }) for (int i = 0; i < z[1]; i++) if (s[z[0] + i] != 0) { Console.WriteLine("place in use: {0:X}", z[0] + i); return 1; }
        using (o = new BinaryWriter(File.Create(a[2]))) {
            o.Write(System.Text.Encoding.ASCII.GetBytes("TWG1")); Put(0x260000, System.Text.Encoding.ASCII.GetBytes("GBA1"));
            for (int q = 0; q < num; q++) {
                string[] c = a[q + 4].Split('='); int id = Convert.ToInt32(c[0], 16), k = id - 0x16A, st = 0x19CB75 + id * 0x60, rec = 0x72C774 + id * 28;
                var row = new byte[32]; for (int i = 0; i < 32; i++) row[i] = g[st + (i < 26 ? i : i + 1)]; Put(0xCFBF2 + k * 32, row);
                var nm = new byte[c[1].Length + 1]; for (int i = 0; i < c[1].Length; i++) { char ch = c[1][i]; nm[i] = (byte)(ch >= 'A' && ch <= 'Z' ? ch - 'A' + 0x0B : ch >= 'a' && ch <= 'z' ? ch - 'a' + 0x25 : ch == ' ' ? 0x51 : 0x49); } nm[c[1].Length] = 0xFF; if (nm.Length > 16) return 1; Put(0x260300 + k * 16, nm);
                var pal = new byte[32]; Array.Copy(g, W(rec + 4), pal, 0, 32); Put(0x260500 + k * 32, pal);
                byte[] f = Picture(rec); for (int i = 0; i < f.Length; i++) if (f[i] != 0) { int e = H(W(rec + 4) + f[i] * 2); bm.SetPixel(q * 128 + i % 128, i / 128, Color.FromArgb((e & 31) * 255 / 31, (e >> 5 & 31) * 255 / 31, (e >> 10 & 31) * 255 / 31)); }
                // cut into the fewest pieces of 16 x 16
                int best = 99, bx = 0, by = 0; for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) { int n = 0; for (int j = -y; j < 128; j += 16) for (int i = -x; i < 128; i += 16) if (Any(f, i, j)) n++; if (n < best) { best = n; bx = -x; by = -y; } }
                int x0 = 999, x1 = 0, y0 = 999, y1 = 0; for (int j = by; j < 128; j += 16) for (int i = bx; i < 128; i += 16) if (Any(f, i, j)) { x0 = Math.Min(x0, i); x1 = Math.Max(x1, i); y0 = Math.Min(y0, j); y1 = Math.Max(y1, j); }
                if (best > 32) { Console.WriteLine("{0:X}: too many pieces", id); return 1; }
                int ox = x0 - 64 + 32, oy = y0 - 112 + 80; var tiles = new byte[4096]; var lay = new List<byte>(); int piece = 0, skip = 0;   // the game counts from the left edge of a field 64 wide, 80 above the ground
                lay.Add((byte)((ox < 0 ? 1 : 0) | (oy < 0 ? 2 : 0))); lay.Add((byte)((x1 - x0) / 16)); lay.Add((byte)((y1 - y0) / 16)); lay.Add((byte)ox); lay.Add((byte)oy);
                for (int j = y0; j <= y1; j += 16) for (int i = x0; i <= x1; i += 16) {
                    if (!Any(f, i, j)) { skip++; continue; }
                    if (skip > 0) { lay.Add(0); lay.Add((byte)(skip * 2)); skip = 0; }
                    int tile = piece / 8 * 32 + piece % 8 * 2; piece++; lay.Add((byte)(0x80 + tile)); lay.Add(0x30);
                    for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) { int X = i + x, Y = j + y, v = X < 0 || Y < 0 || X > 127 || Y > 127 ? 0 : f[Y * 128 + X], at = (tile + (y >> 3) * 16 + (x >> 3)) * 32 + (y & 7) * 2; for (int b = 0; b < 4; b++) if ((v >> b & 1) != 0) tiles[at + (b >> 1) * 16 + (b & 1)] |= (byte)(128 >> (x & 7)); }
                }
                if (skip > 0) { lay.Add(0); lay.Add((byte)(skip * 2)); }
                int tb = k < 16 ? 0x4D + k / 8 : 0x4C, ta = k < 16 ? 0x8000 + k % 8 * 0x1000 : 0xA000 + (k - 16) * 0x1000, script = 0xFB00 + k * 8, v0 = 0x7000 + layAt;
                Put((tb << 15) + (ta & 0x7FFF), tiles); Put(0x37B90 + layAt, lay.ToArray()); layAt += lay.Count; Put(0x37B00 + k * 8, new byte[]{ (byte)v0, (byte)(v0 >> 8), 0, 0, 0, 0, 0, 0 });
                int na = 0x8300 + k * 16, pa = 0x8500 + k * 32; int pr = 0x4F3754 + k * 12; Func<int, int> same = v => v < 0x16A ? v : v - 0x16A + 0x135; if (H(pr + 2) != id) return 1;
                var e2 = new byte[24]; int[] w = { 1 | g[st - 1] << 8, na, pa, ta, tb, int.Parse(c[2]), script, H(pr), same(H(pr + 4)), same(H(pr + 6)), H(pr + 8) }; for (int i = 0; i < 11; i++) { e2[i * 2] = (byte)w[i]; e2[i * 2 + 1] = (byte)(w[i] >> 8); } Put(0x260010 + k * 32, e2);
                Console.WriteLine("{0:X} -> {1:X} {2}, level {3}, class {4}, {5} pieces, offset {6},{7}", id, 0x135 + k, c[1], row[0], g[st - 1], piece, ox, oy);
            }
            o.Write(-1);
        }
        if (layAt > 0x3DE) { Console.WriteLine("no room for the lists of pieces"); return 1; } bm.Save(a[3]); return 0;
    }
}
