// Reads the demons out of the owner's own copy of SMT if... (same engine and formats as game 2, other addresses).
// Stats $19:9F8C + id*32, picture record $34:E5B5 + id*8 (two sheets, colours and motion, script, script 2), sheets $34:8000 (3 bytes each,
// packed), colours $3B:E99E + n*32, scripts in bank 06, lists of pieces in bank 2B. Names from $20E001: long and short in turn.
using System; using System.IO; using System.Collections.Generic; using System.Drawing; using System.Text;
public class IfRom {
    public byte[] r; public int stats, rec, sheets, pals; public List<string> names = new List<string>(); public List<int> nameAt = new List<int>();
    public static int F(int a) { return (a >> 16 & 0x7F) << 15 | a & 0x7FFF; }
    public int W(int p) { return r[p] | r[p + 1] << 8; }
    public IfRom(string f, bool two) { r = File.ReadAllBytes(f); stats = F(two ? 0x19D552 : 0x199F8C); rec = F(two ? 0x34F2DE : 0x34E5B5); sheets = F(0x348000); pals = F(two ? 0x3BEB0E : 0x3BE99E); }
    public byte[] Unpack(int s) {
        var d = new byte[8192]; int k = 0;
        while (k < 6000 && !(r[s] == 0x7F && r[s + 1] == 0xFF)) {
            int c = r[s], n = c & 31;
            if (c >= 0xE0) { if (c == 0xFF) { s++; n = r[s] + 31; } s++; k += n + 1; }
            else if (c >= 0xC0) { n += 2; for (int i = 0; i < n; i++) d[k + i] = r[s + 1]; k += n; s += 2; }
            else if (c >= 0xA0) { for (int i = 0; i <= n; i++) { d[k++] = 0; d[k++] = r[++s]; } s++; }
            else if (c >= 0x80) { for (int i = 0; i <= n; i++) d[k++] = r[++s]; s++; }
            else { int from = k + ((c & 3) << 8 | r[s + 1]) - 1024; n = (c >> 2 & 31) + 2; for (int i = 0; i < n; i++) { d[k] = from + i < 0 ? (byte)0 : d[from + i]; k++; } s += 2; }
        }
        Size = k; return d;
    }
    public int Size;
    public byte[] Tiles(int id) {   // both sheets, 4 KB
        var t = new byte[4096]; for (int h = 0; h < 2; h++) { int e = sheets + r[rec + id * 8 + h] * 3; byte[] u = Unpack(F(r[e] | r[e + 1] << 8 | r[e + 2] << 16)); Sizes[h] = Size; Array.Copy(u, 0, t, h * 2048, 2048); } return t;
    }
    public int[] Sizes = new int[2];
    public int Pal(int id) { return pals + (W(rec + id * 8 + 2) & 0xFFF) * 32; }
    public int Lay(int id, int part) { int s = W(rec + id * 8 + 4 + part * 2); return s < 0x8000 ? 0 : F(0x2B0000 | W(F(0x060000 | s))); }
    public void Draw(int id, Bitmap b, int X, int Y) { byte[] t = Tiles(id); Part(id, 1, t, b, X, Y); Part(id, 0, t, b, X, Y); }
    void Part(int id, int part, byte[] t, Bitmap b, int X, int Y) {   // the first picture of a script, on 128 x 128: 32 left of the field, the ground at 112
        int p = Pal(id), l = Lay(id, part); if (l == 0) return; int cols = r[l + 1] + 1, rows = r[l + 2] + 1, cell = 0, x0 = 32 + r[l + 3] - ((r[l] & 1) << 8), y0 = 32 + r[l + 4] - ((r[l] & 2) << 7); if (cols > 8 || rows > 8) return;
        for (l += 5; cell < cols * rows; l += 2) {
            if (r[l] == 0) { if (r[l + 1] < 2) return; cell += r[l + 1] / 2; continue; }
            int tile = r[l] & 0x7F | (r[l + 1] & 1) << 7, x = x0 + cell % cols * 16, y = y0 + cell / cols * 16; bool fx = (r[l + 1] & 0x40) != 0, fy = (r[l + 1] & 0x80) != 0; cell++;
            for (int v = 0; v < 16; v++) for (int u = 0; u < 16; u++) {
                int uu = fx ? 15 - u : u, vv = fy ? 15 - v : v, a = ((tile & 127) + uu / 8 + vv / 8 * 16) * 32 + vv % 8 * 2, q = 7 - uu % 8; if (a + 17 >= 4096) continue;
                int c = t[a] >> q & 1 | (t[a + 1] >> q & 1) << 1 | (t[a + 16] >> q & 1) << 2 | (t[a + 17] >> q & 1) << 3; if (c == 0) continue; c = W(p + c * 2);
                if (y + v >= 0 && y + v < 126 && x + u >= 0 && x + u < 128) b.SetPixel(X + x + u, Y + y + v, Color.FromArgb((c & 31) * 255 / 31, (c >> 5 & 31) * 255 / 31, (c >> 10 & 31) * 255 / 31));
            }
        }
    }
    public string Str(ref int p) { var s = new StringBuilder(); for (; r[p] != 0xFF; p++) { int c = r[p]; s.Append(c >= 0x0B && c <= 0x24 ? (char)(c - 0x0B + 65) : c >= 0x25 && c <= 0x3E ? (char)(c - 0x25 + 97) : c == 0 || c == 0x51 ? ' ' : c <= 10 ? (char)(47 + c) : '-'); } p++; return s.ToString(); }
    // Both parts of the standing picture on a field of 128 x 128, its middle at 64 and the ground at 112; colour numbers
    public byte[] Field(int id) {
        var f = new byte[128 * 128]; byte[] t = Tiles(id);
        for (int part = 1; part >= 0; part--) {
            int l = Lay(id, part); if (l == 0) continue; int cols = r[l + 1] + 1, rows = r[l + 2] + 1, cell = 0, x0 = 32 + r[l + 3] - ((r[l] & 1) << 8), y0 = 32 + r[l + 4] - ((r[l] & 2) << 7);
            for (l += 5; cell < cols * rows; l += 2) {
                if (r[l] == 0) { cell += r[l + 1] / 2; continue; }
                int tile = r[l] & 0x7F, x = x0 + cell % cols * 16, y = y0 + cell / cols * 16; bool fx = (r[l + 1] & 0x40) != 0, fy = (r[l + 1] & 0x80) != 0; cell++;
                for (int v = 0; v < 16; v++) for (int u = 0; u < 16; u++) {
                    int uu = fx ? 15 - u : u, vv = fy ? 15 - v : v, a = (tile + uu / 8 + vv / 8 * 16) * 32 + vv % 8 * 2, q = 7 - uu % 8, X = x + u, Y = y + v;
                    int c = t[a] >> q & 1 | (t[a + 1] >> q & 1) << 1 | (t[a + 16] >> q & 1) << 2 | (t[a + 17] >> q & 1) << 3; if (c != 0 && X >= 0 && Y >= 0 && X < 128 && Y < 128) f[Y * 128 + X] = (byte)c;
                }
            }
        }
        return f;
    }
}
