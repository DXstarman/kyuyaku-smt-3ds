// What makes the two games play alike (C/C# common subset). Game 2 is the model; everything here that steers code is for game 1.
// L in the walking view opens the automap once the player has the program, as its menu entry would. L and R no longer turn.

static int flag1(int n) { return wram[0x7C0 + (n >> 3)] >> (n & 7) & 1; }
static void sharedInit() {
    int i;
    quick = 0; keyWait = 0;
    for (i = 0; i < 256; i++) hookAt[i] = 0;
    if (storyOn == 0) return;
    // Low bytes of the addresses story() looks at
    if (romSize == 2097152) { hookAt[0x35] = 1; hookAt[0x7A] = 1; hookAt[0x64] = 1; hookAt[0x7E] = 1; hookAt[0x44] = 1; }
    else { hookAt[0x1F] = 1; hookAt[0x19] = 1; hookAt[0x25] = 1; hookAt[0x35] = 1; hookAt[8] = 1; hookAt[0xBB] = 1; hookAt[0xEB] = 1; hookAt[0xBF] = 1; }
    if (romSize == 2097152) { hookAt[0x92] = 1; hookAt[0] = 1; hookAt[0x2C] = 1; hookAt[0x81] = 1; hookAt[0x5D] = 1; hookAt[0x42] = 1; hookAt[0x25] = 1; hookAt[0xA2] = 1; for (i = 0; i < 146; i++) rom[0x1D1B00 + i] = healText[i]; }
    if (romSize == 2097152) { hookAt[0x3C] = 1; hookAt[0x99] = 1; hookAt[0xA9] = 1; hookAt[0xD0] = 1; hookAt[0x40] = 1; hookAt[2] = 1; hookAt[0x69] = 1; hookAt[0x19] = 1; hookAt[0x63] = 1; hookAt[0x23] = 1; hookAt[0xDA] = 1; hookAt[0x50] = 1; hookAt[0xAF] = 1; hookAt[0x67] = 1; hookAt[0xCD] = 1; }
    else { hookAt[0x72] = 1; hookAt[0x4D] = 1; hookAt[0x2F] = 1; hookAt[0xDC] = 1; hookAt[0x6D] = 1; hookAt[0xCB] = 1; hookAt[0x3C] = 1; hookAt[0xC7] = 1; hookAt[0] = 1; hookAt[0x10] = 1; }
    if (romSize == 2097152) { hookAt[0xC4] = 1; hookAt[0xD4] = 1; hookAt[0xE9] = 1; hookAt[0x09] = 1; hookAt[0x8C] = 1; } else { hookAt[0xB8] = 1; hookAt[0xD5] = 1; hookAt[0xB1] = 1; hookAt[0xA0] = 1; hookAt[0xFD] = 1; hookAt[0x10] = 1; }
    wildInit();
    if (romSize != 2097152) { hookAt[0x7D] = 1; hookAt[0xB9] = 1; }   // the spell list outside battle
    hallInit();
    if (romSize == 2097152) { hookAt[0xDE] = 1; hookAt[0xC4] = 1; } else hookAt[0x24] = 1; pageInit();   // pages.inc
    if (romSize != 2097152) { hookAt[0x13] = 1; hookAt[0x44] = 1; }   // debug.inc
    if (romSize != 2097152) { hookAt[0xDB] = 1; hookAt[0xAA] = 1; hookAt[0x10] = 1; } else { hookAt[0x44] = 1; hookAt[0xCB] = 1; hookAt[0xB9] = 1; hookAt[0x67] = 1; }   // scene.inc: steps into rooms
    if (romSize != 2097152) { hookAt[0xFF] = 1; hookAt[0x41] = 1; hookAt[0x11] = 1; hookAt[0x1A] = 1; hookAt[0x61] = 1; hookAt[0xF5] = 1; hookAt[0x52] = 1; hookAt[0x05] = 1; hookAt[0xC7] = 1; hookAt[0xB0] = 1; }   // ifHook in extra.inc
    if (romSize == 2097152) { hookAt[0xD3] = 1; hookAt[0x5B] = 1; hookAt[0xBC] = 1; hookAt[0xE0] = 1; } else { hookAt[0x6C] = 1; hookAt[0x65] = 1; }   // skill.inc
    if (romSize == 2097152) { hookAt[0xB1] = 1; hookAt[0xF7] = 1; hookAt[0x99] = 1; hookAt[0x30] = 1; hookAt[0x32] = 1; hookAt[0xC2] = 1; } else { hookAt[0x75] = 1; hookAt[0xE1] = 1; hookAt[0xF7] = 1; hookAt[9] = 1; }   // result.inc
    if (romSize == 2097152) { hookAt[0x4C] = 1; hookAt[0x8F] = 1; hookAt[0xC4] = 1; hookAt[0x19] = 1; hookAt[0x8C] = 1; hookAt[0x67] = 1; hookAt[0xB9] = 1; hookAt[0x0D] = 1; hookAt[0x46] = 1; } else { hookAt[0x7E] = 1; hookAt[0xCF] = 1; hookAt[0xE1] = 1; hookAt[0x77] = 1; hookAt[0x80] = 1; }   // memory.inc
    if (romSize != 2097152) { hookAt[0xD1] = 1; hookAt[0x0E] = 1; hookAt[0x86] = 1; hookAt[0x81] = 1; hookAt[0x05] = 1; hookAt[0x6F] = 1; hookAt[0xE8] = 1; hookAt[0xAD] = 1; hookAt[0x06] = 1; hookAt[0xE6] = 1; hookAt[0x88] = 1; hookAt[0x1F] = 1; hookAt[0x82] = 1; hookAt[0x2B] = 1; hookAt[0x33] = 1; hookAt[0x9A] = 1; hookAt[0x5A] = 1; hookAt[0x69] = 1; hookAt[0x99] = 1; hookAt[0x8D] = 1; hookAt[0xF9] = 1; hookAt[0x6D] = 1; }   // extra.inc
    if (romSize != 2097152) { hookAt[0x0A] = 1; hookAt[0x12] = 1; hookAt[0x18] = 1; hookAt[0x4B] = 1; hookAt[0x51] = 1; hookAt[0x56] = 1; hookAt[0x7A] = 1; hookAt[0x7D] = 1; hookAt[0x8F] = 1; hookAt[0xAA] = 1; hookAt[0xCA] = 1; hookAt[0xD7] = 1; hookAt[0xDE] = 1; hookAt[0xDF] = 1; hookAt[0xF6] = 1; hookAt[0xFE] = 1; hookAt[0x8C] = 1; }   // ifFuse in extra.inc
    if (romSize == 2097152) { hookAt[0x4A] = 1; hookAt[0xCC] = 1; hookAt[0x85] = 1; hookAt[0x2A] = 1; hookAt[0x32] = 1; hookAt[0x6E] = 1; hookAt[0x90] = 1; hookAt[0xC8] = 1; hookAt[0x35] = 1; hookAt[0x40] = 1; hookAt[0x01] = 1; hookAt[0x5D] = 1; hookAt[0x78] = 1; hookAt[0xCB] = 1; hookAt[0x75] = 1; hookAt[0xDD] = 1; hookAt[0x54] = 1; hookAt[0x8C] = 1; hookAt[0x14] = 1; hookAt[0x38] = 1; hookAt[0xA9] = 1; hookAt[0x60] = 1; hookAt[0xAD] = 1; hookAt[0x10] = 1; hookAt[0x29] = 1; hookAt[0xF7] = 1; }   // ifOne there
    if (romSize == 2097152) { hookAt[0x6D] = 1; hookAt[0x3F] = 1; hookAt[0xDD] = 1; hookAt[0xF1] = 1; hookAt[0xD5] = 1; hookAt[0x68] = 1; hookAt[0x54] = 1; hookAt[0x67] = 1; hookAt[0xCD] = 1; }   // lateHook in memory.inc
    else { hookAt[0xAD] = 1; hookAt[0x94] = 1; hookAt[0x38] = 1; hookAt[0xDC] = 1; hookAt[0xC0] = 1; hookAt[0x27] = 1; hookAt[0x35] = 1; hookAt[0xC1] = 1; hookAt[0xEA] = 1; hookAt[0xE8] = 1; hookAt[0x93] = 1; hookAt[0x10] = 1; }   // and the mended sums in modern.inc
}
// Once per frame
// SMT I: once the road is chosen (flags 65 Law, 66 Chaos, 67 Neutral), the hero stays on its side. The original let him drift on by his deeds, and
// then its last scenes no longer fit together: on the Neutral road no ending could come any more.
static void roadFrame() {
    int law, chaos, mid, v, to;
    if (romSize != 2097152 || storyOn == 0) return;
    law = flag1(0x65); chaos = flag1(0x66); mid = flag1(0x67); if (law + chaos + mid != 1) return;
    v = wram[0x101C]; to = v;
    if (law != 0 && v >= 0x70) to = 0x6F;
    if (chaos != 0 && v < 0x90) to = 0x90;
    if (mid != 0) to = v < 0x70 ? 0x70 : v >= 0x90 ? 0x8F : v;
    if (to != v) { wram[0x101C] = (u8)to; wram[0x107C] = (u8)to; }
}
static void sharedFrame() { roadFrame(); if ((pad & 0x60) == 0) keyWait = 0; bookFrame(); debugFrame(); sceneFrame(); splitFrame(); visFrame(); }
// ---- X in game 1: heals the party with its own spells, as game 2 does, but in one go. ----
// Costs, effects and amounts come from the game's own tables and rules. It does not raise the dead.
static int w2(int o) { return wram[o] | wram[o + 1] << 8; }
static void set2(int o, int v) { wram[o] = (u8)v; wram[o + 1] = (u8)(v >> 8); }
static int spellCost(int s) { return rom[0x3B645 + s * 6 + 3]; }
static int spellCure(int s) { return rom[0x3B645 + s * 6 + 4] | rom[0x3B645 + s * 6 + 5] << 8; }   // the status bits it takes away
static int canCast(int m, int s) {
    int i, p, n, x = 0x1000 + m;
    if ((w2(x + 2) & 0xF604) != 0 || w2(x + 0x32) < spellCost(s)) return 0;
    if (m >= 0x180) { for (i = 0; i < 3; i++) if (w2(x + 0x3E + i * 2) == s) return 1; return 0; }   // a demon has three
    p = 0xAEDB + (w2(x + 4) & 0x7FFF) * 2; p = 0x8000 | ((rom[p] | rom[p + 1] << 8) & 0x7FFF);       // a human learns them in a fixed order
    n = ((w2(x + 0x12) >> 1) + (w2(x + 0x12) & 1) + 2 * w2(x + 0xA) + w2(x + 0x14)) >> 3;
    for (i = 0; (i == 0 || i < n) && rom[p + i] != 0xFF; i++) if (rom[p + i] == s) return 1;
    return 0;
}
static int missing(int m) { int d = w2(0x1030 + m) - w2(0x102E + m); return (w2(0x1002 + m) & 0xC000) != 0 || d < 0 ? 0 : d; }
static int healAmount(int by, int to, int s) {
    int a, i = w2(0x1012 + by), g = w2(0x1014 + by);
    if (s == 0x2C) return 9999;
    a = ((w2(0x101A + to) >> 2) + (g >> 1) + (g & 1) + (i >> 2) + (i >> 1 & 1)) * 2;
    return s == 0x2B || s == 0x2E ? a * 4 : a;
}
// Casts the best spell for whoever needs one. With test = 1 it only looks. Returns 0 when there is nothing it can do.
static int healOnce(int test) {
    int c, t, s, by, to, gain, n, best = 0, bc = 0, bt = 0, bs = 0;
    for (t = 0; t < 6; t++) {   // ailments first
        to = w2(0x700 + t * 2);
        if (to >= 0x600 || (w2(0x1002 + to) & 0xC000) != 0) continue;
        for (s = 0x2F; s <= 0x33; s++) for (c = 0; c < 6; c++) {
            by = w2(0x700 + c * 2);
            if (by >= 0x600 || (w2(0x1002 + to) & spellCure(s)) == 0 || canCast(by, s) == 0) continue;
            if (test == 0) { set2(0x1032 + by, w2(0x1032 + by) - spellCost(s)); set2(0x1002 + to, w2(0x1002 + to) & ~spellCure(s)); }
            return 1;
        }
    }
    // then the spell that gives the most HP for its cost
    for (c = 0; c < 6; c++) {
        by = w2(0x700 + c * 2);
        if (by >= 0x600) continue;
        for (s = 0x2A; s <= 0x2E; s++) {
            if (canCast(by, s) == 0) continue;
            for (t = 0; t < (s < 0x2D ? 6 : 1); t++) {
                gain = 0;
                for (n = 0; n < 6; n++) {
                    to = w2(0x700 + n * 2);
                    if (to >= 0x600 || (s < 0x2D && n != t)) continue;
                    int a = healAmount(by, to, s), d = missing(to);
                    gain += a < d ? a : d;
                }
                gain = gain * 64 / spellCost(s);
                if (gain > best) { best = gain; bc = by; bt = t; bs = s; }
            }
        }
    }
    if (best == 0) return 0;
    if (test != 0) return 1;
    set2(0x1032 + bc, w2(0x1032 + bc) - spellCost(bs));
    for (n = 0; n < 6; n++) {
        to = w2(0x700 + n * 2);
        if (to >= 0x600 || (bs < 0x2D && n != bt) || missing(to) == 0) continue;
        gain = healAmount(bc, to, bs) + ((T + n * 3) & 7);
        set2(0x102E + to, gain < missing(to) ? w2(0x102E + to) + gain : w2(0x1030 + to));
    }
    return 1;
}
static int needsHealing() {
    for (int n = 0; n < 6; n++) { int m = w2(0x700 + n * 2); if (m < 0x600 && (missing(m) > 0 || ((w2(0x1002 + m) & 0xC000) == 0 && (w2(0x1002 + m) & 0x387F) != 0))) return 1; }
    return 0;
}
static void callMenu(int to, int a) { push8(1); push16(0x8041); A = a; MX = 0; PC = to; }   // comes back to $018042
// Each time the menu would look at the chosen command
static void healMenu() {
    if (healStep == 0) {
        healStep = 1; healMsg = needsHealing() == 0 ? 1 : healOnce(1) == 0 ? 4 : 0;
        if (healMsg != 0) healStep = 3;
        callMenu(0x01808A, 0x1D);
    } else if (healStep == 1 && wram[0x9F3] == 0) {
        for (int n = 0; n < 600 && healOnce(0) != 0; n++) { }
        healStep = 2; callMenu(0x00A17E, 0);                // shows the new numbers
    } else if (healStep == 2) { healStep = 3; healMsg = needsHealing() == 0 ? 2 : 3; callMenu(0x01808A, 0x1D); }
    else { MX = 0; PC = 0x018055; }
}

