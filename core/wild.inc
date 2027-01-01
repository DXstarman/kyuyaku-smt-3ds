// Wild Wasteland, the part in words (C/C# common subset): people of both games have one more thing to say, and things to find, about
// other games of the family. The words are in tools/wild/lines.txt. The games' own text and scripts stay as they are. When the reader
// comes to the end of such a message, it is sent on to the new pages, which lie in empty space of the running copy of the ROM, and from
// their end back again. A thing to find has a square of the map: the game's own code opens a message there, and the reader is sent to
// the pages at its first letter. wildText: see make.pl.
static int wildBase() { return romSize == 2097152 ? 0x1D2000 : 0x25D000; }
static int wildLong(int i) { return (wildText[i + 3] | wildText[i + 4] << 8) & 0x1FFF; }
static int wildOwn() { return optWild != 0 ? memSide[31] : 0; }                   // the Special items, a bit each: runtime/source/special.inc has their names
static int wildWord(int i) {
    int c = i < 4 ? 0x63657053 : i < 8 ? 0x006C6169 : i < 12 ? 0x6D657469 : 0x73;   // "Spec" "ial " "item" "s"
    c = c >> (i & 3) * 8 & 255;
    return c == 0 ? (romSize == 2097152 ? 0xCF : 0x51) : c < 97 ? c - 54 : c - 60;
}
// The pictures of the things to find: runtime/wild.bin (tools/wild/art), behind the end of the running copy of the ROM. For each eight bytes:
// place (3), width, height, left, top, number of colours; there the colours, two bytes each, and the picture, a byte for a point.
static int wildBin() { return romSize == 2097152 ? 0x21B000 : 0x298000; }
static void wildShow(int n) { if (wildPic != n) { wildPic = n; drawGen++; } }
static void wildPaint(int y) {   // row y of the picture, among the people and demons
    int b = wildBin(), p = b + wildPic * 8 - 8, at, w, h, c, r, i, k, o;
    if (wildArt == 0) return;
    at = rom[p] | rom[p + 1] << 8 | rom[p + 2] << 16; w = rom[p + 3]; h = rom[p + 4]; r = y - rom[p + 6]; c = rom[p + 7];
    if (r < 0 || r >= h || rom[p + 5] + w > 256 || at + c * 2 + w * h > 0x10000) return;
    k = b + at + c * 2 + r * w; o = 2 * 65536 + y * 256 + rom[p + 5];
    for (i = 0; i < w; i++) { int v = rom[k + i]; if (v != 0 && v < c) planes[o + i] = (u16)(rom[b + at + v * 2] | rom[b + at + v * 2 + 1] << 8); }
    planeUsed = planeUsed | 4;
}
static int wildWhen(int f) { return romSize != 2097152 || (f & 48) == 0 || flag1(0x2F) == (f >> 5 & 1) ? 1 : 0; }   // 16: only before the missiles, 32: only after them
static void wildInit() {
    int i = romSize == 2097152 ? 0 : wildTwo, p = wildBase(), k, n;
    wildWas = 0; wildSay = 0; wildStay = 0; wildPic = 0;
    if (romSize != 2097152 && romSize != 2621440) return;
    while ((wildText[i] | wildText[i + 1] | wildText[i + 2]) != 0) {
        n = wildLong(i) + 1;                       // with the byte after it, so that no text ends where the next begins
        for (k = 0; k < n; k++) rom[p + k] = wildText[i + 7 + k];
        p += n; i += 7 + n;
    }
    if (romSize != 2097152) return;                                             // "Special items": game 1's line for its menu; game 2 borrows a place, see wildLine
    rom[0x1D7000] = 0xF9; rom[0x1D7001] = 0xCF;
    for (n = 0; n < 13; n++) rom[0x1D7002 + n] = (u8)wildWord(n);
    rom[0x1D700F] = 0xFF;
}
static int wildGo(int at) {   // where the reader goes on instead, or 0. at from F00000: a square stepped on, y * 256 + x
    int i = romSize == 2097152 ? 0 : wildTwo, p = wildBase(), n, end, once, mask;
    if (at < p || at >= p + 0x2000) { if (optWild == 0) return 0; }             // a text under way is finished, even if the option is switched off now
    while ((end = wildText[i] | wildText[i + 1] << 8 | wildText[i + 2] << 16) != 0) {
        n = wildLong(i); once = wildText[i + 4] >> 5; mask = wildText[i + 5];
        if (at == end && (once == 0 || (wildSeen >> once & 1) == 0) && ((mask & 127) == 0 || (memSide[31] & mask & 127) == 0) && wildWhen(wildText[i + 6]) != 0) {
            if (once != 0) wildSeen |= 1 << once;
            if (mask < 128) memSide[31] = (u8)(memSide[31] | mask);
            if ((wildText[i + 6] & 15) != 0) wildShow(wildText[i + 6] & 15);
            return p;
        }
        if (at == p + n && end < 0xF00000) return end;
        p += n + 1; i += n + 8;
    }
    return 0;
}
static int wildTv() {   // the TVs of SMT I: one of seven broadcasts at random, never the same twice in a row
    int n = (((frameNo & 0xFFFF) * 25173 + 13849) >> 8) % (wildShown == 0 ? 7 : 6);
    if (wildShown != 0 && n >= wildShown - 1) n++;
    wildShown = n + 1; return 0xF0800A + n;
}
static void wildStep() {   // the player may walk: has a step just led to something?
    int one = romSize == 2097152 ? 1 : 0, x = wram[one != 0 ? 0x70C : 0x418], y = wram[one != 0 ? 0x70D : 0x419] & 0x3F, was = wildWas - 1, dx, dy, to;
    wildWas = (y << 8 | x) + 1; wildStay = 0; wildShow(0); wildSay = 0;
    if (was < 0 || was == wildWas - 1 || storyOn == 0) return;
    dx = x - (was & 255); dy = y - (was >> 8);
    if (dx * dx + dy * dy != 1) return;                                         // by stairs, a warp or a loaded game
    to = 0xF00000 | y << 8 | x;
    if (one != 0 && optWild != 0 && (to == 0xF00100 || to == 0xF00603) && flag1(0x2F) == 0) to = wildTv();   // at home, in the Kichijoji mall; silent once the missiles have hit
    wildSay = wildGo(to);
    if (wildSay == 0) return;
    if (to >= 0xF0800A && to <= 0xF08010) { to -= 0xF0800A; wildShow((y == 1 ? 6 : 10) + (to < 2 ? to : to < 6 ? 2 : 3)); }   // the set at home or the screen in the mall (tools/wild/art/tv.cs): weather, talk show, news, advert
    if (one != 0) { push16(0xC366); push8(getP()); MX = 0; X = 0x2DF; PC = 0x00D16B; }              // as a square with someone on it does
    else { MX = 0; A = 1; wildStay = 1; PC = 0x0280A6; }                        // leaves the walking loop, as for a place with a script
}
static void wildLine(int on) {   // game 2's word 75 on: "Special items", only while the ITEM menu is drawn. The place belongs to the names of four songs, which the discos list
    int n;
    for (n = 0; n < 20; n++) rom[0x692D + n] = (u8)(on != 0 ? n < 13 ? wildWord(n) : 0xFF : n % 5 == 0 ? 0x0C : n % 5 == 1 ? 0x11 : n % 5 == 2 ? 0x17 : n % 5 == 3 ? 5 + n / 5 : 0xFF);
}
static void wildItems() {   // one more line in the ITEM menus: "Special items", once there is one
    int i;
    if (romSize == 2097152) {
        if (PC == 0x0182D4 && wildOwn() != 0) PC = 0x0182DC;                    // no other items: the menu opens all the same
        if (PC == 0x02C8E9 && wildOwn() != 0 && w2(S + 1) == 0x8303 && wram[S + 3] == 1 && wram[0x9F4] == 11) wram[0x9F1] = 3;
        if (PC == 0x018309 && (A & 255) == 3) { hallAsk = 4; MX = 0; PC = 0x0182DC; }
        return;
    }
    if (PC == 0x00D7B8) { wildLine(wildOwn()); rom[0x57D4] = (u8)(wildOwn() != 0 ? 0x75 : 0xFF); }   // the menu's words, two in each line: the empty place next to Sort
    if (PC == 0x00BAD5 && rom[0x692D] != 0x0C) wildLine(0);
    if (PC == 0x00BAD5 && wram[0x610] == 2 && wildOwn() != 0) { i = wram[0x613] * 2 + wram[0x612]; if (i == 5) { hallAsk = 4; MX = 0; PC = 0x00BA77; } }
}
static void wildHook() {
    int one = romSize == 2097152 ? 1 : 0, a = one != 0 ? 0xC0 : 0xB0, to;
    wildItems();
    if (PC == 0x03938C && one != 0 && wildAsk != 0) {                           // the answer to the vendor
        wildAsk = 0; to = wram[0x9F3] != 0 ? 3 : purse() < 1000 ? 2 : 1;
        if (to == 1) purseSet(purse() - 1000);
        wildSay = wildGo(0xF08000 | to); return;
    }
    if (PC == (one != 0 ? 0x00C367 : 0x028410)) { wildStep(); return; }
    if (one == 0 && wildStay != 0) {
        if (PC == 0x009244 && wildStay == 1) { wildStay = 2; push8(0); push16(0x9243); MX = 0; A = 0; PC = 0x0096BF; return; }
        if (PC == 0x009244 && wildStay == 2) { wildStay = 0; wildShow(0); wram[0xFC] = 0; wram[0xFD] = wram[0x41A]; set2(0x738, 0x8000); wram[0x35A] = 1; return; }   // the same place is set up anew, see debugHook
        if (PC == 0x03ADA0) { set2(0x90, 0x84E1); return; }                      // a script that only says something and ends
        if (PC == 0x0096FD) { S = (S + 2) & 0xFFFF; PC = 0x0096FC; return; }           // the player stays there and does not turn round
    }
    if (PC != (one != 0 ? 0x0383C4 : 0x03B0B1)) return;                         // the block that reads the next letter
    to = wildSay; wildSay = 0;
    if (one != 0 && to == 0 && wram[0xC2] == 0x3A && w2(0xC0) == 0x80A0 && wildOwn() != 0) { set2(0xC0, 0xF000); return; }   // the end of "Use, Equip, Discard"
    if (one != 0 && to == 0 && rom[(wram[0xC2] & 0x7F) << 15 | (w2(0xC0) & 0x7FFF)] == 0xF8 && (wram[0xC2] & 0x7F) == 0x3A && w2(0xC0) >= 0xA000 && w2(0xC0) < 0xC000) wildAsk = 1;
    if (to == 0) to = wildGo((wram[a + 2] & 0x7F) << 15 | ((wram[a] | wram[a + 1] << 8) & 0x7FFF));
    if (to == 0) return;
    wram[a] = (u8)to; wram[a + 1] = (u8)(to >> 8 & 0x7F | 0x80); wram[a + 2] = (u8)((wram[a + 2] & 0x80 & (one != 0 ? 255 : 0)) | to >> 15);
}
