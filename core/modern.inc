// Modern options for both games (C/C# common subset): difficulty and repeating the last battle commands.
// All of it is off until the player asks for it. shared() calls modern() for the addresses listed in sharedInit().

// ---- Difficulty: 0 is the original game. optEnc 1 = half, 2 = none, 3 = double. Gains: 1 = x2, 2 = x4, 3 = half. ----
static int cost2(int s) { return rom[0x241B9 + s * 6]; }     // MP, game 2
static int scaled(int v, int by) { v = by == 1 ? v * 2 : by == 2 ? v * 4 : by == 3 ? (v + 1) >> 1 : v; return v > 65535 ? 65535 : v; }
static void gain(int at, int by) { if (by != 0) set2(at, scaled(w2(at), by)); }

static void mendHit(int v, int by, int div) { v = v * by / (div > 0 ? div : 1); A = v > 8000 ? 8000 : v; set2(0xD8, A); }   // later steps double it at most
// SMT II, Deka-ja and Rika-ja: every fighter of one side has four numbers (1002 + 54), 1-7 raised, 8-F lowered. Deka-ja took away what was lowered,
// Rika-ja wrote its counter over everything. Now the first takes away what is raised on the other side, the second what is lowered on its own.
static int cureList;                    // what the healer keeps at 0638 while a curse is taken off
static void mendWords(int own, int low) {
    int at = ((w2(0xDA) >= 0x540) == (own != 0)) ? 0x1540 : 0x1000, n = at == 0x1540 ? 8 : 14, i, k, v, was, any = 0;
    for (i = 0; i < n; i++) {
        was = v = w2(at + i * 0x60 + 0x56);
        for (k = 0; k < 16; k += 4) if ((v >> k & 15) != 0 && (v >> k + 3 & 1) == low) v = v & ~(15 << k);
        if (v != was) { set2(at + i * 0x60 + 0x56, v); any = 1; }
    }
    PC = own != 0 ? (any != 0 ? 0x3BCC14 : 0x3BCC11) : (any != 0 ? 0x3BCC7B : 0x3BCC78);
}

