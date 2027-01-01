// The demon book for both games (C/C# common subset): which demons the player has met, and what the enemies in a battle resist.
// It only reads the games' own tables. book[]: 64 bytes "met" and 64 bytes "registered", one bit for each demon.
// It belongs to the running game; bookSlot[] keeps a copy for each of the two save slots, made when the game saves.
static int bookBit(int at, int id) { return id < 0 || id > 511 ? 0 : book[at + (id >> 3)] >> (id & 7) & 1; }
static void bookSet(int at, int id) { if (id >= 0 && id < 512) book[at + (id >> 3)] = (u8)(book[at + (id >> 3)] | 1 << (id & 7)); }
static int demonAt(int id) { return romSize == 2097152 ? (id >= 0x15E ? 0x1F2D80 + (id - 0x15E) * 24 : id >= 0x147 ? 0x1F2900 + (id - 0x147) * 24 : 0x3CBFA + id * 24) : id > 0x154 && id < 0x15F ? 0x278900 + (id - 0x155) * 32 : 0xCD552 + id * 32; }   // level, HP, MP, ...
static int demonLevel(int id) { return rom[demonAt(id)]; }
static int demonCount() { return romSize == 2097152 ? 0x126 : 0x110; }
// Position of a demon's name in the image. Names end with FF; game 1 has empty ones that do not count.
static int demonName(int id) {
    if (extraAt(id) != 0) return extraBank(id) * 0x8000 + (rom2(extraAt(id) + 2) & 0x7FFF);
    int p = romSize == 2097152 ? 0x48016 : 0x2059BB;
    while (true) {
        if (romSize == 2097152) while (rom[p] == 0xFF) p++;
        if (id-- == 0) return p;
        while (rom[p] != 0xFF) p++;
        p++;
    }
}
// The demon's class: the lists keep each class together. Then the class's name; game 1 has empty names that do not count.
static int demonRace(int id) { if (extraAt(id) != 0) return rom[extraAt(id) + 1]; int r = 0, at = romSize == 2097152 ? 0x1E74C : 0x22DCD; while (r < 60 && id >= rom[at + r]) r++; return r; }
static int raceFirst(int r) { return r == 0 ? 0 : rom[(romSize == 2097152 ? 0x1E74C : 0x22DCD) + r - 1]; }
static int raceName(int r) {
    int p = romSize == 2097152 ? 0x48A40 : 0x20587F;
    while (true) {
        if (romSize == 2097152) while (rom[p] == 0xFF) p++;
        if (r-- == 0) return p;
        while (rom[p] != 0xFF) p++;
        p++;
    }
}
// How a demon takes an attack of one kind (0-15), in per cent. -1 reflects it, -2 absorbs it.
static int demonTakes(int id, int kind) {
    int row = rom[demonAt(id) + 13], c = rom[(romSize == 2097152 ? 0xDB7E : 0x1D9DB1) + row * 8 + (kind >> 1)];
    c = (kind & 1) == 0 ? c >> 4 : c & 15;
    if (c >= 14 && romSize != 2097152) return -2;           // game 2: 12 and 13 reflect, 14 and 15 absorb
    if (c == 15) return -2;
    if (romSize == 2097152 ? c >= 13 : c >= 12) return -1;
    return c <= 8 ? c * 25 >> 1 : c * 50 - 300;             // eighths up to 8, then one and a half times, twice, ...
}
static int fighting() { return romSize == 2097152 ? inFight : wram[0x7A5] & 1; }   // game 2: the bit its own code asks; 0x80 is only a fight of the story, 0x40 stays between fights
// Once per frame
static void bookFrame() {
    int i, k, x, id, first = romSize == 2097152 ? 0x600 : 0x540;
    if (storyOn == 0) return;
    if ((wram[0x1001] & 0xC0) == 0) { for (i = 0; i < 128; i++) book[i] = 0; inFight = 0; foeCount = 0; memClear(); return; }   // no hero: no game yet
    if (fighting() != 0) {
        for (i = 0; i < 8; i++) {
            x = 0x1000 + first + i * 0x60; id = w2(x + 4);
            if ((wram[x + 1] & 0x80) == 0 || (id >= demonCount() && extraAt(id) == 0)) continue;
            if (romSize != 2097152 && id != w2(0x79F) && id != w2(0x7A1)) continue;
            for (k = 0; k < foeCount && foeId[k] != id; k++) { }
            if (k == foeCount && k < 4) { foeId[k] = id; foeMet[k] = bookBit(0, id); foeCount++; }
        }
        return;
    }
    if (foeCount != 0) { for (k = 0; k < foeCount; k++) bookSet(0, foeId[k]); foeCount = 0; }   // from now on they are known
    if ((frameNo & 63) == 0) for (x = 0x1000 + (romSize == 2097152 ? 0x180 : 0xC0); x < 0x1000 + first; x += 0x60) {   // and so are the player's own
        id = w2(x + 4);
        if ((wram[x + 1] & 0x80) != 0 && (id < demonCount() || extraAt(id) != 0) && wram[x + 10] == demonLevel(id)) { bookSet(0, id); bookSet(64, id); }
    }
}
static void bookHook() {
    int i, slot = -1, save = 0;
    if (romSize == 2097152) {
        if (PC == 0x01B263) inFight = 1;
        if (PC == 0x00D323 || PC == 0x028FDA) inFight = 0;
        if (PC == 0x02D450) { slot = wram[0xE04] & 1; save = 1; }
        if (PC == 0x02D4AF) slot = wram[0xE04] & 1;
    } else {
        if (PC == 0x2A94C7) { slot = A & 1; save = 1; }
        if (PC == 0x2A9600) slot = wram[0x80B] >> 4 & 1;
    }
    if (PC == (romSize == 2097152 ? 0x00C367 : 0x028410) || (romSize == 2097152 && PC == 0x0280CD)) { walkFrame = frameNo; garageScript(); }   // the player is free to walk
    if (slot < 0) return;
    memSaved(slot, save);
    if (save != 0) { for (i = 0; i < 128; i++) bookSlot[slot * 128 + i] = book[i]; sramDirty = 1; }
    else { for (i = 0; i < 128; i++) book[i] = bookSlot[slot * 128 + i]; foeCount = 0; inFight = 0; }
}
