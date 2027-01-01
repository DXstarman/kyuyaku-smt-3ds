// Scanline renderer (C/C# common subset). Colours are RGB5A1, alpha bit set when a pixel is present.
// Each line goes to four depth planes, back to front in SNES priority order: 0 far scenery, 1 main layers,
// 2 raised layers and sprites, 3 text and menus. Stacking the planes gives the normal 2D picture.
static int objMath;   // set when a line holds sprite pixels that can be see-through
static int fxUsed;    // the layer being drawn needs mosaic or a window mask, so it goes to fxLine first
static int subOn, mathMask, mathAdd, mathHalf, planeUsed, skipVideo;
static int memoC, memoS, memoR;   // last colour pair blended on this line
static int m7At, m7Pal, m7Row, m7U, m7A, m7Sel, m7Pic;   // m7Line: what the last line was made from
static int palUsed;   // groups of 16 colours used by the line being drawn, one bit each
static int objFrom, objTo;   // the columns of objLine that hold anything, in steps of 8
static int subMark;   // where the sub screen has anything on this line, one bit for 8 columns; the others need no colour maths while mathFlat is set
static int subTidy;    // columns of the sub screen known to be empty, which need no clearing
static int mixHit, sceneGen, sceneFull, sceneApart, plainTag, plainSeen, plainIs;   // the 3D view covers all of the corridor layer; see rowPlain
static int subHid;     // layer 1 is mixed with layer 0, which also lies over it: only layer 1's front tiles over layer 0's rear ones can be seen mixed
static int subLate;    // 1: the sub screen is not drawn yet, as such a place may never come
static int lineHold, lineOwe;   // see lineHook

