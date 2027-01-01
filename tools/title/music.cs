// The opening's sound: Kyuuyaku Megami Tensei's opening music under the text, fading into game 1's drone as the insignia appears,
// placed so that game 1's held note opens up on the frame where the beam fires. Both are recordings of the owner's own ROMs.
// Usage: music.exe kyuuyaku.wav game1.wav output-folder        Times are in frames of 533.2 samples, as in title.h.
using System; using System.IO;
class Music {
    const double F = 533.2; const int CRAWL = 1230, BEAM = CRAWL + 592, END = 2262;
    static short[] Wav(string f) { var b = File.ReadAllBytes(f); var s = new short[(b.Length - 44) / 2]; Buffer.BlockCopy(b, 44, s, 0, s.Length * 2); return s; }
    static double Ramp(double a, double b, double t) { return t <= a ? 0 : t >= b ? 1 : (t - a) / (b - a); }
    static readonly int[] steps = { 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767 };
    static readonly int[] turn = { -1, -1, -1, -1, 2, 4, 6, 8 };
    static double Mid(short[] s, double at, int c) { int i = (int)at; return s[i * 2 + c] * (1 - at + i) + s[i * 2 + 2 + c] * (at - i); }
    static void Save(string f, short[] s, int from, int n) { var raw = new byte[n * 4]; Buffer.BlockCopy(s, from * 4, raw, 0, raw.Length); using (var w = new BinaryWriter(File.Create(f))) { w.Write(0x46464952); w.Write(raw.Length + 36); w.Write(0x45564157); w.Write(0x20746D66); w.Write(16); w.Write((short)1); w.Write((short)2); w.Write(32000); w.Write(128000); w.Write((short)4); w.Write((short)16); w.Write(0x61746164); w.Write(raw.Length); w.Write(raw); } }
    static void Main(string[] a) {
        short[] k = Wav(a[0]), s = Wav(a[1]); int n = (int)(END * F) / 512 * 512; var o = new short[n * 2]; int peak = 0;
        const int SCARE = 420, FLOOD = 90, FULL = 190, CUT = 360; int n2 = ((int)(SCARE * F) + 511) / 512 * 512; Array.Resize(ref o, (n + n2) * 2);
        int kAt = 0; while (Math.Abs((int)k[kAt * 2]) < 40) kAt++;   // the first note
        int sBeam = s.Length / 2;   // game 1's recording was stopped on the frame before its beam; the rest follows in a[3]
        short[] all = Wav(a[3]);
        for (int i = 0; i < n; i++) {
            double t = i / F, kv = 1.9 * Math.Pow(1 - Ramp(1040, 1330, t), 2), sv = .82 * Math.Pow(1 - Ramp(BEAM + 250, END - 6, t), 1.5);
            int ki = kAt + i - (int)(12 * F), si = sBeam + i - (int)(BEAM * F);
            for (int c = 0; c < 2; c++) {
                double v = (ki >= 0 && ki * 2 + 1 < k.Length ? k[ki * 2 + c] * kv : 0) + (si >= 0 && si * 2 + 1 < all.Length ? all[si * 2 + c] * sv : 0);
                peak = Math.Max(peak, (int)Math.Abs(v)); o[i * 2 + c] = (short)Math.Max(-32768, Math.Min(32767, v)); } }
        // The legend: game 1's held note backwards at half speed, with a copy just out of tune, swelling and then cut off dead.
        for (int i = (int)(FLOOD * F); i < CUT * F; i++) { double up = Ramp(FLOOD, FULL, i / F), at = 15.4 * 32000 - (i - FLOOD * F) * .5, at2 = 15.4 * 32000 - (i - FLOOD * F) * .53;
            for (int c = 0; c < 2; c++) o[(n + i) * 2 + c] = (short)Math.Max(-32768, Math.Min(32767, (Mid(all, at, c) * .75 + Mid(all, at2, c) * .75) * up * up)); }
        Save(a[2] + "/title.wav", o, 0, n); Save(a[2] + "/scare.wav", o, n, n2); int first = n; n += n2;
        Console.WriteLine("{0:0.0} s, peak {1}, first note at {2}, beam at {3}", first / 32000.0, peak, kAt, sBeam);
        // title.snd: IMA ADPCM. Every 512 samples a block per channel: value, step index, then 256 bytes, low half first.
        double err = 0, sig = 0; var heard = new short[n * 2]; int[] val = { o[0], o[1] }, idx = { 0, 0 };
        using (var w = new BinaryWriter(File.Create(a[2] + "/title.snd"))) {
            w.Write("KSMTSND2".ToCharArray()); w.Write(first / 512); w.Write(n2 / 512);
            for (int b = 0; b < n / 512; b++) for (int c = 0; c < 2; c++) {
                w.Write((short)val[c]); w.Write((short)idx[c]); int hold = 0;
                for (int i = 0; i < 512; i++) {
                    int x = o[(b * 512 + i) * 2 + c], st = steps[idx[c]], d = x - val[c], q = d < 0 ? 8 : 0; d = Math.Abs(d); int dq = st >> 3;
                    if (d >= st) { q |= 4; d -= st; dq += st; } if (d >= st >> 1) { q |= 2; d -= st >> 1; dq += st >> 1; } if (d >= st >> 2) { q |= 1; dq += st >> 2; }
                    val[c] = Math.Max(-32768, Math.Min(32767, val[c] + ((q & 8) != 0 ? -dq : dq))); idx[c] = Math.Max(0, Math.Min(88, idx[c] + turn[q & 7]));
                    heard[(b * 512 + i) * 2 + c] = (short)val[c]; err += Math.Pow(x - val[c], 2); sig += (double)x * x; if (i % 2 == 0) hold = q; else w.Write((byte)(hold | q << 4)); } } }
        uint sum = 0; for (int i = 0; i < first * 2; i++) unchecked { sum = (sum ^ (ushort)heard[i]) * 16777619u; }
        Console.WriteLine("signal to noise {0:0} dB, checksum {1:x8}", 10 * Math.Log10(sig / err), sum);
    }
}
