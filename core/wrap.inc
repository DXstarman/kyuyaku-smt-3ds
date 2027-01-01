// Lines of game 1's translation that are too long for the message box (C/C# common subset). The box holds 24 letters, and the texts are broken
// by hand; with a long name put in, some lines are longer, and the rest was printed beside the box and stayed there. The game collects a
// line at 0900 (a letter and its colour) and 0940 (the row above) and types it at its end. So the 25th letter is stopped at the door: the
// word it belongs to leaves the line, the game's own code ends the line (0393B4), and the word begins the next. All that must outlive this
// is on the game's stack, so quick saves are safe in between. The line breaks by hand that follow in the same sentence become spaces.
// wrapLess: for tests, a narrower box
static int wrapRow() { return (w2(0x980) - 0x3DC4) >> 6; }      // the line of the box; a fight's messages begin in its second one
static int wrapCode(int c) {      // 1 a line ends, 2 the page or the text ends or goes on elsewhere. Talks with demons have codes of their own; 8F is the translation's mark for a page
    if (c == 0xFF || c == 0x8F) return 2;
    if (wram[0xA3C] != 0) return c == 0xF0 ? 1 : c == 0xF1 || c == 0xE9 ? 2 : 0;
    return c == 0xF9 ? 1 : c == 0xFA || c == 0xD3 ? 2 : 0;
}
static int wrapLeft() {   // the line breaks up to the end of the page
    int p = (wram[0xC2] & 0x7F) << 15 | (w2(0xC0) & 0x7FFF), n = 0, i, c;
    for (i = 0; i < 200; i++) { c = rom[(p + i) & 0x1FFFFF]; c = wrapCode(c); if (c == 1) n++; if (c == 2) break; }
    return n;
}
static int wrapPull() { S = (S + 1) & 0xFFFF; return wram[S]; }
static int wrapPull2() { int v = wrapPull(); return v | wrapPull() << 8; }
static void wrapHook() {
    int c, n, k, i, v;
    if (PC == 0x0383A2) { wrapFlow = 0; return; }
    if (PC == 0x0383C4) {
        if (wrapFlow == 0) return;
        c = rom[((wram[0xC2] & 0x7F) << 15 | (w2(0xC0) & 0x7FFF)) & 0x1FFFFF]; k = wram[0xA33];
        n = wrapCode(c); if (n == 2) wrapFlow = 0;
        if (n != 1 || k == 0) return;
        v = memLetter(wram[0x900 + k - 2]);
        if (v == 46 || v == 33 || v == 63 || v == 58) { wrapFlow = 0; return; }   // . ! ? : end a sentence
        if (k >= 48 - wrapLess) return;                                                      // full: a good place for a break
        if (storyOn != 0 && memOpen == 2) memPut(10); memCmd = c;                         // "Recent memories" keeps the break
        set2(0xC0, w2(0xC0) + 1); wram[0xA2D] = 0xCF; if (v == 32) return;
        MX = 3; A = 0xCF; PC = 0x0383D8; return;
    }
    if (PC == 0x03FF19) {                                                             // the line has ended: on with the word
        for (i = 15; i >= 0; i--) wram[0xE00 + i] = (u8)wrapPull();
        k = wrapPull();
        for (i = k - 1; i >= 0; i--) { wram[0x900 + 2 * i] = (u8)wrapPull(); v = wrapPull(); wram[0x901 + 2 * i] = (u8)v; wram[0x940 + 2 * i] = 0xCF; wram[0x941 + 2 * i] = (u8)v; }
        DB = wrapPull(); setP(wrapPull()); Y = wrapPull2(); X = wrapPull2(); A = wrapPull2();
        set2(0x980, w2(0xA2F)); set2(0xA2F, w2(0xA2F) + (wram[0xA1C] << 5)); wram[0xA33] = (u8)(2 * k); wrapFlow = 1;
        PC = 0x038519; return;
    }
    if (PC != 0x038519 || wram[0xA33] < 48 - wrapLess || (w2(0xA1A) - 0x3DC4 & 63) != 0) return;
    c = memLetter(A & 0xFF); if (c == 0 || c == 32 || wrapRow() < 0 || (w2(0x980) - 0x3DC4 & 63) != 0 || wrapRow() + 1 + wrapLeft() > 6) return;
    n = wram[0xA33]; while (n > 0 && wram[0x900 + n - 2] != 0xCF) n -= 2;
    if (n == 0) return;                                                               // one word as long as the box
    k = (wram[0xA33] - n) >> 1;
    push16(A); push16(X); push16(Y); push8(getP()); push8(DB);
    for (i = 0; i < k; i++) { push8(wram[0x901 + n + 2 * i]); push8(wram[0x900 + n + 2 * i]); }
    push8(k); for (i = 0; i < 16; i++) push8(wram[0xE00 + i]);
    while (n > 0 && wram[0x900 + n - 2] == 0xCF) n -= 2;
    wram[0xA33] = (u8)n; DB = 3; MX = 3; push16(0xFF18); PC = 0x0393B4;
}