static int blend(int c, int s, int half) {
    int r, g, b;
    // Average of two packed colours: shared bits plus half of the differing ones.
    if (mathAdd != 0 && half != 0) return (c & s) + (((c ^ s) & 0xF7BC) >> 1) | 1;
    if (mathAdd != 0) {
        r = (c >> 11 & 31) + (s >> 11 & 31); g = (c >> 6 & 31) + (s >> 6 & 31); b = (c >> 1 & 31) + (s >> 1 & 31);
        if (half != 0) { r = r >> 1; g = g >> 1; b = b >> 1; }
        else { if (r > 31) r = 31; if (g > 31) g = 31; if (b > 31) b = 31; }
    } else {
        r = (c >> 11 & 31) - (s >> 11 & 31); g = (c >> 6 & 31) - (s >> 6 & 31); b = (c >> 1 & 31) - (s >> 1 & 31);
        if (r < 0) r = 0; if (g < 0) g = 0; if (b < 0) b = 0;
        if (half != 0) { r = r >> 1; g = g >> 1; b = b >> 1; }
    }
    return r << 11 | g << 6 | b << 1 | 1;
}
// Final colour of a main screen pixel after colour maths against the sub screen or the fixed colour.
static int shade(int c, int x) {
    int s = subLine[x]; mixHit = 1;
    if (c == memoC && s == memoS) return memoR;
    memoC = c; memoS = s;
    memoR = s != 0 ? blend(c, s, mathHalf) : blend(c, fixedCol[0], (ppu[0x30] & 2) != 0 ? 0 : mathHalf);
    return memoR;
}
static void plot(int dst, int x, int c, int math) {
    if (dst == -2) fxLine[x] = c; else if (dst < 0) subLine[x] = c; else planes[dst + x] = (u16)(math != 0 ? shade(c, x) : c);
}
// Draws one priority level of a tile layer. dst is an index into planes, or -1 for the sub screen.
static int sceneHides(int e) {   // is this entry of the corridor layer left to the 3D view?
    int i = e - (romSize != 2097152 ? 0x8000 : 0x5000);
    if (sceneOn == 2) return 1;
    return i >= 0 && i < (romSize != 2097152 ? 896 : 2944) && vram[e] == sceneMap[i] && vram[e + 1] == sceneMap[i + 1] ? 1 : 0;
}
static void uses(int a) { pageHit[a >> 13 & 7] |= 1 << (a >> 8 & 31); }   // the line being drawn depends on these 256 bytes of video memory
static void usesAll() { for (int i = 0; i < 8; i++) pageHit[i] = -1; }
// Animated tiles (waves, shores): a line on which only pictures of tiles have changed is painted anew in cells of 8 columns, and only where such a tile lies.
static int idxOn;     // the line's numbers for colours are being written, straight into lineIdx: see idxDraw
static int cellNot;    // the cells to be left alone, a bit each; 0 draws the whole line
static int cellBits, cellSince, cellFind;   // the cells with changed tiles, changed since when, and whether objEval is to look for them too
static int cellObj, cellObjAt, cellObjSince, cellObjSel;   // have tiles of sprites changed? Looked up once for all lines
static void cellMark(int x) { int a = x >> 3, b = (x + 7) >> 3; if (a >= 0 && a < 32) cellBits |= 1 << a; if (b >= 0 && b < 32) cellBits |= 1 << b; }
static void bgLine(int n, int bpp, int prio, int palBase, int y, int dst, int math) {
    if (sceneOn == 2 && n == 1 && sceneRow != 0) return;   // nothing of it is drawn, see sceneHides
    int sc = ppu[7 + n], map = (sc & 0xFC) << 9, big = ppu[5] >> (4 + n) & 1, ts = 3 + big;
    int chr = (ppu[0x0B + (n >> 1)] >> ((n & 1) * 4) & 15) << 13;
    int sx = hofs[n] & 1023, sy = (y + 1 + vofs[n]) & 1023, ty = sy >> ts, x = -(sx & 7), col = sx >> 3;
    int rowBase = map + ((ty & 31) << 6) + ((sc & 2) != 0 && (ty & 32) != 0 ? ((sc & 1) != 0 ? 4096 : 2048) : 0);
    int fine = sy & ((1 << ts) - 1), last = big != 0 || bpp > 4 ? -2 : -1, lastPx = 0;   // the entry before: often the same tile again, and then there is nothing to look up. -2: not here
    int seen = 0;
    if (prioSeen[n] >= 0 && (prioSeen[n] >> prio & 1) == 0) return;   // the other pass found no tiles of this priority
    uses(rowBase); if ((sc & 1) != 0) uses(rowBase + 2048);
    for (; x < 256; x += 8, col++) {
        if (cellNot != 0 && (x < 0 || (cellNot >> (x >> 3) & 1) != 0) && (x > 248 || (cellNot >> ((x + 7) >> 3) & 1) != 0)) continue;
        int tx = col >> big, e = rowBase + ((tx & 31) << 1) + ((sc & 1) != 0 && (tx & 32) != 0 ? 2048 : 0);
        int hi = vram[(e + 1) & 65535];
        seen = seen | 1 << (hi >> 5 & 1);
        if (sceneOn != 0 && n == 1 && sceneRow != 0 && sceneHides(e) != 0) continue;
        if ((hi >> 5 & 1) != prio) continue;
        int cut = -1;
        if (cellNot != 0) {
            if (x < 0 || (cellNot >> (x >> 3) & 1) != 0) cut = (x & 7) == 0 ? 0 : ~(-1 << ((x & 7) * 4));
            if (x > 248 || (cellNot >> ((x + 7) >> 3) & 1) != 0) cut = cut & ((x & 7) == 0 ? 0 : -1 << ((x & 7) * 4));
            if (cut == 0) continue;
        }
        int px, px2 = 0, ent = vram[e & 65535] | hi << 8;
        if (ent == last) { if (lastPx == 0) continue; px = lastPx; }
        else {
        int tile = ent & 1023, fy = (hi & 128) != 0 ? (1 << ts) - 1 - fine : fine;
        if (big != 0) { int right = (col & 1) ^ (hi >> 6 & 1); tile = (tile + right + (fy >> 3) * 16) & 1023; }
        int a = (chr + tile * bpp * 8 + (fy & 7) * 2) & 65535;
        pageHit[a >> 13] |= 1 << (a >> 8 & 31);
        int m = (hi & 64) != 0 ? 256 : 0; px = spread[m + vram[a]] | spread[m + vram[a + 1]] << 1;
        if (bpp >= 4) px = px | spread[m + vram[(a + 16) & 65535]] << 2 | spread[m + vram[(a + 17) & 65535]] << 3;
        if (bpp == 8) px2 = spread[m + vram[(a + 32) & 65535]] | spread[m + vram[(a + 33) & 65535]] << 1 | spread[m + vram[(a + 48) & 65535]] << 2 | spread[m + vram[(a + 49) & 65535]] << 3;
        if (last != -2) { last = ent; lastPx = px; }
        }
        px = px & cut;
        if ((px | px2) == 0) continue;
        int pb = bpp == 8 ? 0 : palBase + ((hi >> 2 & 7) << bpp), k;
        palUsed = palUsed | (bpp == 8 ? 65535 : 1 << (pb >> 4));
        if (idxOn != 0 && dst >= 0) {
            mixHit |= math; if (x >= 0 && x <= 248) { cellIdx(dst + x, px, pb); continue; }
            for (int i = x < 0 ? -x : 0; i < 8 && x + i < 256; i++) { k = px >> (28 - i * 4) & 15; if (k != 0) lineIdx[dst + x + i] = (u8)(pb + k); }
            continue;
        }
        if (bpp < 8 && math == 0 && dst >= 0 && x >= 0 && x <= 248) {
            int o = dst + x;
            k = px >> 28 & 15; if (k != 0) planes[o + 0] = (u16)pal[pb + k];
            k = px >> 24 & 15; if (k != 0) planes[o + 1] = (u16)pal[pb + k];
            k = px >> 20 & 15; if (k != 0) planes[o + 2] = (u16)pal[pb + k];
            k = px >> 16 & 15; if (k != 0) planes[o + 3] = (u16)pal[pb + k];
            k = px >> 12 & 15; if (k != 0) planes[o + 4] = (u16)pal[pb + k];
            k = px >> 8 & 15; if (k != 0) planes[o + 5] = (u16)pal[pb + k];
            k = px >> 4 & 15; if (k != 0) planes[o + 6] = (u16)pal[pb + k];
            k = px >> 0 & 15; if (k != 0) planes[o + 7] = (u16)pal[pb + k];
            continue;
        }
        if (bpp < 8 && x >= 0 && x <= 248) {
            int i = x;
            if (dst == -2) { for (; px != 0; px = px << 4, i++) { k = px >> 28 & 15; if (k != 0) fxLine[i] = pal[pb + k]; } }
            else if (dst < 0) { for (; px != 0; px = px << 4, i++) { k = px >> 28 & 15; if (k != 0) subLine[i] = pal[pb + k]; } }
            else for (; px != 0; px = px << 4, i++) { k = px >> 28 & 15; if (k != 0) planes[dst + i] = (u16)shade(pal[pb + k], i); }
            continue;
        }
        for (int i = 0; i < 8; i++) {
            int sh = 28 - i * 4, c = (px >> sh & 15) | (px2 >> sh & 15) << 4, xx = x + i;
            if (c != 0 && xx >= 0 && xx < 256) plot(dst, xx, pal[pb + c], math);
        }
    }
    prioSeen[n] = seen;
}
// ---- Scrolling: the tiles of the three layers of mode 1, decoded to colours, in a store of 64 by 32 tiles for each layer. The place of a tile in it
// follows from its place on the map, so while the map moves only tiles that come into view, or have changed, are decoded, and the lines are copied together. ----
static int lineInk;     // planes on which the line being drawn has put something; lineClean: those known to be empty, which need no clearing
// lineBack: the backdrop's colour and 65536 where plane 0 shows nothing else, so that it need not be filled again
static int ringOff;     // 1: draw the plain way (colours stand for their numbers, or a test)
static int mathFlat;    // where the sub screen is empty the colours stay as they are
static int ringGen, ringClock;   // the store holds for this drawGen; colours at the first line: where they change on the way down, the plain way is quicker
static void ringTile(int cell, int to, int a, int hi, int pb, int bpp) {
    int r, c, any = 0, m = (hi & 64) != 0 ? 256 : 0;
    for (r = 0; r < 8; r++, to += 512) {
        c = 0;
        int at = a + ((hi & 128) != 0 ? 7 - r : r) * 2, px = spread[m + vram[at]] | spread[m + vram[at + 1]] << 1;
        if (bpp == 4) px = px | spread[m + vram[at + 16]] << 2 | spread[m + vram[at + 17]] << 3;
        c = tileRow(to, px, pb);
        ringRow[to >> 3] = (u8)(c == 0 ? 0 : c | (hi >> 5 & 1) << 2);   // 0 empty, 1 with gaps, 2 without; 4 more: in front
        any |= c;
    }
    ringFull[cell] = (u8)(any == 0 ? 0 : 1 | (hi >> 5 & 1) << 2);
}
static void ringLook(int n, int bpp, int k, int cr, int c0, int rowBase, int sc, int big, int chr, int first, int end) {   // brings a row of 33 tiles up to date, or only some of them
    int i, any = 0, used = 0, j, g2;
    if (end - first < 33) { any = ringAny[k] & 3; used = ringAny[k] >> 2; } else for (i = 0; i < 8; i++) ringDep[k * 8 + i] = 0;
    ringDep[k * 8 + (rowBase >> 13 & 7)] |= 1 << (rowBase >> 8 & 31); if ((sc & 1) != 0) ringDep[k * 8 + (rowBase + 2048 >> 13 & 7)] |= 1 << (rowBase + 2048 >> 8 & 31);
    for (i = first; i < end; i++) {
        int col = c0 + i & 127, tx = col >> big, e = (rowBase + ((tx & 31) << 1) + ((sc & 1) != 0 && (tx & 32) != 0 ? 2048 : 0)) & 65535, cell = k * 64 + (col & 63);
        int hi = vram[(e + 1) & 65535], tile = vram[e] | (hi & 3) << 8, tag = vram[e] | hi << 8 | (chr >> 13) << 16 | (cr >> 5) << 20 | (col >> 6) << 22 | big << 23 | 1 << 24;
        if (big != 0) tile = (tile + ((col & 1) ^ (hi >> 6 & 1)) + ((cr & 1) ^ (hi >> 7 & 1)) * 16) & 1023;
        int a = (chr + tile * bpp * 8) & 65535, pb = (hi >> 2 & 7) << bpp, g = pb >> 4;
        if (ringTag[cell] != tag || ringPal[cell] != palHash[g] || vramFine[a >> 5] >= ringAt[cell]) {
            ringTile(cell, (n * 256 + (k & 31) * 8) * 512 + (col & 63) * 8, a, hi, pb, bpp);
            ringTag[cell] = tag; ringPal[cell] = palHash[g]; ringAt[cell] = vramEpoch;
        }
        ringDep[k * 8 + (a >> 13)] |= 1 << (a >> 8 & 31);
        j = k * 4 + (col >> 5 & 1); g2 = 1 << (col & 31); ringHas[j] &= ~g2; ringHas[j + 2] &= ~g2; if (ringFull[cell] != 0) ringHas[j + (ringFull[cell] >> 2) * 2] |= g2;
        if (ringFull[cell] != 0) { any |= 1 << (ringFull[cell] >> 2); used |= 1 << g; }
    }
    ringAny[k] = any | used << 2;
}
static void ringAnew() { int i, all = ringGen == -1 ? 1 : 0; ringGen = drawGen; if (all != 0) for (i = 0; i < 6144; i++) ringTag[i] = 0; if (all != 0) for (i = 0; i < 288; i++) ringKey[i] = 0; for (i = 0; i < 256; i++) { lineClean[i] = 0; lineBack[i] = 0; } }
static int ringStays(int k) {   // 1: nothing that the tiles of this row were made from has changed since
    int e = ringKey[k * 3 + 1], i, used = ringAny[k] >> 2;
    if (vramEpoch - e > 30) return 0;
    if (ringKey[k * 3 + 2] != palClock) for (i = 0; i < 16; i++) if ((used >> i & 1) != 0 && palStamp[i] > ringKey[k * 3 + 2]) return 0;
    for (; e < vramEpoch; e++) for (i = 0; i < 8; i++) if ((vramMask[(e & 31) * 8 + i] & ringDep[k * 8 + i]) != 0) return 0;
    return 1;
}
static void subRear(int y) {   // of the sub screen only layer 0's rear tiles
    int i, p;
    for (i = 0; i < 32; i++) if ((subTidy >> i & 1) == 0) for (p = i * 8; p < i * 8 + 8; p++) subLine[p] = 0;
    subMark = 0; subLate = 2; step(0, 0, 1, 4, 0, y, 0, 1); subTidy = ~subMark;
}
static int inMarks(int marks, int x) { return ((x >= 0 ? marks >> (x >> 3) : 0) | (x < 249 ? marks >> (x + 7 >> 3) : 0)) & 1; }   // is any of these 8 columns marked?
static void ringLine(int n, int bpp, int prio, int y, int dst, int math) {
    int sc = ppu[7 + n], big = ppu[5] >> (4 + n) & 1, ts = 3 + big, chr = (ppu[0x0B + (n >> 1)] >> ((n & 1) * 4) & 15) << 13;
    int sx = hofs[n] & 1023, sy = (y + 1 + vofs[n]) & 1023, ty = sy >> ts, cr = sy >> 3, c0 = sx >> 3, k = n * 32 + (cr & 31), i, j, x;
    int key = c0 | cr << 7 | sc << 14 | big << 22 | chr << 10 | 1 << 27;   // chr: bits 23 to 26
    if (ringGen != drawGen) ringAnew();
    if (ringKey[k * 3] != key || ringKey[k * 3 + 1] != vramEpoch || ringKey[k * 3 + 2] != palClock) {
        int by = c0 - (ringKey[k * 3] & 127), first = 0, end = 33;   // most of the time the row only moved on by a tile, or something else changed
        if (((ringKey[k * 3] ^ key) & ~127) == 0 && by > -9 && by < 9 && ringStays(k) != 0) { if (by > 0) first = 33 - by; else end = -by; }
        if (end > first) ringLook(n, bpp, k, cr, c0, ((sc & 0xFC) << 9) + ((ty & 31) << 6) + ((sc & 2) != 0 && (ty & 32) != 0 ? ((sc & 1) != 0 ? 4096 : 2048) : 0), sc, big, chr, first, end);
        ringKey[k * 3] = key; ringKey[k * 3 + 1] = vramEpoch; ringKey[k * 3 + 2] = palClock;
    }
    for (i = 0; i < 8; i++) pageHit[i] |= ringDep[k * 8 + i];
    palUsed |= ringAny[k] >> 2;
    if ((ringAny[k] >> prio & 1) == 0) return;
    if (dst >= 0) lineInk |= 1 << (dst >> 16);
    if (math != 0 && subLate != 0) { if (subLate == 1) subRear(y); if (subMark == 0) math = 0; }
    int row = (n * 256 + (sy & 255)) * 512;
    int has = k * 4 + prio * 2;   // ringHas: the cells of the row with anything in them, by priority
    int full = prio << 2 | 2, cells = row >> 3, mixes = math, marks = subMark;
    for (i = c0 & 63, x = -(sx & 7); x < 256; i = i + 1 & 63, x += 8) {
        int left = ringHas[has + (i >> 5)] >> (i & 31);
        if ((left & 1) == 0) { if ((left & 15) == 0 && (i & 31) < 29) { i += 3; x += 24; } continue; }
        int f = ringRow[cells + i], from = row + i * 8;
        if (f == 0 || f >> 2 != prio) continue;
        if (dst == -1) { j = (x >= 0 ? 1 << (x >> 3) : 0) | (x + 7 < 256 ? 1 << (x + 7 >> 3) : 0); subMark |= j; }
        else if (mixes != 0) math = mathFlat != 0 ? inMarks(marks, x) : 1;
        if (dst < 0 || math != 0 || x < 0 || x > 248) {
            int stop = x > 248 ? 256 - x : 8;
            if (dst >= 0 && math == 0) { for (j = x < 0 ? -x : 0; j < stop; j++) { int c = ringPix[from + j]; if (c != 0) planes[dst + x + j] = (u16)c; } }
            else if (dst >= 0 && mathFlat != 0 && mathHalf != 0 && x >= 0 && stop == 8) cellBlend(dst + x, from, x);
            else if (dst >= 0 && mathFlat != 0 && mathHalf != 0) for (j = x < 0 ? -x : 0; j < stop; j++) {   // the average, as in blend
                int c = ringPix[from + j], s = subLine[x + j];
                if (c != 0) planes[dst + x + j] = (u16)(s == 0 ? c : (c & s) + (((c ^ s) & 0xF7BC) >> 1) | 1);
            }
            else for (j = x < 0 ? -x : 0; j < stop; j++) {
                int c = ringPix[from + j], xx = x + j;
                if (c == 0) continue;
                if (dst == -2) fxLine[xx] = c; else if (dst < 0) subLine[xx] = c; else planes[dst + xx] = (u16)(math == 0 || (subLine[xx] == 0 && mathFlat != 0) ? c : shade(c, xx));
            }
        }
        else if (f == full) {   // as many of these as lie side by side at once
            for (j = 1; i + j < 64 && x + j * 8 <= 248 && ringRow[cells + i + j] == full && (mixes == 0 || inMarks(marks, x + j * 8) == 0); j++) { }
            cellCopy(dst + x, from, j * 8); i += j - 1; x += j * 8 - 8;
        }
        else cellOver(dst + x, from);
    }

}
static void m7Line(int y, int dst, int math) {
    int a = (m7r[0] << 16) >> 16, b = (m7r[1] << 16) >> 16, c = (m7r[2] << 16) >> 16, d = (m7r[3] << 16) >> 16;
    int cx = (m7r[4] << 19) >> 19, cy = (m7r[5] << 19) >> 19, hh = (m7r[6] << 19) >> 19, vv = (m7r[7] << 19) >> 19, sel = ppu[0x1A];
    int yy = (sel & 2) != 0 ? 254 - y : y + 1, px = hh - cx, py = vv - cy + yy;
    palUsed = 65535; usesAll();
    int u = a * px + b * py + (cx << 8), v = c * px + d * py + (cy << 8);
    if ((sel & 1) != 0) { u += a * 255; v += c * 255; a = -a; c = -c; }
    if (c == 0 && dst != -2) {   // no turning: the whole line comes from one row of the picture, and when it is enlarged many pixels in a row are the same
        int row = v >> 8, last = (u >> 8) - 1, col = 0, far_ = (sel & 128) == 0 ? 0 : 1, rb = (row >> 3 & 127) << 7, fy = (row & 7) << 3;
        int plain = dst >= 0 && dst < 65536 && math == 0 && (mathMask & 32) == 0 && sceneRow == 0 && ((ppu[0x2C] | ppu[0x2D]) & 16) == 0 ? 1 : 0;   // nothing else is on the line but the backdrop
        if (plain != 0 && m7At == dst - 256 && m7Pal == palClock && m7Row == row && m7U == u && m7A == a && m7Sel == sel && m7Pic == picGen) { m7At = dst; rowCopy(dst, dst - 256); return; }   // enlarged, the line above is often the same
        m7At = -1; if (plain != 0) { m7At = dst; m7Pal = palClock; m7Row = row; m7U = u; m7A = a; m7Sel = sel; m7Pic = picGen; }
        if (plain != 0 && far_ == 0) {   // the usual case, as short as it can be
            for (int x = 0; x < 256; x++) {
                int ux = u >> 8; u += a;
                if (ux != last) { last = ux; col = pal[vram[(vram[(rb | (ux >> 3 & 127)) << 1] << 6 | fy | (ux & 7)) << 1 | 1]]; }   // colour 0 is the backdrop, which is there already
                planes[dst + x] = (u16)col;
            }
            return;
        }
        for (int x = 0; x < 256; x++) {
            int ux = u >> 8; u += a;
            if (ux != last || x == 0) {
                int t; last = ux;
                if (far_ != 0 && ((ux | row) & ~1023) != 0) { if ((sel & 64) == 0) { col = 0; continue; } t = 0; } else t = vram[(rb | (ux >> 3 & 127)) << 1];
                t = vram[(t << 6 | fy | (ux & 7)) << 1 | 1]; col = t != 0 ? pal[t] : 0;
            }
            if (col == 0) continue;
            if (dst < 0) subLine[x] = col; else planes[dst + x] = (u16)(math != 0 ? shade(col, x) : col);
        }
        return;
    }
    for (int x = 0; x < 256; x++) {
        int ux = u >> 8, vy = v >> 8, t; u += a; v += c;
        if (((ux | vy) & ~1023) != 0) {
            if ((sel & 128) == 0) t = -1; else if ((sel & 64) == 0) continue; else t = 0;
        } else t = -1;
        ux = ux & 1023; vy = vy & 1023;
        if (t < 0) t = vram[((vy >> 3) << 7 | ux >> 3) << 1];
        int p = vram[(t << 6 | (vy & 7) << 3 | (ux & 7)) << 1 | 1];
        if (p != 0) plot(dst, x, pal[p], math);
    }
}
// The bar over the chosen line in game 1 is eight rows high and lies one or two rows too high, across the letters. With barOpt it has eleven rows,
// two more than the letters on both sides. Lines of text begin at row 130 and every 14 rows. Gives the row of the sprite, or -1 for nothing.
static int barIs(int n) { return barOpt != 0 && n > 47 && n < 60 && romSize == 2097152 && (oam[n * 4 + 2] == 1 || oam[n * 4 + 2] == 2) && (oam[n * 4 + 3] & 0xBF) == 8 && oam[n * 4 + 1] > 119 && (oam[n * 4 + 1] - 120) % 14 < 2 ? 1 : 0; }
static int barRow(int n, int y) {
    int r = y - 128 - (oam[n * 4 + 1] - 120) / 14 * 14;
    return r < 0 || r > 10 ? -1 : r < 4 ? 8 + r : r < 6 ? 11 : r < 8 ? 12 : r + 5;
}
// Collects sprites for a line into objLine as palette index | priority << 8. Lower sprite numbers win.
// Does this sprite belong to the frames of the view, which keep their size? In a fight only the panel with the moon does (game 1: 42-45, game 2: 4); the
// others down there are the smoke a demon comes out of, spells and blows, which have to be as large as the demons and in the same place.
static int objFrame(int n, int duel) {
    if (romSize == 2097152) return duel != 0 ? (n > 41 && n < 46 ? 1 : 0) : n < 64 ? 1 : 0;
    return duel != 0 ? (n == 4 && oam[17] < 16 ? 1 : 0) : n < 32 ? 1 : 0;
}
static int objEval(int y) {
    int sel = ppu[1], used = 0, base0 = (sel & 7) << 14, gap = ((sel >> 3 & 3) + 1) << 13, sz = sel >> 5;
    int small = sz < 3 ? 8 : sz < 5 ? 16 : sz == 5 ? 32 : 16, large = sz == 0 ? 16 : sz == 1 || sz == 3 || sz > 5 ? 32 : 64;
    int duel = romSize == 2097152 ? inFight : wram[0x7A5] & 1;   // as in fighting()
    for (int i = objFrom; i < objTo; i++) objLine[i] = 0;
    objFrom = 256; objTo = 0;
    for (int n = 127; n >= 0; n--) {
        if (((y - oam[n * 4 + 1]) & 255) >= 64) continue;
        int ex = oam[512 + (n >> 2)] >> ((n & 3) * 2), size = (ex & 2) != 0 ? large : small, row = (y - oam[n * 4 + 1]) & 255;
        int hgt = sz >= 6 && (ex & 2) != 0 ? 64 : sz >= 6 ? 32 : size;
        if (sz == 7 && (ex & 2) != 0) hgt = 32;
        if (barIs(n) != 0) { row = barRow(n, y); if (row < 0) continue; }
        if (row >= hgt) continue;
        int x = oam[n * 4] - ((ex & 1) << 8);
        if (x <= -size) continue;
        int at = oam[n * 4 + 3], tile = oam[n * 4 + 2], pr = at >> 4 & 3, tag = 128 | (at >> 1 & 7) << 4 | pr << 8 | (splitRow != 0 && objFrame(n, duel) != 0 ? 4096 : 0) | (romSize == 2097152 && (at & 0xBF) == 8 && (tile == 1 || tile == 2) ? 8192 : 0);   // 8192: game 1's blue bar over a choice
        if ((at & 128) != 0) row = hgt - 1 - row;
        used = used | 1 << pr;
        for (int t = 0; t < size; t += 8) {
            int tc = (at & 64) != 0 ? (size - 8 - t) >> 3 : t >> 3;
            int name = (tile & 0xF0) + ((row >> 3) << 4) & 0xF0 | (tile + tc) & 15;
            int a = (base0 + ((at & 1) != 0 ? 8192 + gap - 8192 : 0) + name * 32 + (row & 7) * 2) & 65535;
            uses(a);
            if (cellFind != 0 && vramFine[a >> 5] >= cellSince) cellMark(x + t);
            int px = spread[vram[a]] | spread[vram[a + 1]] << 1 | spread[vram[(a + 16) & 65535]] << 2 | spread[vram[(a + 17) & 65535]] << 3;
            if (px == 0) continue;
            if (x + t < objFrom) objFrom = x + t < 0 ? 0 : x + t & ~7;
            if (x + t + 8 > objTo) objTo = x + t + 8 > 256 ? 256 : x + t + 15 & ~7;
            for (int i = 0; i < 8; i++) {
                int c = px >> ((at & 64) != 0 ? i * 4 : 28 - i * 4) & 15, xx = x + t + i;
                if (c != 0 && xx >= 0 && xx < 256) { palUsed = palUsed | 256 << (at >> 1 & 7); objLine[xx] = tag | c; objMath = objMath | tag & 64; }
            }
        }
    }
    return used;
}
// Is column x of a layer hidden by the window settings? Layers 0-3 are backgrounds, 4 is sprites.
static int hidden(int layer, int x) {
    int sel = ppu[0x23 + (layer >> 1)] >> ((layer & 1) * 4) & 15, how = layer == 4 ? ppu[0x2B] & 3 : ppu[0x2A] >> (layer * 2) & 3;
    int a = (x >= ppu[0x26] && x <= ppu[0x27] ? 1 : 0) ^ (sel & 1), b = (x >= ppu[0x28] && x <= ppu[0x29] ? 1 : 0) ^ (sel >> 2 & 1);
    if ((sel & 10) == 0) return 0;
    if ((sel & 8) == 0) return a;
    if ((sel & 2) == 0) return b;
    return how == 0 ? a | b : how == 1 ? a & b : how == 2 ? a ^ b : a ^ b ^ 1;
}
// Colours are "added" to a sub screen without layers and to black: the picture stays as it is. SMT II's maps are set up like this.
static int mathNone() { return sceneOn == 0 && (ppu[0x31] & 128) == 0 && (fixedCol[0] & 0xFFFE) == 0 && ((ppu[0x30] & 2) != 0 ? (ppu[0x2D] & 31) == 0 : (ppu[0x31] & 64) == 0) ? 1 : 0; }
// Do the window settings do the same to the whole line? 0: nothing is hidden, 1: everything is, -1: it depends on the column
static int hiddenAll(int layer) {
    int one = ppu[0x26] | ppu[0x27] << 8 | ppu[0x28] << 16 | ppu[0x29] << 24, two = ppu[0x23 + (layer >> 1)] | (layer == 4 ? ppu[0x2B] : ppu[0x2A]) << 8 | 1 << 16, i, x;
    if (winKey[layer * 3] == one && winKey[layer * 3 + 1] == two) return winKey[layer * 3 + 2];
    int all = hidden(layer, 0), first = all;
    for (i = 0; i < 4; i++) { x = ppu[0x26 + i] + (i & 1); if (x < 256 && hidden(layer, x) != first) all = -1; }
    winKey[layer * 3] = one; winKey[layer * 3 + 1] = two; winKey[layer * 3 + 2] = all; return all;
}
static void objPlot(int pr, int dst, int math) {
    for (int x = objFrom; x < objTo; x++) {
        if (cellNot != 0 && (cellNot >> (x >> 3) & 1) != 0) { x += 7; continue; }
        int o = objLine[x], m = math != 0 && (o & 64) != 0 ? 1 : 0;
        if (o == 0 || (o >> 8 & 3) != pr || (fxUsed != 0 && hidden(4, x) != 0)) continue;
        if (idxOn != 0 && dst >= 0) {   // the same three ways
            if (m != 0 && splitRow != 0 && (o & 8192) == 0) { lineIdx[(dst & 65535) + x] = (u8)o; lineInk |= 1; }
            else if (splitRow != 0 && pr == 3 && (o & 4096) == 0) { lineIdx[dst - 65536 + x] = (u8)o; planeUsed = planeUsed | 4; lineInk |= 4; }
            else { lineIdx[dst + x] = (u8)o; mixHit |= m; }
            continue;
        }
        if (m != 0 && dst >= 0 && ((splitRow != 0 && (o & 8192) == 0) || (sceneRow != 0 && subLine[x] == 0))) { planes[(dst & 65535) + x] = (u16)pal[o & 255]; lineInk |= 1; }   // see-through over the 3D view: plane 0, which the app blends. The bar stays where it is in the stack: under the letters
        else if (splitRow != 0 && dst >= 0 && pr == 3 && (o & 4096) == 0) { plot(dst - 65536, x, pal[o & 255], 0); planeUsed = planeUsed | 4; lineInk |= 4; }   // people and demons apart from the frames
        else plot(dst, x, pal[o & 255], m);
    }
}
// One step of the priority stack. Layers 0-3 are backgrounds, 4 is sprites.
static void step(int layer, int prio, int plane, int bpp, int palBase, int y, int objUsed, int sub) {
    int on = sub != 0 ? ppu[0x2D] : ppu[0x2C];
    if ((on >> layer & 1) == 0 || (layer == 4 && (objUsed >> prio & 1) == 0)) return;
    if ((sceneRow | splitRow) != 0 && plane == 0) plane = 1;
    if (flatRow != 0) plane = 3;
    if (splitOn != 0 && layer == 2 && y >= 115 && viewMode == 1 && (ppu[5] & 7) == 1) plane = 3;   // when much is going on the games change to the panel's mode some rows late: its frames are frames there too
    int dst = sub != 0 ? -1 : plane * 65536 + y * 256, math = sub != 0 ? 0 : mathMask >> layer & 1;
    if (layer == 1 && prio == 0 && subHid != 0) math = 0;
    if (splitOn == 2 && splitRow != 0 && layer == 1 && prio == 1 && sub == 0 && y < 25) dst = 3 * 65536 - 32 * 256 + y * 256;   // game 1's enemy icons
    int ring = ringOff == 0 && cellNot == 0 && layer < 3 && sceneRow == 0 && (ppu[5] & 7) == 1 && palClock == ringClock ? 1 : 0;
    if (sub == 0) { planeUsed = planeUsed | 1 << plane; if (ring == 0 || ppu[6] > 15) lineInk |= 1 << plane; }
    int size = layer < 4 && (ppu[6] >> layer & 1) != 0 ? (ppu[6] >> 4) + 1 : 1, win = (sub != 0 ? ppu[0x2F] : ppu[0x2E]) >> layer & 1;
    if (win != 0) { win = hiddenAll(layer); if (sub == 0) lineInk |= 1 << plane; if (win == 1) return; if (win != 0) win = 1; }
    if (sub != 0 && (ring == 0 || size > 1 || win != 0)) subMark = -1;
    fxUsed = win;
    if (layer == 4) objPlot(prio, dst, math);
    else if (size > 1 || win != 0) {
        for (int x = 0; x < 256; x++) fxLine[x] = 0;
        if (size == 1 && ring != 0) {   // a window cuts the layer: from the store of tiles, and in stretches instead of asking for each pixel
            ringLine(layer, bpp, prio, y, -2, 0);
            for (int x = 0, e; x < 256; x = e) {
                int off = hidden(layer, x), i; e = 256;
                for (i = 0; i < 4; i++) { int b = ppu[0x26 + i] + (i & 1); if (b > x && b < e) e = b; }
                if (off != 0) continue;
                if (dst >= 0 && math == 0) { for (i = x; i < e; i++) if (fxLine[i] != 0) planes[dst + i] = (u16)fxLine[i]; }
                else for (i = x; i < e; i++) if (fxLine[i] != 0) plot(dst, i, fxLine[i], math);
            }
            return;
        }
        if (bpp == 7) m7Line(y - y % size, -2, 0); else bgLine(layer, bpp, prio, palBase, y - y % size, -2, 0);
        for (int x0 = 0; x0 < 256; x0 += size) {   // a block at a time: a division for each pixel costs the 3DS more than all the rest
            int c = fxLine[x0], end = x0 + size > 256 ? 256 : x0 + size;
            if (c != 0) for (int x = x0; x < end; x++) if (win == 0 || hidden(layer, x) == 0) plot(dst, x, c, math);
        }
    }
    else if (bpp == 7) m7Line(y, dst, math);
    else if (ring != 0) ringLine(layer, bpp, prio, y, dst, math);
    else bgLine(layer, bpp, prio, palBase, y, dst, math);
}
static void stack(int y, int obj, int sub) {
    int mode = ppu[5] & 7;
    if (mode == 7) {
        step(4, 0, 0, 4, 0, y, obj, sub); step(0, 0, 0, 7, 0, y, obj, sub);
        step(4, 1, 1, 4, 0, y, obj, sub); step(4, 2, 2, 4, 0, y, obj, sub); step(4, 3, 3, 4, 0, y, obj, sub); return;
    }
    if (mode == 0) {
        step(3, 0, 0, 2, 96, y, obj, sub); step(2, 0, 0, 2, 64, y, obj, sub); step(4, 0, 0, 4, 0, y, obj, sub); step(3, 1, 0, 2, 96, y, obj, sub);
        step(2, 1, 0, 2, 64, y, obj, sub); step(4, 1, 0, 4, 0, y, obj, sub); step(1, 0, 1, 2, 32, y, obj, sub); step(0, 0, 1, 2, 0, y, obj, sub);
        step(4, 2, 2, 4, 0, y, obj, sub); step(1, 1, 2, 2, 32, y, obj, sub); step(0, 1, 2, 2, 0, y, obj, sub); step(4, 3, 3, 4, 0, y, obj, sub); return;
    }
    if (mode == 1) {
        int top = ppu[5] >> 3 & 1;
        step(2, 0, 0, 2, 0, y, obj, sub); step(4, 0, 0, 4, 0, y, obj, sub); if (top == 0) step(2, 1, 0, 2, 0, y, obj, sub);
        step(4, 1, 0, 4, 0, y, obj, sub); step(1, 0, 1, 4, 0, y, obj, sub); step(0, 0, 1, 4, 0, y, obj, sub); step(4, 2, 2, 4, 0, y, obj, sub);
        step(1, 1, 2, 4, 0, y, obj, sub); step(0, 1, 2, 4, 0, y, obj, sub); step(4, 3, 3, 4, 0, y, obj, sub); if (top != 0) step(2, 1, 3, 2, 0, y, obj, sub);
        return;
    }
    int b0 = mode == 3 || mode == 4 ? 8 : 4, b1 = mode == 2 || mode == 3 ? 4 : 2;   // modes 2-6, without per-column offsets. 5 and 6 are drawn by wideLine
    step(1, 0, 0, b1, 0, y, obj, sub); step(4, 0, 0, 4, 0, y, obj, sub); step(0, 0, 1, b0, 0, y, obj, sub); step(4, 1, 1, 4, 0, y, obj, sub);
    step(1, 1, 2, b1, 0, y, obj, sub); step(4, 2, 2, 4, 0, y, obj, sub); step(0, 1, 2, b0, 0, y, obj, sub); step(4, 3, 3, 4, 0, y, obj, sub);
}
// ---- Modes 5 and 6: 512 columns. Even columns come from the sub screen, odd ones from the main screen ----
// The finished line has no depth: plane 0 holds the left 256 columns, plane 1 the right 256. bright[] marks it with bit 4.
static void widePut(int y, int h, int c, int layer) {
    if (h < 0 || h > 511 || (((h & 1) != 0 ? ppu[0x2C] : ppu[0x2D]) >> layer & 1) == 0) return;
    planes[(h >> 8) * 65536 + y * 256 + (h & 255)] = (u16)c;
}
static void wideBg(int n, int bpp, int prio, int y) {
    int sc = ppu[7 + n], map = (sc & 0xFC) << 9, ts = 3 + (ppu[5] >> (4 + n) & 1);
    int chr = (ppu[0x0B] >> (n * 4) & 15) << 13;
    int sx = hofs[n] & 1023, sy = (y + 1 + vofs[n]) & 1023, ty = sy >> ts, col = sx >> 3, fine = sy & ((1 << ts) - 1);
    int rowBase = map + ((ty & 31) << 6) + ((sc & 2) != 0 && (ty & 32) != 0 ? ((sc & 1) != 0 ? 4096 : 2048) : 0);
    for (int h = -(sx & 7) * 2; h < 512; h += 16, col++) {
        int e = (rowBase + ((col & 31) << 1) + ((sc & 1) != 0 && (col & 32) != 0 ? 2048 : 0)) & 65535, hi = vram[(e + 1) & 65535];
        if ((hi >> 5 & 1) != prio) continue;
        int fy = (hi & 128) != 0 ? (1 << ts) - 1 - fine : fine, pb = (hi >> 2 & 7) << bpp, m = (hi & 64) != 0 ? 256 : 0;
        for (int half = 0; half < 2; half++) {   // an entry is always two 8-column tiles wide
            int tile = ((vram[e] | (hi & 3) << 8) + (half ^ (hi >> 6 & 1)) + (fy >> 3) * 16) & 1023, a = (chr + tile * bpp * 8 + (fy & 7) * 2) & 65535;
            int px = spread[m + vram[a]] | spread[m + vram[a + 1]] << 1;
            if (bpp == 4) px = px | spread[m + vram[(a + 16) & 65535]] << 2 | spread[m + vram[(a + 17) & 65535]] << 3;
            if (px == 0) continue;
            for (int i = 0; i < 8; i++) { int c = px >> (28 - i * 4) & 15; if (c != 0) widePut(y, h + half * 8 + i, pal[pb + c], n); }
        }
    }
}
static void wideObj(int y, int pr) {
    for (int x = 0; x < 256; x++) { int o = objLine[x]; if (o != 0 && o >> 8 == pr) { widePut(y, x * 2, pal[o & 255], 4); widePut(y, x * 2 + 1, pal[o & 255], 4); } }
}
static void wideLine(int y, int obj) {
    int two = (ppu[5] & 7) == 5 ? 1 : 0;   // mode 6 has only one layer
    for (int i = 0; i < 256; i++) { planes[y * 256 + i] = (u16)pal[0]; planes[65536 + y * 256 + i] = (u16)pal[0]; }
    planeUsed = planeUsed | 3;
    if (two != 0) wideBg(1, 2, 0, y);
    if ((obj & 1) != 0) wideObj(y, 0);
    wideBg(0, 4, 0, y);
    if ((obj & 2) != 0) wideObj(y, 1);
    if (two != 0) wideBg(1, 2, 1, y);
    if ((obj & 4) != 0) wideObj(y, 2);
    wideBg(0, 4, 1, y);
    if ((obj & 8) != 0) wideObj(y, 3);
}
static void drawLine(int y) {
    int cg = ppu[0x31], obj = 0, back, i, p, m = ppu[0x30] >> 4 & 3;
    if (ringGen != drawGen) ringAnew();
    clearPlanes(y, lineClean[y] | (sceneOn == 0 && splitOn == 0 && bright[y] != 0 && bright[y] < 16 ? 1 : 0)); lineClean[y] = 0; lineInk = 0; int lineWas = lineBack[y]; lineBack[y] = 0; objMath = 0; palUsed = 1;   // the lowest one is about to be filled
    sceneRow = sceneOn != 0 && y >= 7 && y < 119 ? 1 : 0;
    splitRow = splitOn != 0 && y < 119 && (ppu[5] & 7) == 1 ? 1 : 0;
    if (splitRow != 0 && y < 32) { clearPlanes(224 + y, 0); planeUsed = planeUsed | 1; }
    if (y == 60 && viewMode != (ppu[5] & 7)) { viewMode = ppu[5] & 7; drawGen++; }
    flatRow = y >= (splitOn != 0 ? 115 : 119) && viewMode == 1 && (ppu[5] & 7) == 0 ? 1 : 0;   // the party list under a view: level with the screen in 3D, or text boxes over both would be split
    if (bright[y] == 0) return;
    if (((ppu[0x2C] | ppu[0x2D]) & 16) != 0 && objSig[y] != 0) obj = objEval(y);   // 0: no sprite touches this line
    if (bright[y] > 15) { palUsed = 65535; usesAll(); wideLine(y, obj); return; }
    // Bits 4-5 of the colour select register: 0 = always, 3 = never. Window-limited settings are treated as always.
    mathMask = m == 3 ? 0 : cg & 63; if (mathNone() != 0) mathMask = mathMask & 16; mathAdd = (cg & 128) == 0 ? 1 : 0; mathHalf = cg >> 6 & 1; subOn = ppu[0x30] >> 1 & 1;
    mathFlat = mathAdd != 0 && (fixedCol[0] & 0xFFFE) == 0 && (subOn != 0 || mathHalf == 0) ? 1 : 0;
    subHid = 0; subLate = 0;
    // The sub screen only matters if something on this line can blend with it.
    if ((mathMask & 32) != 0 || (mathMask & ppu[0x2C] & 15) != 0 || ((mathMask & ppu[0x2C] & 16) != 0 && objMath != 0)) {
        subHid = subOn != 0 && mathFlat != 0 && sceneRow == 0 && (mathMask & 45) == 0 && (ppu[5] & 7) == 1 && (ppu[0x2D] & 31) == 1 && (ppu[0x2C] & 1) != 0 && (ppu[6] < 16 || (ppu[6] & 3) == 0) && ((ppu[0x2E] | ppu[0x2F]) & 1) * hiddenAll(0) == 0 ? 1 : 0;
        if (subHid != 0 && objMath == 0) { if (ringOff == 0 && palClock == ringClock) subLate = 1; else subRear(y); }
        else {
            for (i = 0; i < 32; i++) if ((subTidy >> i & 1) == 0) for (p = i * 8; p < i * 8 + 8; p++) subLine[p] = 0;
            subMark = 0;
            if (subOn != 0) stack(y, obj, 1);
            subTidy = ~subMark;
        }
        if (sceneRow != 0) for (i = 0; i < 256; i++) sceneMist[(y - 7) * 256 + i] = (u16)subLine[i];
    }
    memoC = -1;
    back = pal[0];
    p = (splitRow != 0 ? 65536 : 0) + y * 256;
    if (sceneRow == 0) { if ((mathMask & 32) != 0) for (i = 0; i < 256; i++) planes[p + i] = (u16)shade(back, i); else if (idxOn != 0) idxClear(y, p); else if (splitOn != 0 || sceneOn != 0 || lineWas != (back | 65536)) rowFill(p, back); }
    planeUsed = planeUsed | 1 | splitRow << 1; lineInk |= splitRow << 1;
    stack(y, obj, 0);
    if (wildPic != 0 && y >= 11 && y < 114) wildPaint(y);
    if (roll == 1 || roll == 2) rollDraw(y);
    if (wildPic == 0 && roll == 0 && sceneOn == 0) { lineClean[y] = 14 & ~lineInk; if ((lineInk & 1) == 0 && splitRow == 0 && sceneRow == 0 && (mathMask & 32) == 0 && ringOff == 0) lineBack[y] = back | 65536; }
}
// What the sprites put on each line, as a sum over those that touch it. Lines whose sum stays the same need no redrawing for them.
static void objSums() {
    int sz = ppu[1] >> 5, small = sz < 3 ? 8 : sz < 5 ? 16 : 32, large = sz == 0 ? 16 : sz == 1 || sz == 3 ? 32 : 64, n, i;
    for (i = 0; i < 256; i++) objSig[i] = 0;
    for (n = 0; n < 128; n++) {
        int ex = oam[512 + (n >> 2)] >> ((n & 3) * 2) & 3, h = (ex & 2) != 0 ? large : small, y = oam[n * 4 + 1];
        int s = (oam[n * 4] | y << 8 | oam[n * 4 + 2] << 16 | oam[n * 4 + 3] << 24) * 31 + ex * 7919 + n;
        if (barIs(n) != 0) h += 3;
        for (i = 0; i < h; i++) { int l = (y + i) & 255; objSig[l] = objSig[l] * 16777619 + s; }
    }
    objSeen = oamGen; objSel = ppu[1];
}
// Has video memory that this line was drawn from changed? Changes are kept as marks for 256 bytes each. The marks made between two
// looks at any line share one of 32 places; a line that has not looked for longer than that is drawn anew.
static int vramSame(int y) {
    int same = 1, e, i;
    if (vramNew != 0) { vramNew = 0; vramEpoch++; for (i = 0; i < 8; i++) vramMask[(vramEpoch & 31) * 8 + i] = 0; }
    if (lineEpoch[y] == vramEpoch) return 1;
    if (vramEpoch - lineEpoch[y] > 30) same = 0;
    else for (e = lineEpoch[y]; e < vramEpoch; e++) for (i = 0; i < 8; i++) if ((vramMask[(e & 31) * 8 + i] & lineDep[y * 8 + i]) != 0) same = 0;
    lineEpoch[y] = vramEpoch;
    return same;
}
// Is everything that this line shows of the corridor layer left to the 3D view? In the columns of sceneApart, of the second half of the layer, something is not.
static int sceneCovers() {
    int i, from = (hofs[1] & 511) >> 3;
    if (sceneOn == 2) return 1;
    if (sceneFull == 0 || (vofs[1] & 1023) != 248) return 0;
    if (sceneApart != 0) for (i = 0; i < ((hofs[1] & 7) != 0 ? 33 : 32); i++) if (((from + i) & 32) != 0 && (sceneApart >> ((from + i) & 31) & 1) != 0) return 0;
    return 1;
}
// The corridor layer goes on below the view, but with empty tiles. Is all of its row at this line the same empty tile? Then it may slide without the line being drawn again,
// as it does in every picture while the player turns. A change of the row or of the tile is noticed by vramSame, as for any line.
static int rowPlain(int y) {
    int sc = ppu[8], ty = ((y + 1 + vofs[1]) & 1023) >> 3, at = ((sc & 0xFC) << 9) + ((ty & 31) << 6) + ((sc & 2) != 0 && (ty & 32) != 0 ? ((sc & 1) != 0 ? 4096 : 2048) : 0), i, k, a, size = (ppu[5] & 7) == 0 ? 16 : 32, tag = (at << 4 | ppu[0x0B] >> 4) << 1 | (ppu[5] & 1);
    if ((ppu[5] & 0x26) != 0) return 0;
    if (tag == plainTag && plainSeen == vramEpoch) return plainIs;
    plainTag = tag; plainSeen = vramEpoch; plainIs = 0; at = at & 65535;
    for (k = 0; k < ((sc & 1) != 0 ? 2 : 1); k++) for (i = 0; i < 64; i += 2) { a = (at + k * 2048 + i) & 65535; if (vram[a] != vram[at] || vram[a + 1] != vram[at + 1]) return 0; }
    a = ((ppu[0x0B] >> 4 & 15) << 13) + (vram[at] | (vram[at + 1] & 3) << 8) * size;
    for (i = 0; i < size; i++) if (vram[(a + i) & 65535] != 0) return 0;
    plainIs = 1; return 1;
}
// Returns 1 when nothing that affects this line has changed since it was last drawn.
static int sameLine(int y) {
    int same = 1, i, m7 = (ppu[5] & 7) == 7 ? 65535 : 0;
    if (oamGen != objSeen || ppu[1] != objSel) objSums();
    int fits = 1; vramOk = vramSame(y); wasObj = lineObj[y];
    if (vramOk == 0) same = 0;
    if (lineObj[y] != objSig[y]) { same = 0; lineObj[y] = objSig[y]; }
    now[0] = drawGen; now[1] = ppu[1] | ppu[5] << 8 | ppu[7] << 16 | ppu[8] << 24; now[2] = ppu[9] | ppu[10] << 8 | ppu[11] << 16 | ppu[12] << 24;
    now[3] = ppu[0x1A] | ppu[0x2C] << 8 | ppu[0x2D] << 16 | ppu[0x30] << 24; now[4] = ppu[0x31] | fixedCol[0] << 8 | (bright[y] == 0 ? 1 << 24 : 0);
    for (i = 0; i < 4; i++) { now[5 + i] = (hofs[i] & 1023) | (vofs[i] & 1023) << 16; now[9 + i] = (m7r[i * 2] & m7) | (m7r[i * 2 + 1] & m7) << 16; }
    if (sceneOn != 0) {
        if (y >= 7 && y < 119) { if (sceneCovers() != 0) { now[0] = ~drawGen; now[6] = 0; } else now[0] = drawGen ^ (sceneGen & 1023) << 20; }
        else if (rowPlain(y) != 0) now[6] = -1;
    } else if (rowPlain(y) != 0) now[6] = -1;   // also under pictures that slide
    now[13] = ppu[6] > 15 ? ppu[6] : 0; now[14] = 0; now[15] = 0;
    if ((ppu[0x2E] | ppu[0x2F]) != 0) {
        now[13] = now[13] | ppu[0x23] << 8 | ppu[0x24] << 16 | ppu[0x25] << 24; now[14] = ppu[0x26] | ppu[0x27] << 8 | ppu[0x28] << 16 | ppu[0x29] << 24;
        now[15] = ppu[0x2A] | ppu[0x2B] << 8 | ppu[0x2E] << 16 | ppu[0x2F] << 24;
    }
    for (i = 0; i < 16; i++) if (lineState[y * 16 + i] != now[i]) { same = 0; fits = 0; lineState[y * 16 + i] = now[i]; }
    palOnly = same; objOnly = fits;
    if (same != 0 && lineStamp[y] != palClock) for (i = 0; i < 16; i++) if ((linePal[y] >> i & 1) != 0 && palStamp[i] > lineStamp[y] && palHash[i] != lineHash[y * 16 + i]) same = 0;   // game 2 sets the same colours anew from line to line in every picture
    lineStamp[y] = palClock;
    return same;
}
// Flicker: the games fake transparency and shadows by showing a sprite in every second picture only. So when nothing but sprites has changed, the line
// as it was is put aside (altPix and the numbers with it), and if the line put aside before is the one wanted now, the two change places.
static int flip(int y) {
    int i, k, hit = altGood[y] != 0 && altObj[y] == lineObj[y] ? 1 : 0, rows = y < 32 && splitOn != 0 ? 2 : 1, mist = sceneOn != 0 && y >= 7 && y < 119 ? 1 : 0;
    if (objOnly == 0 || roll == 1 || roll == 2 || wildPic != 0 || bright[y] == 0 || bright[y] > 15) return 0;
    for (i = 0; i < 16 && hit != 0; i++) if (altState[y * 16 + i] != lineState[y * 16 + i] || ((altPal[y] >> i & 1) != 0 && altHash[y * 16 + i] != palHash[i])) hit = 0;
    if (hit != 0 && altEpoch[y] != vramEpoch) {
        if (vramEpoch - altEpoch[y] > 30) hit = 0;
        else for (k = altEpoch[y]; k < vramEpoch; k++) for (i = 0; i < 8; i++) if ((vramMask[(k & 31) * 8 + i] & altDep[y * 8 + i]) != 0) hit = 0;
    }
    if (hit == 0 && vramOk == 0) return 0;
    rowsFlip(y, rows, hit, vramOk, mist);
    if (vramOk != 0 || hit != 0) {
        for (i = 0; i < 8; i++) { k = lineDep[y * 8 + i]; if (hit != 0) lineDep[y * 8 + i] = altDep[y * 8 + i]; if (vramOk != 0) altDep[y * 8 + i] = k; }
        for (i = 0; i < 16; i++) { k = lineHash[y * 16 + i]; if (hit != 0) lineHash[y * 16 + i] = altHash[y * 16 + i]; if (vramOk != 0) { altHash[y * 16 + i] = k; altState[y * 16 + i] = lineState[y * 16 + i]; } }
        k = linePlanes[y]; if (hit != 0) linePlanes[y] = altPlanes[y]; if (vramOk != 0) altPlanes[y] = k;
        k = linePal[y]; if (hit != 0) linePal[y] = altPal[y]; if (vramOk != 0) { altPal[y] = k; altObj[y] = wasObj; altEpoch[y] = vramEpoch; altGood[y] = 1; }
    }
    if (hit != 0) { idxGood[y] = 0; lineFew[y] = 0; }
    return hit;
}
// Test support: a line said to be unchanged is drawn all the same and compared.
static void testLine(int y) {
    int i, p, bad = 0;
    for (p = 0; p < 4; p++) for (i = 0; i < 256; i++) lineOld[p * 256 + i] = planes[p * 65536 + y * 256 + i];
    if (y < 32) for (p = 0; p < 4; p++) for (i = 0; i < 256; i++) lineOld[1024 + p * 256 + i] = planes[p * 65536 + (224 + y) * 256 + i];
    planeUsed = 0; prioSeen[0] = -1; prioSeen[1] = -1; prioSeen[2] = -1; prioSeen[3] = -1;
    ringOff = 1; p = lineClean[y]; i = lineBack[y]; lineClean[y] = 0; lineBack[y] = 0; drawLine(y); lineClean[y] = p; lineBack[y] = i; ringOff = 0; lineTests++;
    if (planeUsed != linePlanes[y]) bad = 1;
    for (p = 0; p < 4; p++) for (i = 0; i < 256; i++) if (lineOld[p * 256 + i] != planes[p * 65536 + y * 256 + i]) bad = 1;
    if (y < 32) for (p = 0; p < 4; p++) for (i = 0; i < 256; i++) if (lineOld[1024 + p * 256 + i] != planes[p * 65536 + (224 + y) * 256 + i]) bad = 1;
    lineBad += bad;
}
// Mosaic: the lines of a block of rows are all drawn from its first row. Is line y the same as the one above it, which this picture has just seen to?
static int mosaicSame(int y) {
    int size = (ppu[6] >> 4) + 1, i;
    if (size == 1 || y % size == 0 || ((ppu[0x2C] | ppu[0x2D]) & 15 & ~ppu[6]) != 0) return 0;   // every layer must take part
    if (bright[y] == 0 || bright[y] > 15 || bright[y - 1] == 0 || y == 60 || y == 115 || y == 119 || (sceneOn != 0 && y < 120)) return 0;
    if (lineObj[y] != 0 || lineObj[y - 1] != 0 || lineStamp[y - 1] != palClock || lineEpoch[y - 1] != vramEpoch) return 0;   // no sprites, and no colours or tiles changed in between
    for (i = 0; i < 16; i++) if (lineState[y * 16 + i] != lineState[y * 16 + i - 16]) return 0;
    return 1;
}
static void mosaicCopy(int y) {
    int p, i;
    for (p = 0; p < 4; p++) for (i = 0; i < 256; i++) planes[p * 65536 + y * 256 + i] = planes[p * 65536 + y * 256 - 256 + i];
    if (y < 32) for (p = 0; p < 4; p++) for (i = 0; i < 256; i++) planes[p * 65536 + (224 + y) * 256 + i] = planes[p * 65536 + (223 + y) * 256 + i];
    for (i = 0; i < 8; i++) lineDep[y * 8 + i] = lineDep[y * 8 - 8 + i];
    for (i = 0; i < 16; i++) lineHash[y * 16 + i] = palHash[i];
    linePlanes[y] = linePlanes[y - 1]; linePal[y] = linePal[y - 1]; idxGood[y] = 0;
}
// ---- Fades: when nothing but colours has changed, a line is not drawn again. The first time it is drawn with the numbers of the colours in
// place of the colours, and these are kept in lineIdx (0: nothing there, 16: the backdrop, as no layer can show the first colour of a group). ----
static int mathFree(int y) {   // nothing on this line is mixed with other colours. Of the sprites only those with the last four groups of colours can be, and linePal knows whether there are any
    int apart = splitOn != 0 && sceneOn == 0 && y < 119 && (ppu[5] & 7) == 1 ? 1 : 0;   // there objPlot leaves the mixing to the app, except for the bar: mixHit
    int mask = (ppu[0x30] >> 4 & 3) == 3 ? 0 : ppu[0x31] & ((linePal[y] & 0xF000) != 0 && apart == 0 ? 63 : 47);
    return mathNone() != 0 || ((mask & 32) == 0 && (mask & ppu[0x2C] & 31) == 0) ? 1 : 0;
}
static int idxRows(int y) { return y < 32 && splitOn != 0 && (ppu[5] & 7) == 1 ? 2 : 1; }   // the first rows have a second part under the picture
static void idxDraw(int y) {
    int i, p, r, v, rows = idxRows(y);
    idxOn = (ppu[5] & 7) == 1 && sceneOn == 0 && roll == 0 && wildPic == 0 && (ppu[0x2C] & ppu[0x2E] & 31) == 0 && (ppu[6] < 16 || (ppu[6] & 7) == 0) ? 1 : 0;
    planeUsed = 0; for (i = 0; i < 4; i++) prioSeen[i] = -1;
    for (i = 0; i < 8; i++) pageHit[i] = 0;
    if (idxOn == 0) for (i = 0; i < 256; i++) { palKeep[i] = pal[i]; pal[i] = i << 1 | 1; }
    m7At = -1; lineDraws++; ringOff = 1; drawLine(y); ringOff = 0; m7At = -1;
    if (idxOn == 0) for (i = 0; i < 256; i++) pal[i] = palKeep[i];
    for (i = 0; i < 8; i++) lineDep[y * 8 + i] = pageHit[i];
    linePlanes[y] = planeUsed; linePal[y] = palUsed; memoC = -1;
    if (idxOn == 0) for (r = 0; r < rows; r++) for (p = 0; p < 4; p++) if ((planeUsed >> p & 1) != 0) {
        int at = p * 65536 + (y + r * 224) * 256;
        for (i = 0; i < 256; i++) { v = planes[at + i]; lineIdx[at + i] = (u8)(v == 1 ? 16 : v >> 1); }
    }
    idxOn = 0; idxGood[y] = 1; recolClock = -1;   // after a quick load the clock may show the same number for other colours
}
static int palFew(int y) {   // in mode 1 with one or two groups of colours changed, a line from the store of tiles is quicker than numbers for colours; for fades it is not
    int i, few = 0;
    if ((ppu[5] & 7) != 1 || sceneOn != 0 || ringOff != 0) return 0;
    for (i = 0; i < 16; i++) if ((linePal[y] >> i & 1) != 0 && palHash[i] != lineHash[y * 16 + i]) few++;
    return few < 3 ? 1 : 0;
}
static void recolour(int y) {
    int i, p, r, rows = idxRows(y); lineBack[y] = 0;
    if (recolClock != palClock) { recolClock = palClock; for (i = 0; i < 256; i++) recol[i] = (u16)pal[i]; recol[0] = 0; recol[16] = (u16)pal[0]; }
    for (r = 0; r < rows; r++) for (p = 0; p < 4; p++) if ((linePlanes[y] >> p & 1) != 0) {
        int at = p * 65536 + (y + r * 224) * 256;
        rowRecol(at);
    }
    for (i = 0; i < 16; i++) lineHash[y * 16 + i] = palHash[i];
}
static void cellLook(int n, int bpp, int y) {   // as bgLine goes along the line
    int sc = ppu[7 + n], map = (sc & 0xFC) << 9, big = ppu[5] >> (4 + n) & 1, ts = 3 + big, chr = (ppu[0x0B + (n >> 1)] >> ((n & 1) * 4) & 15) << 13;
    int sx = hofs[n] & 1023, sy = (y + 1 + vofs[n]) & 1023, ty = sy >> ts, col = sx >> 3, fine = sy & ((1 << ts) - 1);
    int rowBase = map + ((ty & 31) << 6) + ((sc & 2) != 0 && (ty & 32) != 0 ? ((sc & 1) != 0 ? 4096 : 2048) : 0);
    int all = cellBits, key = rowBase | (fine >> 3) << 20 | n << 24 | bpp << 26, key2 = sx | chr << 10;   // the same for all lines of a row of tiles
    if (cellKey[n * 4] == key && cellKey[n * 4 + 1] == key2 && cellKey[n * 4 + 2] == cellSince && cellKey[n * 4 + 3] == vramEpoch) { cellBits = all | cellSeen[n]; return; }
    cellBits = 0;
    for (int x = -(sx & 7); x < 256; x += 8, col++) {
        int tx = col >> big, e = (rowBase + ((tx & 31) << 1) + ((sc & 1) != 0 && (tx & 32) != 0 ? 2048 : 0)) & 65535;
        if (vramFine[e >> 5] >= cellSince) { cellMark(x); continue; }   // another tile may lie there now
        int hi = vram[(e + 1) & 65535], tile = vram[e] | (hi & 3) << 8, fy = (hi & 128) != 0 ? (1 << ts) - 1 - fine : fine;
        if (big != 0) { int right = (col & 1) ^ (hi >> 6 & 1); tile = (tile + right + (fy >> 3) * 16) & 1023; }
        if (vramFine[((chr + tile * bpp * 8 + (fy & 7) * 2) & 65535) >> 5] >= cellSince) cellMark(x);
    }
    cellKey[n * 4] = key; cellKey[n * 4 + 1] = key2; cellKey[n * 4 + 2] = cellSince; cellKey[n * 4 + 3] = vramEpoch; cellSeen[n] = cellBits; cellBits |= all;
}
static int cellObjs() {   // has the picture of any sprite tile changed since then?
    int i, sel = ppu[1], base0 = (sel & 7) << 14, two = base0 + (((sel >> 3 & 3) + 1) << 13);
    if (cellObjAt == vramEpoch && cellObjSince == cellSince && cellObjSel == sel) return cellObj;
    cellObjAt = vramEpoch; cellObjSince = cellSince; cellObjSel = sel; cellObj = 0;
    for (i = 0; i < 256; i++) if (vramFine[((base0 & 65535) >> 5) + i & 2047] >= cellSince || vramFine[((two & 65535) >> 5) + i & 2047] >= cellSince) cellObj = 1;
    return cellObj;
}
// Returns 0 if the line has to be drawn as a whole, 1 if it is done, 2 if nothing on it looks any different.
static int cellLine(int y, int since) {
    int i, p, r, x, obj = 0, on = ppu[0x2C], at;
    if ((ppu[5] & 7) != 1 || sceneOn != 0 || roll == 1 || roll == 2 || wildPic != 0 || bright[y] == 0 || bright[y] > 15 || viewMode != 1 || mathFree(y) == 0) return 0;
    if (ppu[6] > 15 && (ppu[6] & 7) != 0) return 0;   // mosaic
    for (i = 0; i < 16; i++) if ((linePal[y] >> i & 1) != 0 && palHash[i] != lineHash[y * 16 + i]) return 0;     // colours have changed as well
    for (i = 0; i < 8; i++) pageHit[i] = 0;
    planeUsed = 0; palUsed = 1; objMath = 0; mathMask = (ppu[0x30] >> 4 & 3) == 3 ? 0 : ppu[0x31] & 16; mathAdd = 1; mathHalf = 0; memoC = -1; sceneRow = 0; splitRow = splitOn != 0 && y < 119 ? 1 : 0; flatRow = 0;
    cellBits = 0; cellSince = since; cellFind = 1; cellNot = 0;
    int seen = (on & 16) != 0 && objSig[y] != 0 ? cellObjs() : 0;   // no sprites on this line: nothing to evaluate
    if (seen != 0) obj = objEval(y);
    cellFind = 0;
    if ((on & 1) != 0) cellLook(0, 4, y); if ((on & 2) != 0) cellLook(1, 4, y); if ((on & 4) != 0) cellLook(2, 2, y);
    if (cellBits == 0) return 2;
    if ((on & 16) != 0 && objSig[y] != 0 && seen == 0) obj = objEval(y);
    if (objMath != 0 && mathNone() == 0) return 0;   // a see-through sprite has just taken shape here
    for (x = 0; x < 256; x += 8) if ((cellBits >> (x >> 3) & 1) != 0) {
        for (r = 0; r < (splitRow != 0 && y < 32 ? 2 : 1); r++) for (p = 0; p < 4; p++) { at = p * 65536 + (y + r * 224) * 256 + x; for (i = 0; i < 8; i++) planes[at + i] = 0; }
        at = (splitRow != 0 ? 65536 : 0) + y * 256 + x; for (i = 0; i < 8; i++) planes[at + i] = (u16)pal[0];
    }
    for (i = 0; i < 4; i++) prioSeen[i] = -1;
    if (mathMask != 0 && objMath != 0) for (i = 0; i < 256; i++) subLine[i] = 0;   // cellLine never uses the store, so subMark does not matter
    subHid = 0; subLate = 0;
    cellNot = ~cellBits; stack(y, obj, 0); cellNot = 0;
    for (i = 0; i < 8; i++) lineDep[y * 8 + i] |= pageHit[i];
    for (i = 0; i < 16; i++) lineHash[y * 16 + i] = palHash[i];
    linePlanes[y] |= planeUsed; linePal[y] |= palUsed; idxGood[y] = 0;
    return 1;
}
static void renderLine(int y) {
    int before = planeUsed, since = lineEpoch[y], part;
    int md = ppu[5] & 7;
    bright[y] = (u8)((ppu[0] & 128) != 0 || (ppu[0] & 15) == 0 ? 0 : (ppu[0] & 15) | (md == 5 || md == 6 ? 16 : 0));
    sceneBend[y] = vofs[1] & 255;
    if (y >= 7 && y < 119) sceneInk[y - 7] = pal[0x2F];
    if (sameLine(y) != 0 && roll != 1 && roll != 2) { if (lineTest != 0) testLine(y); planeUsed = before | linePlanes[y]; return; }
    lineNew[y]++;   // the app looks at a row again only when this has moved
    if (flip(y) != 0) { lineClean[y] = 0; lineBack[y] = 0; if (lineTest != 0) testLine(y); planeUsed = before | linePlanes[y]; return; }
    if (roll != 1 && roll != 2 && wildPic == 0 && mosaicSame(y) != 0) { mosaicCopy(y); lineClean[y] = 0; lineBack[y] = 0; if (lineTest != 0) testLine(y); planeUsed = before | linePlanes[y]; return; }
    if (palOnly != 0 && lineFew[y] >= 0 && roll != 1 && roll != 2 && (idxGood[y] != 0 || lineFew[y] != 0 || palFew(y) == 0) && bright[y] != 0 && bright[y] < 16 && wildPic == 0 && mathFree(y) != 0) {
        mixHit = 0; if (idxGood[y] == 0) idxDraw(y);
        if (mixHit == 0) { recolour(y); if (lineTest != 0) testLine(y); planeUsed = before | linePlanes[y]; return; }
        lineFew[y] = -1;   // something is mixed after all: not again until more than colours changes
    }
    if (objOnly != 0 && vramOk == 0 && wasObj == lineObj[y]) {
        part = cellLine(y, since); if (part != 2) { lineFew[y] = 0; lineClean[y] = 0; lineBack[y] = 0; }
        if (part != 0) { if (part == 2) lineNew[y]--; if (lineTest != 0) testLine(y); planeUsed = before | linePlanes[y]; return; }
    }
    idxGood[y] = 0; if (palOnly == 0) lineFew[y] = 0; else if (lineFew[y] == 0) lineFew[y] = 1;   // the second time in a row that only colours change it is worth keeping their numbers
    planeUsed = 0; prioSeen[0] = -1; prioSeen[1] = -1; prioSeen[2] = -1; prioSeen[3] = -1;
    for (md = 0; md < 8; md++) pageHit[md] = 0;
    lineDraws++; drawLine(y); for (md = 0; md < 8; md++) lineDep[y * 8 + md] = pageHit[md];
    linePlanes[y] = planeUsed; linePal[y] = palUsed; for (md = 0; md < 16; md++) lineHash[y * 16 + md] = palHash[md];
    if (lineTest != 0 && roll != 1 && roll != 2 && wildPic == 0) testLine(y);   // the plain way must give the same
    planeUsed = linePlanes[y] | before;
}
// ---- HDMA: per-line register writes from tables ----
static void hdmaInit() {
    for (int c = 0; c < 8; c++) {
        int r = c * 16; hdLive[c] = 0;
        if ((hdmaEn >> c & 1) == 0) continue;
        hdAddr[c] = dma[r + 2] | dma[r + 3] << 8; hdLoad(c); hdLive[c] = hdCount[c] != 0 ? 1 : 0;
    }
}
static void hdmaLine() {
    for (int c = 0; c < 8; c++) {
        if (hdLive[c] == 0 || (hdmaEn >> c & 1) == 0) continue;
        int r = c * 16, mode = dma[r] & 7, ind = dma[r] >> 6 & 1;
        if (hdDo[c] != 0) {
            int n = mode == 0 ? 1 : mode == 1 || mode == 2 || mode == 6 ? 2 : 4;
            for (int i = 0; i < n; i++) {
                int off = mode == 0 || mode == 2 || mode == 6 ? 0 : mode == 1 || mode == 5 ? i & 1 : mode == 4 ? i : i >> 1, v;
                if (ind != 0) { v = r8(dma[r + 7] << 16 | hdInd[c]); hdInd[c] = (hdInd[c] + 1) & 65535; }
                else { v = r8(dma[r + 4] << 16 | hdAddr[c]); hdAddr[c] = (hdAddr[c] + 1) & 65535; }
                ppuRaw(0x2100 + ((dma[r + 1] + off) & 255), v);
            }
        }
        hdCount[c] = (hdCount[c] - 1) & 255; hdDo[c] = hdCount[c] >> 7;
        if ((hdCount[c] & 127) == 0) { hdLoad(c); if (hdCount[c] == 0) hdLive[c] = 0; }
    }
}
static void lineDone(int line) {
    if (line == 0) { storyFrame(); sharedFrame(); hdmaInit(); return; }
    if (line == 1 && skipVideo == 0) { planeUsed = 0; m7At = -1; ringClock = palClock; }   // not at line 0: the host reads it just after the frame ends
    if (line < 225) { if ((ppu[0] & 128) == 0) hdmaLine(); if (skipVideo == 0) renderLine(line - 1); }
    if (line == 225 && skipVideo == 0) splitKeep();
}
// A long copy of the game's can run past the end of a picture and far into the next one. The app does not know yet whether it will show that one,
// and may be about to show the one before. So these lines wait: lineHold is set while the clock runs between two blocks, lineOwe counts the lines, and
// lineCatch draws them, or leaves them out, before the game goes on. Nothing can change in between.
static void lineCatch() { int i, n = lineOwe; lineOwe = 0; for (i = 1; i <= n; i++) lineDone(i); }
static void lineHook(int line) {
    if (line == 0 || line > 224) { if (lineOwe != 0) lineCatch(); }
    else if (lineHold != 0 && hdmaEn == 0 && lineOwe == line - 1) { lineOwe = line; return; }
    else if (lineOwe != 0) lineCatch();
    lineDone(line);
}
static void videoInit() {
    for (int i = 0; i < 256; i++) { int v = 0; for (int b = 0; b < 8; b++) if ((i >> b & 1) != 0) v = v | 1 << (b * 4); spread[i] = v; int w = 0; for (int b = 0; b < 8; b++) if ((i >> b & 1) != 0) w = w | 1 << (28 - b * 4); spread[256 + i] = w; }
    picGen = 1; oamGen = 1; fixedCol[0] = 1; bright[0] = 0; ppu[0] = 128;
}
