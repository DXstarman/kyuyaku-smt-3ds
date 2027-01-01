// Takes demons that only SMT if... has out of the owner's own copy and writes if.bin: pieces of data with the place where they go in
// the image of game 2 (free space, and 96 KB behind its end that only our own code reads). Same form as tools/gba/pack.cs.
// usage: pack if.sfc game2.sfc if.bin preview.png number:id=Name=like[=model] ...
//   number: which of ours it is, for ever (0 = demon 147); id: its number in SMT if...; like: a demon of game 2 of the same class; model: the one that
//   lends what points into tables only game 2 has (what it drops, money, what it hands down in a fusion); without it the one of its class nearest in level.
// if.bin holds two such lists of pieces, the first for game 2 and the second for game 1 (free space there, and tiles behind its end).
// Image: $278000 "IFD1", then 32 bytes per demon from $278010: 1, class, name, colours, tiles, bank, motion, script (see core/extra.inc).
using System; using System.IO; using System.Collections.Generic; using System.Drawing;
static class Pack {
    static BinaryWriter o; static byte[] s; const int ROOM = 24;
    static void Put(int at, byte[] d) { o.Write(at); o.Write(d.Length); o.Write(d); }
    static void Set2(byte[] d, int at, int v) { d[at] = (byte)v; d[at + 1] = (byte)(v >> 8); }
    // SMT if... skills below 48 in game 2's numbers. The third strength (-dyne) is unknown to game 2 and becomes its strongest.
    static int[] SK = { 0,1,1, 2,3,3, 4,5,5, 6,7,7, 8,9,9, 0xA,0xB,0xB, 0xC,0xD,0xD, 0xE,0xF,0xF, 0x11,0x11,0x12, 0x13,0x14,0x15,0x16,0x17,0x18, 0x19,0x1A,0x1A, 0x1B,0x1B,0x1C, 0x1D,0x1E,0x1F,
        0x21,0x22, 0x24,0x25,0x26,0x27, 0x28,0x29,0x2A, 0x2B,0x2C,0x2D, 0x2E,0x2F,0x30, 0x31,0x32,0x33,0x34,0x35,0xFF, 0x36,0x37,0x38, 0x39,0x3C,0x3D,0x3E,0x3F,0xFF };
    static List<string> Names(byte[] r, int p, int n, int step) { var l = new List<string>(); for (int i = 0; i < n * step; i++) { var b = new System.Text.StringBuilder(); for (; r[p] != 0xFF; p++) { int c = r[p]; if (c >= 11 && c <= 36) b.Append((char)(c + 86)); else if (c >= 37 && c <= 62) b.Append((char)(c + 60)); } p++; if (i % step == 0) l.Add(b.ToString()); } return l; }
    static int Nearest(byte[] a, byte[] r, int at, int n) { int best = 1 << 30, k = 0; for (int i = 0; i < n; i++) { int d = 0; for (int j = 0; j < a.Length; j++) d += Math.Abs(a[j] - r[at + i * a.Length + j]); if (d < best) { best = d; k = i; } } Off = best; return k; }
    static int Off;
    static int Level(byte[] r, int row, int kind) { int c = r[row * 8 + 0x1DD518 + (kind >> 1)]; return (kind & 1) == 0 ? c >> 4 : c & 15; }
    static bool Any(byte[] f, int x, int y) { for (int j = Math.Max(0, y); j < Math.Min(128, y + 16); j++) for (int i = Math.Max(0, x); i < Math.Min(128, x + 16); i++) if (f[j * 128 + i] != 0) return true; return false; }
    static bool Has(byte[] r, string name) {   // as a whole name in this image's lists, however it separates the words
        for (int p = 0; p + name.Length < r.Length; p++) { if (r[p + name.Length] != 0xFF || (p > 0 && r[p - 1] != 0xFF)) continue; int i = 0; for (; i < name.Length; i++) { char ch = name[i]; int v = r[p + i]; if (ch >= 'A' && ch <= 'Z' ? v != ch - 'A' + 11 : ch >= 'a' && ch <= 'z' ? v != ch - 'a' + 37 : v < 63) break; } if (i == name.Length) return true; } return false; }
    // ---- Game 1 ----
    static byte[] s1; static List<int> at1 = new List<int>(); static List<byte[]> put1 = new List<byte[]>(); static int layAt1;
    static void Put1(int at, byte[] d) { at1.Add(at); put1.Add(d); }
    // the class each of them has in game 1, by number: Yoma, Megami x 2, Avatar x 2, Holy, Femme, Divine, Jirae, Fairy, Fallen x 2, Femme, Wilder, Undead x 3, Tyrant x 2, Drake x 2, Haunt x 2
    static int[] CLASS1 = { 0xC, 1, 1, 8, 8, 9, 0xB, 5, 0x15, 0xE, 0xF, 0xF, 0xB, 0x1D, 0x21, 0x21, 0x21, 0x1A, 0x1A, 0x1B, 0x1B, 0x1F, 0x1F, 0x21, 0x21, 0x21, 0x21 };
    // Numbers 17-1A are the school zombies (school.cs), in game 1 only. Its lists were full: they lie behind the others and share the lists of pieces with Zombie Girl (F) and Zombie Boy (10).
    const int SCHOOL = 0x17; static int[] v1 = new int[SCHOOL];
    static int Name1(int k) { return k < SCHOOL ? 0x1F2400 + k * 16 : 0x1F2CA0 + (k - SCHOOL) * 24; }
    static int Pal1(int k) { return k < SCHOOL ? 0x1F2600 + k * 32 : 0x1F2D00 + (k - SCHOOL) * 32; }
    static int Stat1(int k) { return k < SCHOOL ? 0x1F2900 + k * 24 : 0x1F2D80 + (k - SCHOOL) * 24; }   // as demonAt in core/book.inc and statOne in core.inc
    // game 2's skills in game 1's numbers; FF: it has nothing like it
    static byte[] SK1 = { 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15, 0x10,0x12,0x13,0x19,0x1A,0x1B,0x1C,0x1D,0x1E,0x17,0x18,0x15,0x16,0x20,0x21,0x22, 0xFF,0xFF,0xFF,0xFF,0x23,0x24,0x25,0x26,0x27,0x28,0x29,0x2A,0x2B,0x2C,0x2D,0x2D,
        0x2E,0x2F,0x30,0x31,0x32,0x33,0x34,0x35,0x36,0x38,0x39,0x3A,0x3B,0x3C,0x3D,0xFF, 0x40,0x41,0x42,0x44,0x45,0x46,0x47,0x48,0x49,0x4A,0x43,0x4E,0x4F,0x50,0x53,0x4F, 0x50,0xFF,0xFF,0xFF,0x4B,0x4D,0x51,0xFF,0xFF,0x55,0x56,0xFF,0xFF,0x54,0x4C,0xFF,
        0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x57,0x58,0x59,0x5A,0x5B,0x5C,0x5D,0x5E, 0x5F,0x60,0x64,0x67,0xFF,0xFF,0x65,0xFF,0xFF,0xFF,0x5B,0x61,0x62,0x63,0x65,0x66, 0x68,0xFF,0x63,0x63,0x63,0x67,0x63,0x63,0x63,0xFF,0xFF,0xFF,0x67,0x67,0x65,0xFF, 0x67,0x4E,0xFF,0x57,0xFF,0xFF,0x43,0xFF,0x43,0xFF,0xFF,0xFF,0x55 };
    static List<string> Names1(int p, int n) { var l = new List<string>(); while (l.Count < n) { while (s1[p] == 0xFF) p++; var b = new System.Text.StringBuilder(); for (; s1[p] != 0xFF; p++) { int c = s1[p]; b.Append(c >= 11 && c <= 36 ? (char)(c + 54) : c >= 37 && c <= 62 ? (char)(c + 60) : '_'); } l.Add(b.ToString()); } return l; }
    static int Share(int c, bool one) { if (one ? c == 15 : c >= 14) return -100; if (c >= (one ? 13 : 12)) return -50; return c <= 8 ? c * 25 / 2 : c * 50 - 300; }    // as demonTakes in core/book.inc
    static int First1(int c) { return c == 0 ? 0 : s1[0x1E74C + c - 1]; }
    static void One(int k, string name, byte[] row, int[] want, List<int> sk, byte[] pal, byte[] tiles, List<byte> lay, int x0, int y0, int low, List<string> names) {
        int c = CLASS1[k], like = First1(c), gap = 999, lv = row[0]; var e = new byte[24]; int[] kind = { 0, 1, 2, 3, 4, 5, 6, 8, 9 };
        for (int i = First1(c); i < s1[0x1E74C + c]; i++) { int d = Math.Abs(s1[0x3CBFA + i * 24] - lv); if (d < gap) { gap = d; like = i; } }
        int m = 0x3CBFA + like * 24; Array.Copy(s1, m, e, 0, 24); Array.Copy(row, 0, e, 0, 12);
        // game 1's numbers grow otherwise: as strong as its own demons of that level
        double sum = 0, hp = 0; int n = 0; for (int i = 1; i < 0xFF; i++) { int p = 0x3CBFA + i * 24; if (Math.Abs(s1[p] - lv) > 5) continue; n++; hp += s1[p + 1] | s1[p + 2] << 8; for (int j = 5; j < 11; j++) sum += s1[p + j]; }
        double mine = 0; for (int j = 5; j < 11; j++) mine += row[j]; for (int j = 5; j < 11; j++) e[j] = (byte)Math.Max(1, Math.Min(40, Math.Round(row[j] * sum / n / mine)));
        int best = 1 << 30; for (int i = 0; i < 0x34; i++) { int d = 0; for (int j = 0; j < 9; j++) { int v = s1[0xDB7E + i * 8 + (kind[j] >> 1)]; v = Share((kind[j] & 1) == 0 ? v >> 4 : v & 15, true) - Share(want[j], false); d += v * v; } if (d < best) { best = d; e[13] = (byte)i; } }
        var mySk = new List<int>(); foreach (int v in sk) { int t = v < SK1.Length ? SK1[v] : 0xFF; if (t != 0xFF && !mySk.Contains(t)) mySk.Add(t); }
        for (int i = 0; i < mySk.Count && true; ) if (mySk[i] < 16 && mySk.Contains(mySk[i] | 1) && (mySk[i] & 1) == 0) mySk.RemoveAt(i); else i++;       // of two strengths the better one
        while (mySk.Count > 3) mySk.RemoveAt(1);
        for (int i = 0; i < 3; i++) if (mySk.Count > 0) e[16 + i] = (byte)(i < mySk.Count ? mySk[i] : 0xFF);
        e[22] = (byte)Math.Min(255, s1[m + 22] * lv / Math.Max(1, (int)s1[m])); Put1(Stat1(k), e);
        var nm = new byte[name.Length + 1]; for (int i = 0; i < name.Length; i++) { char ch = name[i]; nm[i] = (byte)(ch >= 'A' && ch <= 'Z' ? ch - 'A' + 0x0B : ch >= 'a' && ch <= 'z' ? ch - 'a' + 0x25 : ch == ' ' ? 0xCF : ch == '.' ? 0x9B : 0x5A); } nm[name.Length] = 0xFF; Put1(Name1(k), nm);
        Put1(Pal1(k), pal); Put1(0x200000 + k * 0x1000, tiles); var p2 = new byte[2]; Set2(p2, 0, 0x8000 | Name1(k) & 0x7FFF); Put1(0x1F2B80 + k * 2, p2);
        // the same pieces, but drawn from the middle of the screen (128, feet at 104) and in the colours of game 1's place for demons
        var l = lay.ToArray(); int ox = x0 + 64, oy = y0 + 104 - low; l[0] = (byte)(oy < 0 ? 2 : 0); l[3] = (byte)ox; l[4] = (byte)oy; for (int i = 5; i < l.Length; i += 2) if (l[i] != 0) l[i + 1] = 0x34;
        int like1 = k < SCHOOL ? k : 0xF + (k - SCHOOL & 1), v0 = v1[like1];
        if (k < SCHOOL) {
        Put1(0x1F8200 + layAt1, l); v0 = v1[k] = 0x7000 + layAt1; layAt1 += l.Length; if (layAt1 > 0x800) throw new Exception("no room for game 1's lists of pieces");
        Put1(0x37820 + k * 2, new byte[]{ (byte)(0x50 + k * 8), 0xF8 }); if (k * 8 + 0x50 > 0xFF) { Set2(p2 = new byte[2], 0, 0xF850 + k * 8); put1[put1.Count - 1] = p2; }
        Put1(0x37850 + k * 8, new byte[]{ (byte)v0, (byte)(v0 >> 8), 0, 0, 0, 0, 0, 0 });
        }
        var rec = new byte[8]; Set2(rec, 0, 0x7E00 + k); Set2(rec, 4, 0x3B60 + like1); Put1(0x1F2BC0 + k * 8, rec);
        var e1 = new byte[32]; Set2(e1, 0, 1 | c << 8); Set2(e1, 2, 0x8000 | Name1(k) & 0x7FFF); Set2(e1, 4, 0x8000 | Pal1(k) & 0x7FFF); Set2(e1, 6, 0x8000 + k % 8 * 0x1000); Set2(e1, 8, 0x40 + k / 8); Set2(e1, 12, v0); Put1(0x1F2010 + k * 32, e1);
        string said = ""; for (int i = 16; i < 19; i++) if (e[i] != 0xFF) said += " " + (e[i] >= 0x40 ? names[e[i] - 1] : names[e[i]]);
        Console.WriteLine("  game 1: class {0:X}, like {1:X}, stats x {2:F2}, HP {6} (others {3:F0}), resistances {4:X}, feet {7}, skills{5}", c, like, sum / n / mine, hp / n, e[13], said, row[1] | row[2] << 8, low);
    }
    static byte[] Tiles(byte[] f, int x0, int y0, int x1, int y1, byte[] seen) {   // as below, for the same pieces
        var tiles = new byte[4096]; int piece = 0;
        for (int j = y0; j <= y1; j += 16) for (int i = x0; i <= x1; i += 16) { if (!Any(seen, i, j)) continue; int tile = piece / 8 * 32 + piece % 8 * 2; piece++;
            for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) { int X = i + x, Y = j + y, v = X < 0 || Y < 0 || X > 127 || Y > 127 ? 0 : f[Y * 128 + X], at = (tile + (y >> 3) * 16 + (x >> 3)) * 32 + (y & 7) * 2; for (int b = 0; b < 4; b++) if ((v >> b & 1) != 0) tiles[at + (b >> 1) * 16 + (b & 1)] |= (byte)(128 >> (x & 7)); } }
        return tiles;
    }
    static int Class(int id) { int k = 0; while (id >= s[0x22DCD + k]) k++; return k; }
    static int Main(string[] a) {
        var g = new IfRom(a[0], false); s = File.ReadAllBytes(a[1]);
        if (g.r.Length != 0x280000 || s.Length != 0x280000 || System.Text.Encoding.ASCII.GetString(g.r, 0x7FC0, 21).IndexOf("Megami Tensei if") < 0) { Console.WriteLine("wrong ROMs"); return 1; }
        foreach (int[] z in new int[][]{ new int[]{ 0xCFE32, 0x1C0 }, new int[]{ 0x37E20, 0x140 }, new int[]{ 0x7F960, 0x690 }, new int[]{ 0x278000, 0x1000 } }) for (int i = 0; i < z[1]; i++) if (s[z[0] + i] != 0) { Console.WriteLine("place in use: {0:X}", z[0] + i); return 1; }
        s1 = File.ReadAllBytes("build/lab2/1.sfc"); if (s1.Length != 0x200000) { Console.WriteLine("game 1 is needed too"); return 1; }
        foreach (int[] z in new int[][]{ new int[]{ 0x37820, 0x108 }, new int[]{ 0x1F2000, 0x1000 }, new int[]{ 0x1F8200, 0x800 } }) for (int i = 0; i < z[1]; i++) if (s1[z[0] + i] != 0 && s1[z[0] + i] != 0xFF) { Console.WriteLine("place in use in game 1: {0:X}", z[0] + i); return 1; }
        for (int i = 0; i < 0x126; i++) if (s1[0x3C14F + i * 8 + 1] == 0x7E) { Console.WriteLine("a picture of game 1 has our number"); return 1; }
        Put1(0x1F2000, System.Text.Encoding.ASCII.GetBytes("IFD1")); var n1 = Names1(0x48B47, 0x69);
        School.Make(g); var taken = new List<byte[]>{ s }; foreach (string z in new string[]{ "build/lab2/1.sfc", "runtime/gba.bin" }) if (File.Exists(z)) taken.Add(File.ReadAllBytes(z)); if (!Has(s, "Bodyconian") || (taken.Count > 1 && !Has(taken[1], "Lady Zombie"))) { Console.WriteLine("the lists of names were not found"); return 1; }
        var n2 = Names(s, 0x2063E3, 0x9D, 1); var ni = Names(g.r, 0x2099F0, 0xB0, 2); int layAt = 0; var bm = new Bitmap((a.Length - 4) * 128, 128); Graphics.FromImage(bm).Clear(Color.DimGray);
        using (o = new BinaryWriter(File.Create(a[2]))) {
            o.Write(System.Text.Encoding.ASCII.GetBytes("TWG1")); Put(0x278000, System.Text.Encoding.ASCII.GetBytes("IFD1"));
            for (int q = 4; q < a.Length; q++) {
                bool two = true;   // in game 2 as well?
                string[] c = a[q].Split(':', '='); if (c[0][0] == '-') { two = false; c[0] = c[0].Substring(1); } int k = Convert.ToInt32(c[0], 16), id = Convert.ToInt32(c[1], 16), cls = Class(Convert.ToInt32(c[3], 16)), like = 0, gap = 999;
                for (int i = 1; i < 0xFF; i++) if (Class(i) == cls) { int d = Math.Abs(s[0xCD552 + i * 32] - g.r[g.stats + id * 32]); if (d < gap) { gap = d; like = i; } }
                if (c.Length > 4) like = Convert.ToInt32(c[4], 16); int model = 0xCD552 + like * 32;
                foreach (byte[] z in taken) if (Has(z, c[2])) { Console.WriteLine("{0} is in one of the games already", c[2]); return 1; }     // no demon twice
                if (k >= ROOM) { Console.WriteLine("no room for number {0} in the list of stats, which ends with its bank", k); return 1; }
                var row = new byte[32]; Array.Copy(g.r, g.stats + id * 32, row, 0, 32);
                // resistances: game 2 has no kinds 2-5 of SMT if...; then the row of game 2 that is nearest
                var want = new int[12]; for (int i = 0; i < 12; i++) want[i] = Level(g.r, row[13], i < 2 ? i : i + 4);
                int best = 1 << 30, rr = 0; for (int i = 0; i < 0x37; i++) { int d = 0; for (int j = 0; j < 9; j++) { int v = s[0x1D9DB1 + i * 8 + (j >> 1)]; v = (j & 1) == 0 ? v >> 4 : v & 15; d += (v - want[j]) * (v - want[j]); } if (d < best) { best = d; rr = i; } }
                row[13] = (byte)rr; int resOff = best;
                var pat = new byte[8]; Array.Copy(g.r, 0x1DD490 + row[15] * 8, pat, 0, 8); row[15] = (byte)Nearest(pat, s, 0x1D9D29, 17);
                // skills
                var sk = new List<int>(); string said = ""; for (int i = 16; i < 22; i++) { int v = row[i]; if (v == 0xFF) continue; int t = v < SK.Length ? SK[v] : n2.IndexOf(ni[v]);
                    if (t < 0) { string no = ni[v].Replace(".", "").Replace(" ", ""); t = no.StartsWith("poisonclaw") ? 0x6E : no.StartsWith("heeldrop") ? 0x88 : no.StartsWith("hell") ? 0x84 : no.StartsWith("calmdi") ? 0x31 : -1; } said += " " + ni[v] + ">" + (t < 0 || t == 0xFF ? "-" : n2[t]); if (t >= 0 && t != 0xFF && !sk.Contains(t)) sk.Add(t); }
                sk.Sort(); for (int i = 0; i < 6; i++) row[16 + i] = (byte)(i < sk.Count ? sk[i] : 0xFF); row[22] = 0xFF;
                foreach (int i in new int[]{ 24, 25, 26, 28 }) row[i] = s[model + i];
                row[27] = (byte)Math.Min(255, s[model + 27] * row[0] / s[model]);
                if (two) Put(k < 14 ? 0xCD552 + (0x147 + k) * 32 : 0x278900 + (k - 14) * 32, row);
                var nm = new byte[c[2].Length + 1]; for (int i = 0; i < c[2].Length; i++) { char ch = c[2][i]; nm[i] = (byte)(ch >= 'A' && ch <= 'Z' ? ch - 'A' + 0x0B : ch >= 'a' && ch <= 'z' ? ch - 'a' + 0x25 : ch == ' ' ? 0x51 : 0x49); } nm[c[2].Length] = 0xFF; if (two) Put(0x278400 + k * 16, nm);
                var pal = new byte[32]; Array.Copy(g.r, g.Pal(id), pal, 0, 32); if (two) Put(0x278600 + k * 32, pal);
                byte[] f = g.Field(id), seen = f; if (k == 0xF || k == 0x10) { seen = (byte[])f.Clone(); for (int j = k - 0xF; j < 4; j += 2) for (int i = 0; i < seen.Length; i++) seen[i] |= School.Pic[j][i]; }   // cut so that the school ones fit the same pieces
                for (int i = 0; i < f.Length; i++) if (f[i] != 0) { int e = pal[f[i] * 2] | pal[f[i] * 2 + 1] << 8; bm.SetPixel((q - 4) * 128 + i % 128, i / 128, Color.FromArgb((e & 31) * 255 / 31, (e >> 5 & 31) * 255 / 31, (e >> 10 & 31) * 255 / 31)); }
                // cut into the fewest pieces of 16 x 16, as for the GBA demons
                int few = 99, bx = 0, by = 0; for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) { int n = 0; for (int j = -y; j < 128; j += 16) for (int i = -x; i < 128; i += 16) if (Any(seen, i, j)) n++; if (n < few) { few = n; bx = -x; by = -y; } }
                if (few > 32) { Console.WriteLine("{0:X}: too many pieces", id); return 1; }
                int x0 = 999, x1 = 0, y0 = 999, y1 = 0; for (int j = by; j < 128; j += 16) for (int i = bx; i < 128; i += 16) if (Any(seen, i, j)) { x0 = Math.Min(x0, i); x1 = Math.Max(x1, i); y0 = Math.Min(y0, j); y1 = Math.Max(y1, j); }
                int ox = x0 - 32, oy = y0 - 32; var tiles = new byte[4096]; var lay = new List<byte>(); int piece = 0, skip = 0;
                lay.Add((byte)((ox < 0 ? 1 : 0) | (oy < 0 ? 2 : 0))); lay.Add((byte)((x1 - x0) / 16)); lay.Add((byte)((y1 - y0) / 16)); lay.Add((byte)ox); lay.Add((byte)oy);
                for (int j = y0; j <= y1; j += 16) for (int i = x0; i <= x1; i += 16) {
                    if (!Any(seen, i, j)) { skip++; continue; }
                    if (skip > 0) { lay.Add(0); lay.Add((byte)(skip * 2)); skip = 0; }
                    int tile = piece / 8 * 32 + piece % 8 * 2; piece++; lay.Add((byte)(0x80 + tile)); lay.Add(0x30);
                    for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
                        int X = i + x, Y = j + y, v = X < 0 || Y < 0 || X > 127 || Y > 127 ? 0 : f[Y * 128 + X], at = (tile + (y >> 3) * 16 + (x >> 3)) * 32 + (y & 7) * 2;
                        for (int b = 0; b < 4; b++) if ((v >> b & 1) != 0) tiles[at + (b >> 1) * 16 + (b & 1)] |= (byte)(128 >> (x & 7));
                    }
                }
                if (skip > 0) { lay.Add(0); lay.Add((byte)(skip * 2)); }
                int v0 = 0x6000 + layAt; if (two) { Put(0x280000 + k * 0x1000, tiles); Put(0x7F960 + layAt, lay.ToArray()); layAt += lay.Count; if (layAt > 0x690) { Console.WriteLine("no room for the lists of pieces"); return 1; } }
                if (two) Put(0x37E20 + k * 8, new byte[]{ (byte)v0, (byte)(v0 >> 8), 0, 0, 0, 0, 0, 0 });
                var e2 = new byte[32]; Set2(e2, 0, 1 | cls << 8); Set2(e2, 2, 0x8400 + k * 16); Set2(e2, 4, 0x8600 + k * 32); Set2(e2, 6, 0x8000 + k % 8 * 0x1000); Set2(e2, 8, 0x50 + k / 8); Set2(e2, 10, 0); Set2(e2, 12, 0xFE20 + k * 8); if (two) Put(0x278010 + k * 32, e2);
                int low = 0; for (int i = 0; i < f.Length; i++) if (f[i] != 0) low = i / 128 + 1;
                var sent = new List<int>(); for (int i = 16; i < 22; i++) if (row[i] != 0xFF) sent.Add(row[i]);
                Console.WriteLine("{0:X} -> {1:X} {2}, level {3}, HP {4}, MP {5}, class {6:X}, {7} pieces, resistances {8:X} (off by {9}), pattern {10} (off by {11})\n  skills{12}", id, 0x147 + k, c[2], row[0], row[1] | row[2] << 8, row[3] | row[4] << 8, cls, piece, rr, resOff, row[15], Off, said);
                One(k, c[2], row, want, sent, pal, tiles, lay, x0, y0, low, n1);
                if (k == 0xF || k == 0x10) for (int j = k - 0xF; j < 4; j += 2) One(SCHOOL + j, School.Name[j], row, want, sent.FindAll(v => v >= n2.Count || !n2[v].StartsWith("sexy")), School.Pal[j], Tiles(School.Pic[j], x0, y0, x1, y1, seen), lay, x0, y0, low, n1);   // no dance for school girls
            }
            var shortly = new byte[8]; for (int j = 0; j < 4; j++) Set2(shortly, j * 2, 0x8000 | (Name1(SCHOOL + j) + School.Name[j].IndexOf("Zombie")) & 0x7FFF); Put1(0x1F2DE0, shortly);   // "Zombie Girl", for sentences
            o.Write(-1); o.Write(System.Text.Encoding.ASCII.GetBytes("TWG1")); for (int i = 0; i < at1.Count; i++) Put(at1[i], put1[i]); o.Write(-1);
        }
        bm.Save(a[3]); return 0;
    }
}
