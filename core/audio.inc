// Sound chip (S-DSP) mixer, C/C# common subset, about 32 kHz stereo. Samples are only counted (dspOwe) and then mixed in blocks, voice by voice
// (dspFlush): before anything the mixer reads can change, and at the end of every frame. The result is the same as one sample at a time.
// Between samples it uses the chip's own 4-point filter (gauss). The noise generator must never be 0, or it stays silent for good: builds up to 9.9.1
// did just that, and every hit and blast made of noise was missing.
static int dspTick, konBits, koffBits, noise, echoPos, outHead;

static void dspWrite(int r, int v) {
    dspFlush(); idleDirty = 1;
    if (r == 0x7C) v = 0;
    dsp[r] = (u8)v;
    if (r == 0x4C) konBits = konBits | v;
    if (r == 0x5C) koffBits = v;
}
static int clip16(int v) { return v > 32767 ? 32767 : v < -32768 ? -32768 : v; }
static int s8(int v) { return v > 127 ? v - 256 : v; }
static int tick3, tick5;
static int rateHit(int r, int i) {   // at sample i of the block; the clock starts anew at 30720, which every step here divides
    if (r == 0) return 0;
    int p = rates[r], low = p & -p;
    if ((dspTick + 1 + i & (low - 1)) != 0) return 0;
    return p == low || (p == low * 3 ? (tick3 + 1 + i) % 3 == 0 : (tick5 + 1 + i) % 5 == 0) ? 1 : 0;
}
// Decodes the next compressed sample of voice v and moves it into the interpolation pair.
static void nextSample(int v) {
    int a = vAddr[v], h = aram[a], n = vPos[v], b = aram[(a + 1 + (n >> 1)) & 65535], s = (n & 1) == 0 ? b >> 4 : b & 15, sh = h >> 4, f = h >> 2 & 3;
    if (s > 7) s -= 16;
    s = sh <= 12 ? (s << sh) >> 1 : (s < 0 ? -2048 : 0);
    int p1 = vNew[v] >> 1, p2 = vOld[v] >> 1;
    if (f == 1) s += p1 - (p1 >> 4);
    else if (f == 2) s += p1 * 2 + ((-p1 * 3) >> 5) - p2 + (p2 >> 4);
    else if (f == 3) s += p1 * 2 + ((-p1 * 13) >> 6) - p2 + ((p2 * 3) >> 4);
    s = clip16(s); s = ((s * 2) << 16) >> 16;
    vOldest[v] = vOlder[v]; vOlder[v] = vOld[v]; vOld[v] = vNew[v]; vNew[v] = s;
    vPos[v] = n + 1;
    if (n == 15) {
        vPos[v] = 0;
        if ((h & 1) != 0) {
            dsp[0x7C] = (u8)(dsp[0x7C] | 1 << v);
            int d = (dsp[0x5D] << 8) + dsp[v * 16 + 4] * 4 + 2; vAddr[v] = aram[d & 65535] | aram[(d + 1) & 65535] << 8;
            if ((h & 2) == 0) { vState[v] = 0; vEnv[v] = 0; }
        } else vAddr[v] = (a + 9) & 65535;
    }
}
static void envelope(int v, int at) {
    int r = v * 16, e = vEnv[v], a1 = dsp[r + 5], g = dsp[r + 7], a2 = dsp[r + 6];
    if (vState[v] == 4) { e -= 8; if (e <= 0) { e = 0; vState[v] = 0; } vEnv[v] = e; return; }
    if ((a1 & 128) != 0) {
        if (vState[v] == 1) { int ar = a1 & 15; if (rateHit(ar * 2 + 1, at) != 0) e += ar == 15 ? 1024 : 32; if (e >= 2047) { e = 2047; vState[v] = 2; } }
        else if (vState[v] == 2) { if (rateHit((a1 >> 4 & 7) * 2 + 16, at) != 0) e -= ((e - 1) >> 8) + 1; if (e >> 8 <= a2 >> 5) vState[v] = 3; }
        else if (rateHit(a2 & 31, at) != 0) e -= ((e - 1) >> 8) + 1;
    }
    else if ((g & 128) == 0) e = (g & 127) << 4;
    else if (rateHit(g & 31, at) != 0) { int k = g >> 5 & 3; if (k == 0) e -= 32; else if (k == 1) e -= ((e - 1) >> 8) + 1; else if (k == 2) e += 32; else e += e < 0x600 ? 32 : 8; }
    if (e < 0) e = 0; if (e > 2047) e = 2047;
    vEnv[v] = e;
}
// Which bits of the clock must be 0 for the envelope to move at all? 0: look at every sample, -1: it stands still.
static int envWait(int v) {
    int r = v * 16, a1 = dsp[r + 5], g = dsp[r + 7], k, p;
    if (vState[v] == 4) return 0;
    if ((a1 & 128) != 0) k = vState[v] == 1 ? (a1 & 15) * 2 + 1 : vState[v] == 2 ? (a1 >> 4 & 7) * 2 + 16 : dsp[r + 6] & 31;
    else if ((g & 128) == 0) return -1;
    else k = g & 31;
    if (k == 0) return -1;
    p = rates[k]; return (p & -p) - 1;
}
static void dspBlock(int n) {
    int flg = dsp[0x6C], non = dsp[0x3D], eon = dsp[0x4D], pmon = dsp[0x2D], i, v, s;
    if (noise == 0) noise = 0x4000;
    if ((flg & 31) != 0 || non != 0) for (i = 0; i < n; i++) { if (rateHit(flg & 31, i) != 0) noise = noise >> 1 | ((noise ^ noise >> 1) & 1) << 14; mixN[i] = (noise << 17) >> 16; }
    for (i = 0; i < n; i++) { mixL[i] = 0; mixR[i] = 0; mixEL[i] = 0; mixER[i] = 0; }
    for (v = 0; v < 8; v++) {
        int b = v * 16, bit = 1 << v, keep = pmon >> 1 >> v & 1;   // keep: the next voice's pitch follows this one
        if ((konBits & bit) != 0) {
            int d = (dsp[0x5D] << 8) + dsp[b + 4] * 4; vAddr[v] = aram[d & 65535] | aram[(d + 1) & 65535] << 8;
            vPos[v] = 0; vOldest[v] = 0; vOlder[v] = 0; vOld[v] = 0; vNew[v] = 0; vFrac[v] = 0; vEnv[v] = 0; vState[v] = 1; dsp[0x7C] = (u8)(dsp[0x7C] & ~bit);
        }
        if (vState[v] != 0 && ((koffBits & bit) != 0 || (flg & 128) != 0)) vState[v] = 4;
        i = 0;
        if (vState[v] != 0) {
            int pitch = (dsp[b + 2] | dsp[b + 3] << 8) & 0x3FFF, bend = v > 0 ? pmon & bit : 0, hiss = non & bit, echo = eon & bit, vl = s8(dsp[b]), vr = s8(dsp[b + 1]);
            int frac = vFrac[v], oldest = vOldest[v], older = vOlder[v], old = vOld[v], now_ = vNew[v], env = vEnv[v], tick = dspTick + 1, wait = 0, last = 0;
            for (; i < n; i++) {
                frac += pitch;
                if (bend != 0) { s = ((mixP[i] >> 5) * pitch) >> 10; frac += pitch + s < 0 ? -pitch : s; }
                if (frac >= 4096) {
                    while (frac >= 4096 && vState[v] != 0) { frac -= 4096; nextSample(v); }
                    oldest = vOldest[v]; older = vOlder[v]; old = vOld[v]; now_ = vNew[v]; if (vState[v] == 0) wait = 0;
                }
                if ((tick + i & wait) == 0) {
                    int was = vState[v]; envelope(v, i); env = vEnv[v];
                    wait = vState[v] == was && was != 0 ? envWait(v) : 0;
                }
                if (hiss != 0) s = mixN[i];
                else {
                    int at = frac >> 4 & 255;
                    s = ((gauss[255 - at] * oldest) >> 11) + ((gauss[511 - at] * older) >> 11) + ((gauss[256 + at] * old) >> 11);
                    s = clip16(((s << 16) >> 16) + ((gauss[at] * now_) >> 11));
                }
                s = (s * env) >> 11; last = s; if (keep != 0) mixP[i] = s;
                int sl = (s * vl) >> 7, sr_ = (s * vr) >> 7;
                mixL[i] += sl; mixR[i] += sr_; if (echo != 0) { mixEL[i] += sl; mixER[i] += sr_; }
                if (vState[v] == 0) { i++; break; }
            }
            vFrac[v] = frac; dsp[b + 8] = (u8)(env >> 4); dsp[b + 9] = (u8)(last >> 8);
        }
        if (i < n) { dsp[b + 8] = 0; dsp[b + 9] = 0; if (keep != 0) for (; i < n; i++) mixP[i] = 0; }
    }
    konBits = 0;
    // Echo: read the delayed signal, filter it, mix it in, and write the feedback.
    int ml = s8(dsp[0x0C]), mr = s8(dsp[0x1C]), wl = s8(dsp[0x2C]), wr = s8(dsp[0x3C]), fb = s8(dsp[0x0D]), wet = dsp[0x2C] | dsp[0x3C] | dsp[0x0D], len = (dsp[0x7D] & 15) << 11, from = dsp[0x6D] << 8, fp = firPos[0];
    int c0 = s8(dsp[15]), c1 = s8(dsp[31]), c2 = s8(dsp[47]), c3 = s8(dsp[63]), c4 = s8(dsp[79]), c5 = s8(dsp[95]), c6 = s8(dsp[111]), c7 = s8(dsp[127]), rest = c1 | c2 | c3 | c4 | c5 | c6 | c7;
    for (i = 0; i < n; i++) {
        int l = (clip16(mixL[i]) * ml) >> 7, r = (clip16(mixR[i]) * mr) >> 7, ea = (from + echoPos) & 65535, fl = 0, fr = 0;
        fp = (fp + 1) & 7;
        firL[fp] = ((aram[ea] | aram[(ea + 1) & 65535] << 8) << 16) >> 17; firR[fp] = ((aram[(ea + 2) & 65535] | aram[(ea + 3) & 65535] << 8) << 16) >> 17;
        if (wet != 0) {
            int q = (fp + 1) & 7; fl = (firL[q] * c0) >> 6; fr = (firR[q] * c0) >> 6;
            if (rest != 0) {
                q = (fp + 2) & 7; fl += (firL[q] * c1) >> 6; fr += (firR[q] * c1) >> 6; q = (fp + 3) & 7; fl += (firL[q] * c2) >> 6; fr += (firR[q] * c2) >> 6;
                q = (fp + 4) & 7; fl += (firL[q] * c3) >> 6; fr += (firR[q] * c3) >> 6; q = (fp + 5) & 7; fl += (firL[q] * c4) >> 6; fr += (firR[q] * c4) >> 6;
                q = (fp + 6) & 7; fl += (firL[q] * c5) >> 6; fr += (firR[q] * c5) >> 6; q = (fp + 7) & 7; fl += (firL[q] * c6) >> 6; fr += (firR[q] * c6) >> 6;
                fl += (firL[fp] * c7) >> 6; fr += (firR[fp] * c7) >> 6;
            }
            fl = clip16(fl); fr = clip16(fr);
            l += (fl * wl) >> 7; r += (fr * wr) >> 7;
        }
        if ((flg & 32) == 0) {
            int el = clip16(clip16(mixEL[i]) + ((fl * fb) >> 7)), er = clip16(clip16(mixER[i]) + ((fr * fb) >> 7));
            aram[ea] = (u8)(el & 254); aram[(ea + 1) & 65535] = (u8)(el >> 8); aram[(ea + 2) & 65535] = (u8)(er & 254); aram[(ea + 3) & 65535] = (u8)(er >> 8);
        }
        echoPos += 4; if (echoPos >= len) echoPos = 0;
        if ((flg & 64) != 0) { l = 0; r = 0; }
        if (handoff != 0) { l = l * fadeVol >> 8; r = r * fadeVol >> 8; }
        sound[outHead * 2] = (short)clip16(l); sound[outHead * 2 + 1] = (short)clip16(r); outHead = (outHead + 1) & 4095;
    }
    firPos[0] = fp;
    dspTick = (dspTick + n) % 30720; tick3 = (tick3 + n) % 3; tick5 = (tick5 + n) % 5;
}
static void dspFlush() { while (dspOwe > 0) { int n = dspOwe > 64 ? 64 : dspOwe; dspOwe -= n; dspBlock(n); } }