// Called before a block runs, like story()
static int lineEarly;
static void shared() {
    if (PC == 0x008664 && romSize == 2097152) { T -= 16; lineEarly = 1; return; }   // game 1's line interrupt, after the gap: by our count it switches the screen on the very edge of a row, and now and then the line between view and party list blinked. On the console it is well inside the row. The time comes back when the handler ends, so the game runs on exactly as before
    if (PC == 0x00867E && lineEarly != 0) { T += 16; lineEarly = 0; return; }
    wildHook(); pageHook(); modern(); debugHook(); bookHook(); hallHook(); skillHook(); resultHook(); memHook(); sceneHook(); extraHook(); ifHook(); lateHook();
    if (romSize != 2097152 && PC == 0x3B873C) { wram[0x6DE] = 0; wram[0x6DF] = 0; }   // battle menu: Y in a spell list says "close every menu", and the game forgets to take it back here, which froze the fight
    // Magic outside battle, game 2: after a spell on an ally the cursor of the spell list still stands where that ally was, which can be an
    // empty line; A there cast spell FF and the game jumped into nowhere (the cartridge does it too). Back to the first line, and never cast FF.
    if (romSize != 2097152 && PC == 0x00B97D && wram[(0x638 + wram[0x613] * 2 + wram[0x612]) & 0x7FF] == 0xFF) { set2(0x618, 0x301); set2(0x61B, 0); set2(0x612, 0); set2(0x614, 0); wram[0x61E] = 0; }   // as 00CD53 does
    if (romSize != 2097152 && PC == 0x00B9B9 && wram[0x57E] == 0xFF) PC = 0x00B9D2;   // as if the spell could not be cast: the list again
    if (romSize != 2097152) return;
    if (PC == 0x00C367 && (w2(0xEF1) & 0x8000) == 0) {       // free to walk and no wall sign is up, so its letters must be gone; the game forgets them if its own mark got lost
        int c;
        for (c = 0x7998; c < 0x79AA; c += 2) if (vram[c] != 0) { vram[c] = 0; vram[c + 1] = 0; vramSaw(c); }
    }
    if (PC == 0x00C392) {                                   // walking view, some button is down
        if ((A & 0x80) == 0 && (A & 0x20) != 0 && keyWait == 0 && flag1(0) != 0) { quick = 1; keyWait = 1; PC = 0x00C397; }   // as if for the menu
        else if ((A & 0x80) == 0 && (A & 0x40) != 0 && keyWait == 0) { quick = 2; healStep = 0; keyWait = 1; PC = 0x00C397; }
        A = A & 0xFFCF; wram[0xF2B] = (u8)(wram[0xF2B] & 0xCF);
    }
    if (PC == 0x028125 && (wram[0xF2B] & 0xC0) == 0x40 && keyWait == 0) {   // the same for X on the streets, unless the game holds the player still
        keyWait = 1;
        if (wram[0xB14] == 0) { quick = 2; healStep = 0; MX = 0; PC = 0x02812F; }
    }
    if (quick == 0) return;
    if (PC == 0x018000) {                                   // the menu: skip its commands
        wram[0xC4F] = wram[0xC50] = wram[0x715] = wram[0x716] = 0;
        boxY = wram[0x1A74] | wram[0x1A75] << 8; boxH = wram[0x1AB4] | wram[0x1AB5] << 8;
        wram[0xED2] = wram[0xED3] = 0;
        if (quick == 1) { push16(0x8058); push16(0x9912); } else push16(0x8036);   // to the map or the message window
        MX = 0; PC = 0x01806B;
    }
    if (PC == 0x018042 && quick == 2) healMenu();
    if (PC == 0x0383A2 && quick == 2) {                     // the message is about to be read: use one of ours
        int p = 0x9B00; for (int n = healMsg, i = 0; n > 0; i++, p++) if (healText[i] == 0xFF) n--;
        wram[D + 0xC0] = (u8)p; wram[D + 0xC1] = (u8)(p >> 8); wram[D + 0xC2] = 0x3A;
    }
    if (PC == 0x01992C) PC = 0x019930;                      // no command list to put away
    if (PC == 0x019981) { MX = 0; PC = 0x0199A1; }          // and none to bring back
    if (PC == 0x01805D) {                                   // done: put the box behind the moon phase back where it was, and leave
        wram[0x1A74] = (u8)boxY; wram[0x1A75] = (u8)(boxY >> 8); wram[0x1AB4] = (u8)boxH; wram[0x1AB5] = (u8)(boxH >> 8);
        quick = 0; PC = 0x01806A;
    }
}
