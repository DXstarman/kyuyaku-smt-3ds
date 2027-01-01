// The "turn it off now" legend: the letters are game 1's own Japanese ones, still in the English-patched ROM at 84000.
using System; using System.Drawing;
static class Scare {
    public const int FLOOD = 90, FULL = 190, CUT = 360, LENGTH = 420;   // the same times are in the app's title.h
    public static Pic Word(byte[] rom) {   // su gu ni ke se
        var p = new Pic(40, 8); int[] tile = { 49, 44, 58, 45, 50 }; int red = Color.FromArgb(214, 0, 16).ToArgb(), dark = Color.FromArgb(132, 0, 8).ToArgb();
        for (int n = 0; n < 5; n++) for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) { int k = 0x84000 + tile[n] * 16 + 2 * j, v = (rom[k] >> 7 - i & 1) | (rom[k + 1] >> 7 - i & 1) * 2; if (v != 0) p[n * 8 + i, j] = v == 3 ? red : dark; }
        p[12, 2] = p[13, 3] = p[14, 1] = p[15, 2] = red;   // the two dots that turn ku into gu
        return p; }
    public static int Letters(int t, int all) { if (t < FLOOD) return Math.Max(0, Math.Min(5, (t - 20) / 8)); if (t >= CUT) return 0; double k = Math.Min(1, (t - FLOOD) / (double)(FULL - FLOOD)); return 5 + (int)((all - 5) * k * k); }
    public static Pic Scene(Pic word, int t) { var o = new Pic(400, 240); for (int i = 0; i < o.P.Length; i++) o.P[i] = 255 << 24; int n = Letters(t, 1000); for (int c = 0; c < n; c++) o.Over(word.Cut(c % 5 * 8, 0, 8, 8, q => true), c % 50 * 8, 2 + c / 50 * 12, 1); return o; }
}