// ---- Y at the first battle menu: the game's own AUTO, but everyone repeats the last command chosen by hand. ----
// lastCmd holds four numbers for each of 16 characters: name, command, spell or item, target.
static int listAt() { return romSize == 2097152 ? 0x700 : 0x400; }
static void remember() {
    int t, m, x, i, any = 0;
    for (t = 0; t < 6; t++) { m = w2(listAt() + t * 2); if (m < 0x600 && (wram[0x1008 + m] & (romSize == 2097152 ? 0x1F : 0x0F)) != 0) any = 1; }
    if (any == 0) return;                                   // the enemies moved first: nobody chose anything
    for (i = 0; i < 64; i++) lastCmd[i] = 0;
    for (t = 0; t < 6; t++) {
        m = w2(listAt() + t * 2); if (m >= 0x600) continue;
        x = 0x1000 + m; i = m / 0x60 * 4;
        lastCmd[i] = w2(x + 4) + 1;
        if (romSize == 2097152) { lastCmd[i + 1] = wram[x + 8] & 0x1F; lastCmd[i + 2] = w2(x + 0x58); lastCmd[i + 3] = w2(x + 0x5A); }
        else { lastCmd[i + 1] = wram[x + 8] & 0x0F; lastCmd[i + 2] = wram[x + 0x55]; lastCmd[i + 3] = wram[x + 9]; }
    }
}
static int haveLast() {
    for (int t = 0; t < 6; t++) { int m = w2(listAt() + t * 2); if (m < 0x600 && lastCmd[m / 0x60 * 4 + 1] != 0 && lastCmd[m / 0x60 * 4] == w2(0x1004 + m) + 1) return 1; }
    return 0;
}
// Items, COMP, returning, and spells there is no MP for become the plain attack; without a weapon, defending.
static void repeat1() {
    for (int t = 0; t < 6; t++) {
        int m = w2(0x700 + t * 2), x = 0x1000 + m, i, c, ok;
        if (m >= 0x600) break;
        if ((w2(x + 2) & 0xF070) != 0) continue;
        i = m / 0x60 * 4; c = lastCmd[i] == w2(x + 4) + 1 ? lastCmd[i + 1] : 0;
        ok = 0;
        if (c == 2) ok = m >= 0x180 || ((w2(x + 0x44) & 0x8000) == 0 && ((w2(x + 0x46) & 0x8000) == 0 || w2(x + 0x44) == 0x4E || w2(x + 0x44) == 0x4F)) ? 1 : 0;
        if (c == 4) ok = m >= 0x60 && (lastCmd[i + 2] & 0xFF) < 0x40 && (w2(x + 2) & 0x0604) == 0 && w2(x + 0x32) >= spellCost(lastCmd[i + 2] & 0xFF) ? 1 : 0;
        if (c == 16) ok = 1;
        if (ok == 0) c = m >= 0x180 || (w2(x + 0x42) & 0x8000) == 0 ? 1 : 16;
        else if (c != 16) { set2(x + 0x58, lastCmd[i + 2]); set2(x + 0x5A, lastCmd[i + 3]); }
        set2(x + 8, c << 8);                                // the game moves it down when the round starts
    }
}
static void repeat2() {
    for (int t = 0; t < 6; t++) {
        int m = w2(0x400 + t * 2), x = 0x1000 + m, i, c, ok;
        if (m >= 0x600 || (w2(x + 2) & 0xB270) != 0) continue;
        i = m / 0x60 * 4; c = lastCmd[i] == w2(x + 4) + 1 ? lastCmd[i + 1] : 0;
        ok = c == 4 || c == 9 ? 1 : 0;
        if (c == 3) ok = wram[x + 0x32] != 0xFF && wram[x + 0x33] != 0xFF ? 1 : 0;
        if (c == 6) ok = w2(x + 0x14) >= cost2(lastCmd[i + 2]) ? 1 : 0;
        if (ok == 0) c = m >= 0xC0 ? 2 : wram[x + 0x31] != 0xFF ? 1 : 9;
        wram[x + 8] = (u8)c;
        if (ok != 0) { wram[x + 0x55] = (u8)lastCmd[i + 2]; wram[x + 9] = (u8)lastCmd[i + 3]; } else wram[x + 0x55] = 0xFF;
    }
}
static int unable(int x) { return (wram[x + 1] & 0x80) == 0 || (wram[x + 3] & 0xE0) != 0 ? 1 : 0; }
static void modern() {
    if (romSize == 2097152) {
        if (PC == 0x00D319 || PC == 0x028FC8) {                               // carry set: a random battle starts (in a building, on the streets)
            if (optEnc == 2 || (optEnc == 1 && ((T >> 2 ^ frameNo) & 1) != 0)) fC = 0;
            if (optEnc == 3 && fC == 0 && rolled == 0) { rolled = 1; PC = PC == 0x00D319 ? 0x00D315 : 0x028FC4; } else rolled = 0;   // a second throw
        }
        if (PC == 0x01C640) for (int i = 0; i < 4; i++) gain(0x5D6 + i * 2, optExp);
        if (PC == 0x01C640 && (dbgSet & 4) != 0) for (int i = 0; i < 4; i++) set2(0x5D6 + i * 2, 65535);
        if (PC == 0x01C702) gain(0x51E, optMoney);
        if (PC == 0x01C769) gain(0x520, optMag);
        if (PC == 0x01BB3F && unable(0x1000) + unable(0x1060) + unable(0x10C0) + unable(0x1120) == 4) callFar(0x01D3BE, 0x01BB3F, A);   // a round starts with no human standing: the game asks this only when an enemy strikes one down
        if (PC == 0x01BB99) { topMenu = 1; again = 0; }
        if (PC == 0x01BBA9) topMenu = 0;
        if (PC == 0x00903C && topMenu != 0 && (wram[0xF2B] & 0x80) == 0 && (wram[0xF2C] & 0xC0) == 0x40 && haveLast() != 0) {
            again = 1; wram[0xE9A] = 3; wram[0xE9B] = 0; wram[0xF2B] |= 0x80;   // as if A were pressed on AUTO
        }
        if (PC == 0x01C0D0) { if ((wram[0x52B] & 0x40) == 0) remember(); else if (again != 0) repeat1(); }
        return;
    }
    if (PC == 0x3BBFCB) {                                   // battle if A is below $0354
        int r = wram[0x354];
        wram[0x354] = (u8)(optEnc == 1 ? r >> 1 : optEnc == 3 ? (r > 127 ? 255 : r * 2) : r);
        if (optEnc == 2) PC = 0x3BBF7E;
    }
    // The game multiplies in 16 bits and by at most 127, so a strong attack behind some Tarukaja (492 and more) did next to nothing. The same sum, whole.
    if (PC == 0x3BADC1 && w2(0xDE) >= 492) { mendHit(w2(0xDE), (w2(0xDE) >> 2) + 4, A & 0xFF); PC = 0x3BADD1; }
    if (PC == 0x3BADEA && (A & 0xFFFF) * wram[0x8D6] > 65535 && wram[0x8D6] < 128) { mendHit(A & 0xFFFF, 100 + wram[0x8D6], 100); PC = 0x3BAE16; }
    if (PC == 0x3BAFE8 && w2(0x403C) * wram[0x8D6] > 65535 && wram[0x8D6] < 128) { mendHit(w2(0x403C), wram[0x8D6], w2(0xD8) > 255 ? 255 : w2(0xD8)); PC = 0x3BB01D; }   // magic, Makakaja
    if (PC == 0x3BCBC0) mendWords(1, 1);
    // The chance to miss grew with the attacker's own accuracy, so Suku-Kaja and Suku-nda did the opposite of what they say. Now a step up counts as
    // a step down there (the game's table goes from -4 to +7)
    if (PC == 0x3BB438) { int up = A >> 8 & 15; if (up > 7) up -= 16; up = up > 4 ? -4 : -up; A = (up & 15) << 8; }
    // Taking off a curse adds up the other gear's bonuses anew, but for the record named at 0638, where the healer has his list
    if (PC == 0x29ABDC) { cureList = w2(0x638); set2(0x638, X); }
    if (PC == 0x29ABEA) set2(0x638, cureList);
    if (PC == 0x2A8CBB && (A & 0xFFFF) == 0x60) { int t, had = 0; for (t = 0x400; t < 0x40C; t += 2) if (w2(t) == 0x60) { if (had != 0) set2(t, 0xFFFF); had = 1; } }   // the heroine leaves: she can have joined twice, and the game only takes out the first entry
    if (PC == 0x3BCC27) mendWords(0, 0);
    if (PC == 0x03C0AD && A < 0x120) { wram[0x420 + (A & 31)] = 0xFF; PC = 0x03C0AC; }   // a key item that is handed over: it stayed in the list, as the game took it for one of the pieces of gear
    if (PC == 0x3BBE35) A = A & 0xFF;                          // what a piece of armour withstands: the first one was looked up with a high byte left over, so it never counted
    if (PC == 0x04A093) { int t, full = 1; for (t = 0; t < 6; t++) if (wram[0x1019 + w2(0x678) + t] < 40) full = 0; if (full != 0) { set2(0x67A, 0); PC = 0x04A0EC; } }   // level up with nothing left to raise: A closes the page, which could not be left
    if (PC == 0x3B836D && (dbgSet & 4) != 0) { set2(0x7B3, 65535); set2(0x7B5, 65535); }
    if (PC == 0x3B836D) { gain(0x7B3, optExp); gain(0x7B5, optExp); gain(0x7B7, optMoney); gain(0x7B9, optMag); }
    if (PC == 0x3B873C) { topMenu = 1; again = 0; }
    if (PC == 0x3B874D) topMenu = 0;
    if (PC == 0x00AE72 && topMenu != 0 && (wram[0x92C] & 0x40) != 0 && haveLast() != 0) { again = 1; wram[0x61E] = 3; PC = 0x00AE9D; }
    if (PC == 0x3B8ADC) remember();
    if (PC == 0x3B892F && again != 0) repeat2();
}
