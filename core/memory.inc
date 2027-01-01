// Recent memories, for both games: the conversations the player has seen, kept as they are printed (C/C# common subset).
// mem[]: records from the oldest to the newest, memUsed bytes: length (2 bytes, all of it), the talk's number (2), place (1), then
// its text in plain letters: 10 ends a line, 12 a page, 1 starts an answer. It belongs to the running game; memSlot[] keeps a copy
// for each of the two save slots, made when the game saves.
static int memW(int p) { return mem[p] | mem[p + 1] << 8; }
static void memDrop(int at) {
    int i, n = memW(at);
    for (i = at + n; i < memUsed; i++) mem[i - n] = mem[i];
    memUsed -= n;
}
// The games' letter codes. Returns 0 for what is not a letter
static int memLetter(int c) {
    if (c >= 1 && c <= 10) return 47 + c;
    if (c >= 11 && c <= 36) return 54 + c;
    if (c >= 37 && c <= 62) return 60 + c;
    if (c == 63) return 44;
    if (romSize == 2097152) return c == 0xCF ? 32 : c == 0x9B ? 46 : c == 0x94 ? 33 : c == 0x95 ? 63 : c == 0x9A ? 58 : c == 0x99 ? 39 : c == 0x5A ? 45 : c == 0x98 ? 47 : c == 0x42 ? 40 : c == 0x43 ? 41 : c == 0x5B ? 127 : 0;
    return c == 0 || c == 0x51 ? 32 : c == 0x40 || c == 0x44 ? 46 : c == 0x41 ? 33 : c == 0x42 ? 63 : c == 0x43 ? 58 : c == 0x45 ? 39 : c == 0x4A ? 127 : c == 0x49 ? 45 : c == 0x4D ? 47 : c == 0x4E ? 40 : c == 0x4F ? 41 : 0;
}
static void memPut(int c) {
    if (memOpen == 0 || c == 0 || memLen >= 2040) return;
    if (memLen == 0 && (c == 32 || c == 10 || c == 12)) return;
    if (c == 32 && (memText[memLen - 1] == 32 || memText[memLen - 1] == 10 || memText[memLen - 1] == 12)) return;
    if (c == 12 && memLen > 0 && memText[memLen - 1] == 12) return;
    memText[memLen++] = (u8)c;
}
static void memBegin(int id, int place) {
    if (memOpen != 0) return;
    memOpen = 1; memId = id; memPlace = place; memLen = 0; memCmd = 0;
}
static void memFinish() {
    int i, p, n, last = -1, same;
    if (memOpen == 0) return;
    memOpen = 0;
    while (memLen > 0 && (memText[memLen - 1] == 10 || memText[memLen - 1] == 12 || memText[memLen - 1] == 32)) memLen--;
    if (memLen < 12) return;
    for (p = 0; p < memUsed; p += memW(p)) last = p;
    if (last >= 0 && memTalk > walkFrame && memW(last) + memLen < 2040) {       // no free step since the last one: the same scene goes on
        n = memW(last);
        mem[memUsed++] = 12; for (i = 0; i < memLen; i++) mem[memUsed++] = memText[i];
        n += memLen + 1; mem[last] = (u8)n; mem[last + 1] = (u8)(n >> 8);
    } else {
        for (p = 0; p < memUsed; p += memW(p)) {                                    // heard before, word for word: it only becomes recent again
            same = memW(p) == memLen + 5 && memW(p + 2) == memId ? 1 : 0;
            for (i = 0; i < memLen && same != 0; i++) if (mem[p + 5 + i] != memText[i]) same = 0;
            if (same != 0) { memDrop(p); break; }
        }
        n = memLen + 5;
        mem[memUsed] = (u8)n; mem[memUsed + 1] = (u8)(n >> 8); mem[memUsed + 2] = (u8)memId; mem[memUsed + 3] = (u8)(memId >> 8); mem[memUsed + 4] = (u8)memPlace;
        for (i = 0; i < memLen; i++) mem[memUsed + 5 + i] = memText[i];
        memUsed += n;
    }
    while (memUsed > 14000) memDrop(0);                                             // room for one more of the longest
    memTalk = frameNo; memStamp++;
}
// The games do not say where a talk takes place, so this looks for a terminal nearby: both keep a list of theirs, x, y and map,
// in the order of the names. 0: none near enough to be sure
static int memWhere() {
    int i, dx, dy, one = romSize == 2097152 ? 1 : 0, at = one != 0 ? 0x180D0 : 0x1C7AA, x = one != 0 ? wram[0x70C] : wram[0x418], y = one != 0 ? wram[0x70D] : wram[0x419] & 0x3F, map = one != 0 ? wram[0x710] : wram[0x41A];
    for (i = 0; i < 14 - (1 - one); i++) {
        dx = rom[at + i * 3] - x; dy = (rom[at + 1 + i * 3] & 0x3F) - y;
        if (rom[at + 2 + i * 3] == map && dx * dx <= 144 && dy * dy <= 144) return i + 1;
    }
    return 0;
}
// Side objectives. They appear only once the player has been shown the line that speaks of them. sideKey: that line, as the place
// of its text in game 1 and as the number of the message in game 2; -1 after the last one. sideEnd: the flags that mean it is
// done, one or two (the second in the next 8 bits; 0 for none), or 0x1000000 + the line that ends it.
static int storyFlag(int n) { return wram[(romSize == 2097152 ? 0x7C0 : 0xE00) + (n >> 3)] >> (n & 7) & 1; }
static int sideKey(int i) {
    if (romSize == 2097152) switch (i) {
        case 0: return 0x195A9C; case 1: return 0x19C0B3; case 2: return 0x19C4E0; case 3: return 0x19BC4E; case 4: return 0x1B3CC5; case 5: return 0x1B3B8B;
        case 6: return 0x1ACCE3; case 7: return 0x1A9628; case 8: return 0x1AA84D; case 9: return 0x1AA8BC; case 10: return 0x1C574D; case 11: return 0x1B9D7B;
        case 12: return 0x1BA229; case 13: return 0x1B8628; case 14: return 0x1C0C4A; case 15: return 0x1BD848; default: return -1;
    }
    switch (i) {
        case 0: return 0x2C0; case 1: return 0x371; case 2: return 0x382; case 3: return 0x3139; case 4: return 0x315E; case 5: return 0x2238; case 6: return 0x223B;
        case 7: return 0x2184; case 8: return 0x20E0; case 9: return 0x224F; case 10: return 0x31C7; case 11: return 0x31D1; case 12: return 0x2186; default: return -1;
    }
}
static int sideEnd(int i) {
    if (romSize == 2097152) switch (i) {
        case 0: return 0x09; case 1: return 0x119D53E; case 2: return 0x25; case 3: return 0xED; case 4: return 0x5046; case 5: return 0x5D;
        case 6: return 0x8B; case 7: return 0x69; case 8: return 0x8180; case 9: return 0x7B; case 10: return 0x5F; case 11: return 0xA6A2;
        case 12: return 0xA6A2; case 13: return 0xCAC9; case 14: return 0xD5; case 15: return 0xD0; default: return 0;
    }
    switch (i) {
        case 0: return 0x14; case 1: return 0x2D; case 2: return 0x2C67; case 3: return 0x3637; case 4: return 0x49; case 5: return 0x3532; case 6: return 0x3534;
        case 7: return 0xA5; case 8: return 0x3D; case 9: return 0x38; case 10: return 0x8F; case 11: return 0x91; case 12: return 0x69; default: return 0;
    }
}
static int sideDone(int i) {
    int e = sideEnd(i);
    if (e >= 0x1000000) return memSide[i] >> 1 & 1;
    return storyFlag(e & 255) != 0 || (e > 255 && storyFlag(e >> 8) != 0) ? 1 : 0;
}
// The Visionary Items of game 1's GBA version (runtime/source/vision.inc shows their scenes). memSide[24] and up has a bit for each found one. An item is
// found with the line visKey, or a little later once the flag visFlag is set, for those who are past the line already. The items
// 4, 7, 11, 12, 13, 15, 16, 18, 19, 20, 21, 26, 27, 29, 32 and 33 are where the GBA game has them; the others were never placed in its story (they could only
// come over the link cable), so their places were chosen to suit the scene. 32 and 33 come with their flag alone, after a fight that ends without words.
static int visKey(int i) {
    if (romSize != 2097152) switch (i) {   // game 2's 43, in the order of vision2.bin, by the number of the message
        // the GBA items 5, 7, 9, 11, 12, 14 to 18, 21, 22, 26 to 28, 30, 31, 35 to 37, 41 and 44 are where its GBA version has them; the places of the others were chosen
        case 0: return 0x3146; case 1: return 0x3201; case 2: return 0x2EA; case 3: return 0x32D; case 4: return 0x2A4; case 5: return 0x21EE; case 6: return 0x21E;
        case 7: return 0x2D9; case 8: return 0x37B; case 9: return 0x334; case 10: return 0x24F; case 11: return 0x314E; case 12: return 0x3149; case 13: return 0x314E;
        case 14: return 0x314E; case 15: return 0x100E; case 16: return 0x21C4; case 17: return 0x310A; case 18: return 0x1F5; case 19: return 0x286; case 20: return 0x30D;
        case 21: return 0x2FA; case 22: return 0x39D; case 23: return 0x315F; case 24: return 0x320; case 25: return 0x313F; case 26: return 0x3115; case 27: return 0x224A;
        case 28: return 0x3139; case 29: return 0x21FA; case 30: return 0x205F; case 31: return 0x21D9; case 32: return 0x21CC; case 33: return 0x21D1; case 34: return 0x2212;
        case 35: return 0x1000000; case 36: return 0x3295; case 37: return 0x3143; case 38: return 0x3125; case 39: return 0x6119; case 40: return 0x217; case 41: return 0x1000001;
        case 42: return 0x3BC; default: return -1;
    }
    switch (i) {

        case 0: return 0x195670; case 1: return 0x1B0479; case 2: return 0x195B5E; case 3: return 0x1A833E; case 4: return 0x1A9AD1; case 5: return 0x1B1B0A; case 6: return 0x197BAC;
        case 7: return 0x192792; case 8: return 0x1B2B2E; case 9: return 0x1ACADB; case 10: return 0x1ACDF9; case 11: return 0x19AC29; case 12: return 0x1CB171; case 13: return 0x199746;
        case 14: return 0x197C0D; case 15: return 0x1C7608; case 16: return 0x195E92; case 17: return 0x1BE287; case 18: return 0x1BE2AA; case 19: return 0x1B494A; case 20: return 0x1A197C;
        case 21: return 0x1A0531; case 22: return 0x1BD7D6; case 23: return 0x1BA72D; case 24: return 0x1B281A; case 25: return 0x1AC2E4; case 26: return 0x1AC682; case 27: return 0x1AB07D;
        case 28: return 0x1A84D3; case 29: return 0x1B5904; case 30: return 0x1C4BE2; case 31: return 0x1000000; case 32: return 0x1000001; default: return -1;
    }
}
static int visFlag(int i) {
    if (romSize != 2097152) switch (i) {
        case 0: return 0x1F; case 3: return 0x1B; case 9: return 0x4F; case 21: return 0x24; case 25: return 0x36; case 27: return 0x38; case 30: return 0x96; case 32: return 0x9B; case 33: return 0x9B;
        case 35: return 0x93; case 36: return 0x76; case 39: return 0x63; case 41: return 0x12;
        default: return 0x53;   // the elders of the Center are beaten
    }
    switch (i) {

        case 0: return 0x17; case 2: return 0x18; case 5: return 0x45; case 9: return 0x8C; case 10: return 0x8B; case 12: return 0x2B; case 16: return 0x21; case 17: return 0xC4; case 18: return 0xC4; case 22: return 0xC0; case 25: return 0x5D; case 26: return 0x57; case 30: return 0xE0; case 31: return 0x1A; case 32: return 0x1A;
        default: return 0xAB;
    }
}
static void visFind(int i) {
    if ((memSide[24 + (i >> 3)] >> (i & 7) & 1) != 0) return;
    memSide[24 + (i >> 3)] = (u8)(memSide[24 + (i >> 3)] | 1 << (i & 7)); if (i < 24) visNew = visNew | 1 << i; else visNewB = visNewB | 1 << (i - 24);
}
static void visFrame() {   // once per frame
    int i;
    if ((wram[0x1001] & 0xC0) == 0) { visWait = 0; return; }
    visWait++;
    if (visWait < 128 || (visWait & 63) != 0) return;
    for (i = 0; visKey(i) >= 0; i++) {
        if (((i < 24 ? visBuyA >> i : visBuyB >> (i - 24)) & 1) != 0) memSide[24 + (i >> 3)] = (u8)(memSide[24 + (i >> 3)] | 1 << (i & 7));   // bought, nothing to announce
        if (((optCoin & 2) == 0 || visKey(i) >= 0x1000000) && storyFlag(visFlag(i)) != 0) visFind(i);   // those with no line of their own always come with their flag
    }
}
// With Play Coins on, an item whose flag is set but whose line was never read is missed: the title's list sells it. Kept with each save
static int visPassed(int k) {   // eight of them
    int i, r = 0;
    for (i = 0; visKey(i) >= 0; i++) if (i >> 3 == k && storyFlag(visFlag(i)) != 0) r = r | 1 << (i & 7);
    return r;
}
// Seven of game 2's scenes come damaged, as in the GBA version, where a link to game 1 mends them. Here the Repair Garage does, for makka,
// once the item of game 1 that belongs to it was found (the app looks that up in game 1's saves). memSide[30] has a bit for each
static int visBroken(int k) {   // which item it is
    switch (k) { case 0: return 16; case 1: return 25; case 2: return 26; case 3: return 29; case 4: return 30; case 5: return 32; case 6: return 34; default: return -1; }
}
static void sideLine(int key) {
    if (romSize == 2097152 && key == 0x1C2E32) key = 0x1C0C4A;   // the ring of the Seraphs: the Law Hero speaks of it first, but one may meet the old man before
    if (romSize == 2097152 && key == 0x1BD980) key = 0x1BD848;   // the island: on the Chaos way he says it in other words
    int i;
    for (i = 0; visKey(i) >= 0; i++) if (visKey(i) == key) visFind(i);
    for (i = 0; sideKey(i) >= 0; i++) {
        if (sideKey(i) == key && (memSide[i] & 1) == 0 && sideDone(i) == 0) { memSide[i] = (u8)(memSide[i] | 1); memStamp++; }
        if (sideEnd(i) == 0x1000000 + key && (memSide[i] & 2) == 0) { memSide[i] = (u8)(memSide[i] | 2); memStamp++; }
    }
}
static void memClear() {
    int i;
    if (memUsed != 0) memStamp++;
    memUsed = 0; memOpen = 0;
    for (i = 0; i < 32; i++) memSide[i] = 0;
    for (i = 16320; i < 16384; i++) mem[i] = 0;
}
// memSlot: for each slot the bytes used (4), memSide (32), then mem, then names (32, game 2: 56), at 16500 the Visionary Items the story has passed (6)
static void memSaved(int slot, int save) {
    int i, at = slot * 16640;
    if (save != 0) {
        memSlot[at] = (u8)memUsed; memSlot[at + 1] = (u8)(memUsed >> 8);
        for (i = 0; i < 32; i++) memSlot[at + 4 + i] = memSide[i];
        for (i = 0; i < 16384; i++) memSlot[at + 36 + i] = i < memUsed || i >= 16320 ? mem[i] : (u8)0;   // the end of mem holds what waits for room in the bag
        for (i = 0; i < 32; i++) memSlot[at + 16420 + i] = wram[0x410 + i];   // game 1: the four names, for the scenes of the Visionary Items
        if (romSize != 2097152) for (i = 0; i < 56; i++) memSlot[at + 16420 + i] = wram[0x310 + i];   // game 2: Hawk, then six more, the hero's own last
        for (i = 0; i < 6; i++) memSlot[at + 16500 + i] = (u8)visPassed(i);
        return;
    }
    memClear();
    for (i = 0; i < 32; i++) memSide[i] = memSlot[at + 4 + i];
    for (i = 0; i < 16384; i++) mem[i] = memSlot[at + 36 + i];
    memUsed = memSlot[at] | memSlot[at + 1] << 8;
    for (i = 0; i < memUsed && memUsed <= 14100 && memW(i) >= 5; i += memW(i)) { }   // up to build 6.3 an answer could make it a little longer than 14000
    if (i != memUsed) memUsed = 0;                      // damaged: the talks are lost, but not what was found
    visWait = 0; visNew = 0; visNewB = 0;
    memStamp++; memTalk = 0;
}
// Yes or No, after the text it belongs to
static void memAnswer(int yes) {
    memPut(10); memPut(1);
    if (yes != 0) { memPut(89); memPut(101); memPut(115); } else { memPut(78); memPut(111); }
    memPut(10);
}
static bool memService(int id) {   // game 1: shops, terminals, treasure boxes, the fusion masters
    return (id >= 0x90 && id < 0x160) || (id >= 0x320 && id <= 0x324) || (id >= 0x374 && id <= 0x376) || id == 0x4051 || id == 0x4078 || id == 0x4080;
}
static void memHook() {
    int c, w, i, at, last;
    if (storyOn == 0) return;
    if (romSize == 2097152) {
        if (PC == 0x00D24C && inFight == 0) memBegin(w2(0xA12), memWhere());               // someone talks, or an event
        if (memOpen == 0) return;
        if (PC == 0x00D28F || PC == 0x00C367) memFinish();
        else if (PC == 0x0383C4) {                                                       // the next letter or command
            if (memOpen == 1) { memOpen = 2; memId = w2(0xA12); if (memService(memId)) { memOpen = 0; return; } }
            at = (wram[0xC2] & 0x7F) << 15 | (w2(0xC0) & 0x7FFF); c = rom[at & 0x1FFFFF];
            memCmd = c; sideLine(at);
            if (c < 0xD0) memPut(memLetter(c)); else if (c == 0xF9) memPut(10); else if (c == 0xFA) memPut(12);
        } else if (PC == 0x038519 && memCmd >= 0xE9 && memCmd <= 0xF7) memPut(memLetter(A & 0xFF));   // a name or number put in by a command
        else if (PC == 0x03938C && memCmd == 0xF8) { memAnswer(wram[0x9F3] == 0 ? 1 : 0); memCmd = 0; }
    } else {
        // Messages of the event scripts only: battles, shops and menus show theirs from other places. Below 19D are services
        if (PC == 0x03B07E && w2((S + 1) & 0xFFFF) == 0xB9B6 && wram[(S + 3) & 0xFFFF] == 3) { sideLine(A & 0xFFFF); if ((A & 0xFFFF) >= 0x19D) memBegin(A & 0xFFFF, memWhere()); }
        if ((PC == 0x03B877 || PC == 0x03B880) && memOpen == 0 && memUsed > 0 && memTalk > walkFrame) {   // the script asked: it follows the message
            last = 0; for (i = 0; i < memUsed; i += memW(i)) last = i;
            if (memW(last) < 2040) {
                memOpen = 1; memLen = 1; memText[0] = 32; memAnswer(PC == 0x03B877 ? 1 : 0); memOpen = 0;
                for (i = 1; i < memLen; i++) mem[memUsed++] = memText[i];
                w = memW(last) + memLen - 1; mem[last] = (u8)w; mem[last + 1] = (u8)(w >> 8); memStamp++;
                while (memUsed > 14000) memDrop(0);
            }
        }
        if (memOpen == 0) return;
        w = w2(0x504);
        if (PC == 0x03B0CF || PC == 0x028410) memFinish();   // the end, or the player walks again
        else if (PC == 0x03B1E1) { if ((w & 0x7F00) == 0) memPut(memLetter(w & 0xFF)); else if (w == 0x4003) memPut(10); else if (w == 0x4001 || w == 0x4002) memPut(12); }
    }
}
// ---- A full bag loses nothing. Both games go on as if a gift or a prize had been taken when all 30 rows are full, and it was gone for good. ----
// It waits instead, and goes into the bag at the next free step for which there is room. mem[16320] and up (the talks never come that far, and it is
// kept with each save): pairs of item and number, 0 = the end. mem[16382]: what game 1's script could not hand over, until it is known whether the
// script itself asks about it. lateNews tells the app: 1 = something waits, 2 = it went into the bag.
static int lateNews;
static int lateAdd(int item, int n) {
    int p;
    if (n <= 0) return 0;
    for (p = 16320; p < 16380; p += 2) if (mem[p + 1] == 0 || (mem[p] == (item & 0xFF) && mem[p + 1] + n < 100)) {
        mem[p] = (u8)item; mem[p + 1] = (u8)(mem[p + 1] + n); lateNews = 1; return 1;
    }
    return 0;
}
static void lateSure() { if (mem[16382] != 0) { lateAdd(mem[16382], 1); mem[16382] = 0; } }   // nobody asked: it waits
static void lateGive() {
    int p, i, k, one = romSize == 2097152 ? 1 : 0, at = one != 0 ? 0x780 : 0x440, step = one != 0 ? 2 : 1, num = one != 0 ? 0x781 : 0x460;
    lateSure();
    for (p = 16320; p < 16380 && mem[p + 1] != 0; ) {
        k = -1;
        for (i = 0; i < 30 && k < 0; i++) if (wram[at + i * step] == mem[p] && wram[num + i * step] > 0 && wram[num + i * step] < 9) k = i;
        for (i = 0; i < 30 && k < 0; i++) if (one != 0 ? wram[num + i * 2] == 0 : wram[at + i] == 0xFF) k = i;
        if (k < 0) { p += 2; continue; }
        if ((one != 0 ? wram[num + k * 2] == 0 : wram[at + k] == 0xFF)) { wram[at + k * step] = mem[p]; wram[num + k * step] = 0; }
        wram[num + k * step]++; mem[p + 1]--; lateNews = 2;
        if (mem[p + 1] == 0) { for (i = p; i < 16380; i++) mem[i] = mem[i + 2]; mem[16380] = 0; mem[16381] = 0; }
    }
}
static void lateHook() {
    int x, ra;
    if (storyOn == 0) return;
    if (romSize == 2097152) {
        if (PC == 0x00C367 || PC == 0x0280CD) { if ((mem[16321] | mem[16382]) != 0) lateGive(); }
        else if (PC == 0x03B16D) {                          // no room. The shops and smiths look at the answer at once; a script may, or not
            ra = w2(S + 1); x = ra == 0xB132 ? wram[S + 5] << 16 | w2(S + 3) : 0;
            if (x >> 16 == 3 || x == 0x0F9120) return;
            lateSure(); mem[16382] = wram[0xA50]; wram[0xA58] = 0xFE; PC = 0x03B172;
        } else if ((PC == 0x03AEDD || PC == 0x03AEF1) && wram[0xA58] == 0xFE) { mem[16382] = 0; wram[0xA58] = 0xFF; }   // it asks: it has words for this and keeps the thing
        else if (PC == 0x01C8D5) { if (lateAdd(wram[0xA50], 1) != 0) PC = 0x01C8D6; }         // won in a battle
        else if (PC == 0x01C868) { x = wram[0x522]; if (x > 0 && lateAdd(wram[0xA50], x) != 0) { wram[0x522] = 0; wram[0xA54] = (u8)(wram[0xA54] + x); } }   // several of a kind
        else if (PC == 0x01A554) lateAdd(wram[0x694], 1);   // taken off for another one
    } else {
        if (PC == 0x028410) { if (mem[16321] != 0) lateGive(); }
        else if (PC == 0x03C094) {
            x = wram[S + 1]; x = S + 2 + ((x & 0x20) != 0 ? 1 : 2) + ((x & 0x10) != 0 ? 2 : 4);
            ra = wram[x + 2] << 16 | w2(x);
            // prizes and stones after a battle, the two games of chance, what is taken off, what comes back after a trade
            if ((ra == 0x3B83F1 || ra == 0x3B841F || ra == 0x1BBA2F || ra == 0x1D858C || ra == 0x00C4B8 || ra == 0x03CEE3 || ra == 0x29D4FE || ra == 0x29D50A) && lateAdd(wram[0x800], 1) != 0) PC = 0x03C09A;
        }
    }
}
