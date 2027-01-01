// The demons only the GBA version of game 2 has (C/C# common subset). They get the numbers after the game's last one, 135-146.
// Those only SMT if... has follow from 147 (if.bin, tools/smtif/pack.cs). To the game these are ordinary demons: met, talked to and fused.
// gba.bin (tools/gba/pack.cs) puts their stats, names and pictures into free parts of the image; the game's own code uses them from
// there. Only the places where the game looks something up in a table that cannot grow are steered here. Without the file nothing changes.
static int extraAt(int id) {            // the demon's entry in the image, or 0
    int p = 0x260010 + (id - 0x135) * 32;
    if (romSize == 2097152) { p = 0x1F2010 + (id - 0x147) * 32; return id < 0x147 || id > 0x161 || rom[0x1F2000] != 0x49 || rom[0x1F2001] != 0x46 || rom[p] != 1 ? 0 : p; }
    if (id >= 0x147) { p = 0x278010 + (id - 0x147) * 32; return romSize != 2621440 || id > 0x15E || rom[0x278000] != 0x49 || rom[0x278001] != 0x46 || rom[p] != 1 ? 0 : p; }
    return romSize != 2621440 || id < 0x135 || id > 0x146 || rom[0x260000] != 0x47 || rom[0x260001] != 0x42 || rom[p] != 1 ? 0 : p;
}
static int extraMeet(int id, int l) {    // may turn up in place of an enemy of level l. With only the easter eggs on, the others keep their share, so an egg is as rare either way
    return extraAt(id) != 0 && (optIf == 0 || extraMine(id) != 0) && demonLevel(id) <= l + 4 && demonLevel(id) >= l - 4 ? 1 : 0;
}
static int rom2(int p) { return rom[p] | rom[p + 1] << 8; }
static int extraBank(int id) { return romSize == 2097152 ? 0x3E : id >= 0x147 ? 0x4F : 0x4C; }     // where its name and colours are
static int gbaAt(int id) { return id >= 0x147 ? 0 : extraAt(id); }
static int extraMine(int id) { return (id >= 0x15E ? optWild : id >= 0x147 ? optIf : optGba) != 0 && extraAt(id) != 0 ? 1 : 0; }   // can be had
static int calledFrom(int at) { return w2(S + 1) == (at & 0xFFFF) && wram[S + 3] == at >> 16 ? 1 : 0; }
static int extraThird(int unit) {        // this one would be the third in front
    int i, u, n = 0;
    if (unit >= 0x540 || gbaAt(w2(0x1004 + unit)) == 0) return 0;
    for (i = 0; i < 6; i++) { u = w2(0x400 + i * 2); if (u < 0x540 && u != unit && gbaAt(w2(0x1004 + u)) != 0) n++; }
    return n > 1 ? 1 : 0;
}
static void extraHook() {
    int i, id, p, at;
    if (romSize == 2097152) return;
    if (PC == 0x00A3D1 && calledFrom(0x00A3B5) != 0) {              // a name in a message
        p = extraAt(w2(0x808) & 0x1FF);
        if (p != 0) { set2(0xB0, rom2(p + 2)); set2(0xB2, extraBank(w2(0x808) & 0x1FF)); }
    }
    if (PC == 0x2AA50E && calledFrom(0x2AA4E6) != 0) {              // a name in the fusion and status screens
        p = extraAt(w2(0x808));
        if (p != 0) { set2(0xBC, rom2(p + 2)); set2(0xBE, extraBank(w2(0x808))); }
    }
    if (PC == 0x04AD86) {                                           // the class of a demon above FF; the end of the routine is done here
        p = extraAt(A & 0x1FF);
        if (p != 0) {
            X = rom[p + 1]; S = (S + 1) & 0xFFFF; DB = wram[S]; S = (S + 1) & 0xFFFF; i = X; setP(wram[S]);
            if ((MX & 1) == 0) X = i; farReturn();
        }
    }
    if (PC == 0x048281) {                                           // the two halves of the picture: plain tiles instead of packed ones
        at = calledFrom(0x3BE49E) != 0 ? 1 : calledFrom(0x3BE4EC) != 0 ? 2 : 0;
        id = at == 0 ? 0 : w2(0x79B) & 0x1FF; p = extraAt(id);
        if (p != 0) {
            if (at == 1) { set2(D + 0xD2, rom[p + 10] << 12); set2(D + 0xD4, rom2(p + 12)); set2(D + 0xD6, 0); }
            i = (rom[p + 8] & 0x7F) << 15 | ((rom2(p + 6) + (at - 1) * 2048) & 0x7FFF); at = (wram[0x9A] & 1) << 16 | w2(0x98);
            for (id = 0; id < 2048; id++) wram[(at + id) & 0x1FFFF] = rom[i + id];
            farReturn();
        }
    }
    if (PC == 0x3BE605) {                                           // its colours, after the game has stored the wrong ones
        p = extraAt(w2(0x79B) & 0x1FF);
        if (p != 0) {
            at = extraBank(w2(0x79B) & 0x1FF) * 0x8000 + (rom2(p + 4) & 0x7FFF); id = w2(D + 0xD0);
            for (i = 0; i < 32; i++) { wram[0x2800 + id + i] = rom[at + i]; if ((wram[D + 0xD5] & 0x80) != 0) wram[0x2600 + id + i] = rom[at + i]; }
        }
    }
    if (PC == 0x008A81 && ((w2(0x8E) & 0xF000) == 0x7000 || (w2(0x8E) & 0xF000) == 0x6000)) {   // the pieces of the picture: the game keeps these lists in bank 2B, ours are in 06 and 0F
        push8(DB); if (w2(0x8E) >= 0x7000) { DB = 6; set2(0x8E, w2(0x8E) + 0x8B90); } else { DB = 15; set2(0x8E, w2(0x8E) + 0x9960); } MX = MX | 2; Y = 0;
        wram[0x194B] = 0; wram[0x194C] = 0; wram[0x1950] = 0; wram[0x1952] = 0;
        X = (wram[0x944] >> 5 & 3) * 2; i = rom[DB * 0x8000 + (w2(0x8E) & 0x7FFF)];
        A = (A & 0xFF00) | i; wram[0x1959] = (u8)i; fN = 0; fZ = i == 0 ? 1 : 0; PC = 0x008AA9;
    }
    if (PC == 0x03846F) {                                           // the status page: the class and the name, where the game keeps only eight bits
        p = extraAt(w2(0x1004 + w2(0x638)));
        if (p != 0) X = rom[p + 1];
    }
    if (PC == 0x00A2E8 && calledFrom(0x03848F) != 0 && extraAt(w2(0x1004 + w2(0x638))) != 0) A = 0x4000 | w2(0x1004 + w2(0x638));
    if (PC == 0x3BC4AD) {                                           // a price by level
        id = w2(0x1004 + X);
        if (extraAt(id) != 0) { X = id * 32 & 0xFFFF; A = demonLevel(id) * 32; fN = 0; fZ = A == 0 ? 1 : 0; fC = 0; i = pop16(); PC = 0x3B0000 | ((i + 1) & 0xFFFF); }
    }
    if (PC == 0x29C306 && gbaAt(w2(0x1004 + X)) != 0) PC = 0x29C311;       // not offered for fusion, as in the GBA version
    if (PC == 0x1D9EE6 && extraAt(w2(0x1004 + Y)) != 0) PC = 0x1D9F55;     // nor in a list that keeps eight bits
    // Numbers from 100 up are the game's bosses; in these places it treats every one of them alike, where ours should go the ordinary demons' way.
    if (w2(0x79F) < 0x8000 && extraAt(w2(0x79F)) != 0) {
        if (PC == 0x3B8F88) { A = w2(0x79F); PC = 0x3B8F72; }       // beaten: take its picture away
        else if (PC == 0x3BA21F) PC = 0x3BA222;                     // gone after talking: the same
        else if (PC == 0x3B8D82) PC = 0x3B8D91;                     // may be talked to
        else if (PC == 0x3B912B) PC = 0x3B9134;                     // the usual battle music
        else if (PC == 0x3BCD33) PC = 0x3BCD36;                     // not proof against what bosses are proof against
        else if (PC == 0x3BD89A) PC = 0x3BD89D;
        else if (PC == 0x3BDF5A) PC = 0x3BDF5D;
    }
    // Two of them in front at most, as in the GBA version. A third is refused the way the game refuses one that is there already.
    if (PC == 0x00B199 && extraThird(X) != 0) PC = 0x00B153;
    if (PC == 0x3BAA00 && extraThird(Y) != 0) PC = 0x3BAA08;
    if ((PC == 0x3BD18D || PC == 0x3BD1F9) && extraThird(Y) != 0) PC = 0x3BD947;
    if (PC == 0x3B836D && optGba != 0 && extraAt(0x135) != 0 && ((T >> 2 ^ frameNo * 5) & 7) == 0) chipsAdd(1);   // one battle won in eight leaves a memory chip
    if (PC == 0x03C169 && extraAt(w2(0x56F)) != 0) PC = 0x03C15C;   // shown alone, outside a battle
}
// ---- The demons of SMT if...: fused like any other of their class, and met where the enemies are about as strong ----
// The game wants a demon of just that level, or the strongest of its class if that is weaker still (04EDA8). One of ours counts like the others.
static int ifBest(int race, int want, int than) {      // the demon, or 0
    int i, l, r = 0;
    if (optIf == 0) return 0;
    for (i = 0x147; i < 0x15E; i++) if (extraAt(i) != 0 && demonRace(i) == race) { l = demonLevel(i); if (l <= want && l > than) { r = i; than = l; } }
    return r;
}
// In talks the game keeps eight bits of the number, which would give one of ours the manners of an unrelated demon: it takes after the nearest of its class.
static int ifKin(int id) {
    int i, d, r = id & 0xFF, near = 999;
    for (i = 1; i < 0xFF; i++) if (demonRace(i) == demonRace(id)) { d = demonLevel(i) - demonLevel(id); if (d < 0) d = -d; if (d < near) { near = d; r = i; } }
    return r;
}
// As ingredients: the fusion screens keep the numbers of the player's demons in eight bits. There one of ours goes by the number of a demon
// that can never be fused (the game has twelve, as many as the player can have with him) and that he has not got. Worked out from the party each time.
static int ifPool(int k) { return k == 0 ? 0xDE : k < 9 ? 0xBB + k : 0xF3 + k; }
static int ifList(int what, int v) {    // 0: the number v goes by, 1: who goes by the number v; v itself when there is none
    int x, k = 0, id;
    if (what != 0 && (v < 0xBC || v > 0xFE || ifBox != 0)) return v;
    for (x = 0x10C0; x < 0x1540; x += 0x60) {
        id = w2(x + 4); if ((wram[x + 1] & 0x80) == 0 || id < 0x147 || extraAt(id) == 0) continue;
        while (k < 12 && ownSlot(ifPool(k)) != 0) k++;
        if (k > 11) return v;
        if (what == 0 && id == v) return ifPool(k);
        if (what != 0 && ifPool(k) == v) return id;
        k++;
    }
    return v;
}
static int ifReal(int v) { return ifList(1, v); }
static int ifPlain(int id) {            // nothing special in fusions?
    int p;
    for (p = 0x27F86; rom[p] != 0xFF; p += 2) if (rom[p] == id) return 0;
    for (p = 0x27F09; rom[p] != 0xFF; p += 2) if (rom[p] == id) return 0;
    for (p = 0x278AA; rom[p] != 0xFF; p += 3) if (rom[p] == id || rom[p + 1] == id) return 0;
    for (p = 0x278C9; rom[p] != 0xFF; p += 4) if (rom[p] == id || rom[p + 1] == id || rom[p + 2] == id) return 0;
    return 1;
}
static int ifLike(int id) {             // the ordinary demon of its class it counts as in a fusion, with its own level
    int i, d, k = demonRace(id), r = 0, near = 999;
    for (i = raceFirst(k); i < rom[0x22DCD + k]; i++) if (ifPlain(i) != 0) { d = demonLevel(i) - demonLevel(id); if (d < 0) d = -d; if (d < near) { near = d; r = i; } }
    return r;
}
static void ifParents(int n) {          // a fusion is worked out: the game is given ordinary demons for ours
    int i, v, a = 0;
    ifWas = 0; ifWas0 = w2(0x56F); ifWas1 = w2(0x571); ifWas2 = w2(0x573); ifIs0 = ifReal(ifWas0); ifIs1 = ifReal(ifWas1); ifIs2 = n > 2 ? ifReal(ifWas2) : ifWas2;
    for (i = 0; i < n; i++) { v = i == 0 ? ifIs0 : i == 1 ? ifIs1 : ifIs2; if (v >= 0x147 && extraAt(v) != 0) { ifWas = n; a = ifLike(v); set2(0x56F + i * 2, a); if (i == 0) ifKin0 = a; else if (i == 1) ifKin1 = a; else ifKin2 = a; } else if (i == 0) ifKin0 = v; else if (i == 1) ifKin1 = v; else ifKin2 = v; }
}
static int ifStrong(int at) {           // the level of the parent at 0-2, whom the game may have put in another order
    int i, j, v, done = 0, r = 0;
    for (j = 0; j <= at; j++) {
        v = w2(0x56F + j * 2);
        for (i = 0; i < ifWas; i++) if ((done >> i & 1) == 0 && (i == 0 ? ifKin0 : i == 1 ? ifKin1 : ifKin2) == v) { done |= 1 << i; r = demonLevel(i == 0 ? ifIs0 : i == 1 ? ifIs1 : ifIs2); break; }
    }
    return r;
}
// Dark demons and the elements move a demon up or down in the list of its class (04EF4B, 04EF7A), which goes from strong to weak: ours stand in it by level.
static int raceEnd(int r) { return rom[(romSize == 2097152 ? 0x1E74C : 0x22DCD) + r]; }
static int ifRank(int id) {             // its place there
    int i, k = demonRace(id), n = 0;
    if (id < 0x147) return (id - raceFirst(k)) * 256;
    for (i = raceFirst(k); i < raceEnd(k); i++) if (demonLevel(i) >= demonLevel(id)) n = i - raceFirst(k) + 1;
    return n * 256 - demonLevel(id) - 1;
}
static int ifStep1(int id, int down) {  // the next one in the list, or the same at its end
    int i, v, k = demonRace(id), at = ifRank(id), best = -1, near = 1 << 20;
    for (i = raceFirst(k); i < raceEnd(k); i++) { v = down != 0 ? ifRank(i) - at : at - ifRank(i); if (v > 0 && v < near) { near = v; best = i; } }
    if (optIf != 0) for (i = 0x147; i < 0x15E; i++) if (extraAt(i) != 0 && demonRace(i) == k) { v = down != 0 ? ifRank(i) - at : at - ifRank(i); if (v > 0 && v < near) { near = v; best = i; } }
    return best < 0 ? id : best;
}
static int ifNever(int id) { for (int p = 0x27F09; rom[p] != 0xFF; p += 2) if (rom[p] == id && (rom[p + 1] == 0 || (wram[0xE00 + (rom[p + 1] >> 3)] >> (rom[p + 1] & 7) & 1) == 0)) return 1; return 0; }
static void ifNote(int id, int f) { if (id == 0) return; ifMade2 = ifMade1; ifFor2 = ifFor1; ifMade1 = ifMade; ifFor1 = ifFor; ifMade = id; ifFor = f; }     // some fusions weigh three demons
static int ifGot(int f) { return ifMade != 0 && ifFor == f ? ifMade : ifMade1 != 0 && ifFor1 == f ? ifMade1 : ifMade2 != 0 && ifFor2 == f ? ifMade2 : 0; }
static void ifNew() { ifMade = 0; ifMade1 = 0; ifMade2 = 0; }
static void ifFuse() {
    int i, x;
    if (PC == 0x04EF4B || PC == 0x04EF7A) {
        x = A & 0xFF; if (ifWas > 2 && ifKin2 == x) x = ifIs2; if (ifWas != 0 && ifKin1 == x) x = ifIs1; if (ifWas != 0 && ifKin0 == x) x = ifIs0;
        if (optIf != 0 || x >= 0x147) {
            for (i = X & 0xFF; i > 0; i--) x = ifStep1(x, PC == 0x04EF7A ? 1 : 0);
            while (x < 0x147 && ifNever(x) != 0 && ifStep1(x, PC == 0x04EF7A ? 1 : 0) != x) x = ifStep1(x, PC == 0x04EF7A ? 1 : 0);      // past a boss no fusion gives, where the game would give nothing
            ifNew(); if (x >= 0x147) { i = ifLike(x); ifNote(x, i); x = i; }
            wram[0x6E0] = (u8)x; farReturn();
        }
    }
    if (PC == 0x29C306 && w2(0x1004 + X) >= 0x147 && extraAt(w2(0x1004 + X)) != 0) { wram[0x638 + Y] = (u8)ifList(0, w2(0x1004 + X)); Y++; PC = 0x29C311; }   // the list
    if (PC == 0x29C6D7 || PC == 0x29C656) A = ifReal(A);            // its name there
    if (PC == 0x29C877) {                                           // out of the list
        if (calledFrom(0x29C869) != 0) set2(0x56F + (X & 0xFF), ifReal(A & 0xFF));      // chosen: from here on by its own number
        else if (A >= 0x147 && extraAt(A) != 0) A = ifList(0, A);
    }
    if (PC == 0x29C86C) { i = w2(0x56F + (X & 0xFF) * 2); if (i >= 0x147 && extraAt(i) != 0) { A = ifList(0, i); PC = 0x29C877; } }
    if (PC == 0x04E505) ifParents(2);
    if (PC == 0x04EFAA) { ifNew(); ifParents(3); }
    if (ifWas != 0) {
        if (ifWas == 2 && PC == 0x04E57D) { wram[0x6E4] = (u8)ifStrong(0); A = (A & 0xFF00) | ifStrong(1); }
        if (ifWas == 3 && PC == 0x04F06C) { wram[0x6E4] = (u8)ifStrong(0); wram[0x6E5] = (u8)ifStrong(1); A = (A & 0xFF00) | ifStrong(2); }
        if (PC == 0x04E641) { set2(S + 1, ifIs2); set2(S + 3, ifIs1); set2(S + 5, ifIs0); }      // compared with what was made
        if (PC == 0x29ACCA || PC == 0x29CC9A || PC == 0x29CCF5 || PC == 0x29CE8F || PC == 0x29ACDF || PC == 0x29CD51 || PC == 0x29CEAA) { set2(0x56F, ifWas0); set2(0x571, ifWas1); set2(0x573, ifWas2); ifWas = 0; }
    }
    if (PC == 0x04FC18) for (i = 0; i < 3; i++) {                   // no sword is made from one of ours
        x = ifReal(w2(0x56F + i * 2));
        if (x < 0x8000 && x >= 0x147 && extraAt(x) != 0) { set2(0x566, 0xFFFF); fC = 1; farReturn(); break; }
    }
    if (PC == 0x2A8C12 && extraAt(A) != 0 && ownSlot(A) != 0) { push8(getP()); MX = 0; X = ownSlot(A) - 0x1000; PC = 0x2A8C38; }   // it leaves; the game would look for eight bits of its number
    if (PC == 0x04FBDE && extraAt(A) != 0 && ownSlot(A) != 0) { X = ownSlot(A) - 0x1000; fC = 0; i = pop16(); PC = 0x040000 | ((i + 1) & 0xFFFF); }   // what it hands down
    if (PC == 0x04FAFE && extraAt(w2(S + 1)) != 0) { x = rom[demonAt(w2(S + 1)) + 28]; for (i = 1; i < 0xFF; i++) if (rom[demonAt(i) + 28] == x) { set2(S + 1, i); break; } }
    if ((PC == 0x2ACFE8 || PC == 0x2AD00A) && X >= 0x147 && extraAt(X) != 0) X = 0;     // how often it was with the player is kept for a few demons only
}
// ---- The same demons in game 1. It keeps their numbers in 16 bits nearly everywhere, so they are fused under their own. ----
// Numbers from 100 up are bosses there too, and its tables cannot grow either: statOne and picOne in core.inc and the places below.
static int ifRound(int id, int down) {  // the next one of the class, from its end back to the start as the game does
    int x = ifStep1(id, down), k;
    if (x != id) return x;
    for (k = 0; k < 64 && ifStep1(x, 1 - down) != x; k++) x = ifStep1(x, 1 - down);
    return x;
}
static void nearReturn() { int i = pop16(); PC = (PC & 0xFF0000) | ((i + 1) & 0xFFFF); }
static int ifUnit(int x) { int id = w2(0x1004 + x); return id >= 0x147 && extraAt(id) != 0 ? id : 0; }     // the one of ours who stands there, or 0
// An easter egg: 15E-161 are zombies from Shujin Academy and St. Hermelin High School, in game 1 only. No fusion makes them; they are
// met as often as Zombie Girl and Zombie Boy. Easter eggs have their own switch, "Wild Wasteland" (optWild). Their names are long: messages leave out
// their class, and where the rest of the line has no room for 24 letters they are plain Zombie Girl and Zombie Boy.
static int schoolOne(int id) { return id >= 0x15E && id <= 0x161 && extraAt(id) != 0 ? 1 : 0; }
static int textAt() { return (wram[0xC2] & 0x7F) << 15 | (w2(0xC0) & 0x7FFF); }       // what the game's message goes on with
static int schoolLong(int id) {         // is there room for the whole name?
    int i, c, n = w2(0xA33) / 2 + (id == 0x15E ? 18 : id == 0x161 ? 16 : 17), p = textAt();
    for (i = 0; i < 24; i++) { c = rom[p + i]; if (c >= 0xF8) break; n++; }
    return n <= 24 ? 1 : 0;
}
static void ifOne() {
    int i, n, id, l, p, x;
    if (PC == 0x039632 && w2(0xC3) == 0xF429 && schoolOne(w2(0x50A)) != 0) { if (rom[textAt()] == 0xCF) set2(0xC0, w2(0xC0) + 1); nearReturn(); return; }
    // pictures
    if (PC == 0x00894A && DB == 6 && (w2(0x1947) & 0xF000) == 0x7000) { set2(0x1947, w2(0x1947) + 0x1200); DB = 0x3F; return; }   // the lists of pieces: ours are in another bank
    if (PC == 0x0088CC) { if (DB == 0x3F) DB = 6; return; }
    if (PC == 0x00BC85) {                                           // plain tiles, 2 KB at a time
        id = w2(0xE80); p = (id >> 8) == 0x7E ? extraAt(0x147 + (id & 0xFF)) : 0;
        if (p != 0) { p = rom[p + 8] * 0x8000 + (rom2(p + 6) & 0x7FFF) + X * 2048; l = 0x10000 + w2(0x93); for (i = 0; i < 2048; i++) wram[(l + i) & 0x1FFFF] = rom[p + i]; }
        return;
    }
    if (PC == 0x00BD2A && calledFrom(0x01E3AE) != 0) {              // its colours, after the game has stored the wrong ones and before it shows them
        p = extraAt(w2(S + 4) >> 3);
        if (p != 0) { p = 0x1F0000 + (rom2(p + 4) & 0x7FFF); l = 0x2500 + (((w2(0x564) >> 1) + 2 & 3) | 8) * 32; for (i = 0; i < 32; i++) { wram[l + i] = rom[p + i]; wram[l + 128 + i] = rom[p + i]; } }
    }
    // names
    if (PC == 0x039632 && w2(0xC3) == 0xF1BD) {
        if (w2(S + 1) == 0xE2EE && extraAt(w2(0xC0B)) != 0) set2(0xA39, w2(0xC0B));     // what a fusion gives: only here it keeps eight bits
        if (extraAt(w2(0xA39)) != 0) { set2(0xC3, w2(S + 1) == 0x926C && schoolOne(w2(0xA39)) != 0 && schoolLong(w2(0xA39)) == 0 ? 0xAB24 : 0xA8F2); wram[0xC5] = 0x3E; }
    }
    if (PC == 0x03926E && extraAt(w2(0xA39)) != 0) PC = 0x039264;
    if (PC == 0x00AA90 && X == 0xF1BD && extraAt(A) != 0) { push8(getP()); set2(0x90, rom2(extraAt(A) + 2)); set2(0x92, 0x3E); MX = 3; X = X & 0xFF; Y = 0; PC = 0x00AAA5; }
    // stats and class
    if (PC == 0x01B4C8 && extraAt(A) != 0) { p = demonAt(A) + Y; set2(0xB0, 0x8000 | (p & 0x7FFF)); wram[0xB2] = 0x3E; A = rom2(p); fN = A >> 15; fZ = A == 0 ? 1 : 0; MX = MX & 1; nearReturn(); return; }
    if (PC == 0x01E035 && extraAt(w2(0x50A + Y)) != 0) X = demonRace(w2(0x50A + Y));
    if (PC == 0x03E740 && extraAt(A) != 0) { A = (A & 0xFF00) | demonRace(A); MX = MX | 2; PC = 0x03E729; }
    // not a boss
    if (w2(0x50A) < 0x8000 && extraAt(w2(0x50A)) != 0) {
        if (PC == 0x01C201) PC = 0x01C204;
        else if (PC == 0x01E65D) PC = 0x01E660;
        else if (PC == 0x01E778) PC = 0x01E77B;
        else if (PC == 0x01FBCB) PC = 0x01FBD3;
        else if (PC == 0x01D675) { X = w2(0x50A); PC = 0x01D67D; }
    }
    if (PC == 0x01FCDD && ifUnit(0x600) != 0) PC = 0x01FCE5;
    if (PC == 0x01CA54 && ifUnit(0x600) != 0) PC = 0x01CA5A;
    if (PC == 0x01B6C8 && ifUnit(w2(0x526)) != 0 && demonRace(ifUnit(w2(0x526))) < 0x19) { X = w2(0x526); PC = 0x01B6D3; }     // from B9 on: the dark ones
    if (PC == 0x01B78C && ifUnit(X) != 0 && demonRace(ifUnit(X)) < 0x19) PC = 0x01B79D;
    if (PC == 0x03C614 && (MX & 2) == 0 && ifUnit(w2(0x526)) != 0) PC = 0x03C608;
    if (PC == 0x019C38 && ifUnit(Y) != 0 && bookBit(0, ifUnit(Y)) != 0) { MX = (MX | 2) & 2; PC = 0x019C5F; }                   // looked at closely: if met before
    // fusion
    if (PC == 0x03ECA9 || PC == 0x03ECCB) {
        x = w2(0xC0B);
        if (x < 0x162 && (optIf != 0 || x >= 0x147) && demonRace(x) == w2(0xC0D)) { set2(0xC0B, ifRound(x, PC == 0x03ECCB ? 1 : 0)); nearReturn(); return; }
    }
    if ((PC == 0x03EF60 || PC == 0x03EFAD) && optIf != 0) {         // the weakest of the class that is strong enough
        l = w2(0xE00); n = w2(0xE06); x = w2(0xC0D); if (n < l || n > 0xFF) n = 999;
        for (i = 0x147; i < 0x15E; i++) if (extraAt(i) != 0 && demonRace(i) == x && demonLevel(i) >= l && (demonLevel(i) < n || (demonLevel(i) == n && ((w2(0xBED) ^ w2(0xBEF)) & 1) != 0))) { n = demonLevel(i); set2(0xE04, i); set2(0xE06, n); }
    }
    if (PC == 0x03F610 && w2(0xC0B) < 0x162 && w2(0xC0B) >= 0x147) set2(0xC0B, ifStep1(w2(0xC0B), 0) + 1);                      // the game takes one off
    if (PC == 0x03F201 && (extraAt(w2(0xBED)) != 0 || extraAt(w2(0xBEF)) != 0)) {   // two dark ones of a class give the next weaker one
        x = ifRank(w2(0xBED)) < ifRank(w2(0xBEF)) ? w2(0xBED) : w2(0xBEF); set2(0xC0B, ifStep1(x, 1)); nearReturn(); return;
    }
    if (PC == 0x01E029 && X == 0 && Y == 0 && ifStep != 0) {        // enemies met by chance (01DFF7): as in game 2
        ifStep = 0; id = w2(0x50A); n = 0;
        if ((optIf != 0 || optWild != 0) && dbgFoe == 0 && id < 0xFF && ((T >> 2 ^ frameNo * 5) & 7) == 0) {
            l = demonLevel(id);
            for (i = 0x147; i < 0x162; i++) n += extraMeet(i, l);
            if (n > 0) { n = (T >> 5 ^ frameNo) % n; for (i = 0x147; i < 0x162; i++) if (extraMeet(i, l) != 0 && n-- == 0 && extraMine(i) != 0) { set2(0x50A, i); X = demonRace(i); PC = 0x01E035; } }
        }
    }
    if (PC == 0x01DFF7) ifStep = 1;
}
static void ifHook() {
    int i, n, id, l;
    if (romSize == 2097152) { ifOne(); return; }
    ifFuse();
    if (PC == 0x2AB1B0) {                                           // a talk begins: with whom, and who else is there
        if (A >= 0x147 && extraAt(A) != 0) A = ifKin(A);
        if (X >= 0x147 && extraAt(X) != 0) X = ifKin(X);
    }
    if (PC == 0x2A8C61 && calledFrom(0x2AB2A7) != 0) {              // is it with the player already? Not its kin, itself
        for (i = 0; i < 2; i++) { id = w2(0x79F + i * 2); if (id >= 0x147 && extraAt(id) != 0 && ifKin(id) == A) { A = id; break; } }
    }
    if (PC == 0x04E505) ifNew();                                 // a fusion is worked out
    if (PC == 0x04EDFF) {   // as strong as one of the game's: they share the fusions
        i = demonLevel(wram[0x80A]); if (((ifIs0 ^ ifIs1) & 1) != 0) i--;
        ifNote(ifBest(wram[0x6E2], wram[0x80C], i), wram[0x80A]);
    }
    if (PC == 0x04EDF6) {                                           // no demon of the class has just this level (the game then tries the next one): perhaps one of ours
        i = ifBest(wram[0x6E2], wram[0x80C], wram[0x80C] - 1);
        if (i != 0) { wram[0x80A] = (u8)ifLike(i); ifNote(i, wram[0x80A]); PC = 0x04EDFF; }
    }
    if (PC == 0x04EE7E || PC == 0x04EE8C || PC == 0x04EE9A) {       // the three are compared by level
        i = ifGot(wram[PC == 0x04EE7E ? 0x700 : PC == 0x04EE8C ? 0x701 : 0x702]); if (i != 0) A = (A & 0xFF00) | demonLevel(i);
    }
    if (PC == 0x04E641 && ifGot(w2(0x6E0)) != 0) { set2(0x6E0, ifGot(w2(0x6E0))); ifNew(); }   // before the parents are compared with it
    if (PC == 0x2A89F5) ifJoin = extraAt(A) != 0 ? A : 0;           // it joins: the game keeps only eight bits
    if (PC == 0x2A8A11 && ifJoin != 0) set2(0x808, ifJoin);
    if (extraAt(A) != 0) {                                          // so do these
        if (PC == 0x04B41A) { l = rom[demonAt(A) + 11]; push8(getP()); MX = 0; PC = l < 0x70 ? 0x04B3E9 : l < 0x90 ? 0x04B3F0 : 0x04B3E0; }
        if (PC == 0x2A8C61) { fC = ownSlot(A) != 0 ? 0 : 1; farReturn(); }
    }
    if (PC == 0x029252) ifStep = 1;                                 // a step brings enemies
    if (PC == 0x3B80C7 && ifStep != 0) {                            // they are chosen: once in eight times one of ours, if one is as strong
        ifStep = 0; id = w2(0x79F); n = 0;
        if (optIf != 0 && dbgFoe == 0 && id < 0xFF && ((T >> 2 ^ frameNo * 5) & 7) == 0) {
            l = demonLevel(id);
            for (i = 0x147; i < 0x15E; i++) if (extraAt(i) != 0 && demonLevel(i) <= l + 4 && demonLevel(i) >= l - 4) n++;
            if (n > 0) { n = (T >> 5 ^ frameNo) % n; for (i = 0x147; i < 0x15E; i++) if (extraAt(i) != 0 && demonLevel(i) <= l + 4 && demonLevel(i) >= l - 4 && n-- == 0) set2(0x79F, i); }
        }
    }
}
// ---- The casinos: two share the plain coins (10 makka each), two have costlier ones of their own (100 makka). The game tells them apart by where one stands. ----
static int casinoKind() { return (w2(0x418) >> 2 & 3) > 1 ? 1 : 0; }   // 1: the costlier ones
static int casinoAt() { int k = w2(0x418) >> 2 & 3; return k > 1 ? 0x3B0 + (k - 1) * 4 : 0x3B0; }
static int casinoCoins() { int p = casinoAt(); return wram[p] | wram[p + 1] << 8 | wram[p + 2] << 16; }
static int casinoAdd(int n) {   // 0 done, 1 not now, 2 more than the game can count
    int p = casinoAt(), v = casinoCoins() + n;
    if (hallAsk != 3 || n < 0) return 1;
    if (v > 999999) return 2;
    wram[p] = (u8)v; wram[p + 1] = (u8)(v >> 8); wram[p + 2] = (u8)(v >> 16); return 0;
}
// ---- The Repair Garage: how the GBA version lets the player have them. It is where the appraisers are; hall.inc puts it into their menu. ----
// Memory chips are kept in the demon book (byte 126; bit 0 of byte 127: the first one was given), so they are saved with it.
// Easter: chips and 160 x level in money. Halloween: the same, for those met in game 1. Reduce: the chips back for the same money.
// Once in 256 times it goes wrong: a Slime comes instead (or, when reducing, nothing), and what was paid is lost.
static int chips() { return book[126]; }
static void chipsAdd(int n) { n += book[126]; book[126] = (u8)(n < 0 ? 0 : n > 99 ? 99 : n); }
static int extraNeeds(int id, int what) { int p = extraAt(id); return p == 0 ? 0 : what == 0 ? rom[p + 14] : rom2(p + 14 + what * 2); }   // 0 chips, 1 and 2 demons in the way, 3 the one of game 1
static int extraFee(int id) { return demonLevel(id) * 160; }
static int extraOwned() { int n = 0; for (int x = 0x10C0; x < 0x1540; x += 0x60) if ((wram[x + 1] & 0x80) != 0 && gbaAt(w2(x + 4)) != 0) n++; return n; }
static int extraSide(int v) { return v < 0x70 ? 0 : v < 0x90 ? 1 : 2; }
static int extraDice() { return ((T ^ frameNo * 37) & 255) == 255 ? 1 : 0; }
static int extraWay(int id) {           // 0 = can be listed, 1 = not
    int a = extraNeeds(id, 1), b = extraNeeds(id, 2);
    return gbaAt(id) == 0 || extraMine(id) == 0 || ownSlot(id) != 0 || (a != 0 && ownSlot(a) != 0) || (b != 0 && ownSlot(b) != 0) ? 1 : 0;
}
// 0 = yes, 1 = not now, 2 = chips, 3 = level, 4 = money, 5 = no room, 6 = three already, 7 = Law and Chaos do not mix
static int extraMay(int id) {
    int me = extraSide(wram[0x104E]), it = extraSide(rom[demonAt(id) + 11]);
    if (hallAsk != 2 || extraWay(id) != 0) return 1;
    if (chips() < extraNeeds(id, 0)) return 2;
    if (purse() < extraFee(id)) return 4;
    if (extraOwned() >= 3) return 6;
    if (demonLevel(id) > wram[0x100A]) return 3;
    if (me + it == 2 && me != 1) return 7;
    return 0;
}
static int extraMake(int id) {          // as extraMay; 8 = it went wrong and a Slime came
    int r = extraMay(id), wrong = extraDice();
    if (r != 0) return r;
    if (wrong != 0 && ownSlot(0xFB) == 0) { r = demonAdd(0xFB, purse() - extraFee(id)); if (r == 0) { chipsAdd(-extraNeeds(id, 0)); r = 8; } return r; }
    r = demonAdd(id, purse() - extraFee(id));
    if (r == 0) chipsAdd(-extraNeeds(id, 0));
    return r;
}
static int extraReduce(int id) {        // 0 = done, 1 = not now, 4 = money, 8 = it went wrong
    int i, k, x = ownSlot(id), wrong = extraDice(), left = purse() - extraFee(id);
    if (hallAsk != 2 || gbaAt(id) == 0 || x == 0) return 1;
    if (left < 0) return 4;
    for (i = 0; i < 6; i++) if (w2(0x400 + i * 2) == x - 0x1000) return 9;      // the game's own list of those in front: return it first
    for (k = 0; k < 96; k++) wram[x + k] = 0;
    purseSet(left);
    if (wrong != 0) return 8;
    chipsAdd(extraNeeds(id, 0)); return 0;
}
static int garageMend(int k) {          // a damaged Visionary Item (visBroken in memory.inc): 0 = done, 1 = not now, 4 = money
    int i = visBroken(k);
    if (hallAsk != 2 || i < 0 || (memSide[24 + (i >> 3)] >> (i & 7) & 1) == 0 || (memSide[30] >> k & 1) != 0) return 1;
    if (purse() < 10000) return 4;
    purseSet(purse() - 10000); memSide[30] = (u8)(memSide[30] | 1 << k); return 0;
}
static int garageGift() {               // the first visit of someone strong enough
    if (optGba == 0 || extraAt(0x135) == 0 || (book[127] & 1) != 0 || wram[0x100A] < 21 || hallAsk != 2) return 0;
    book[127] = (u8)(book[127] | 1); chipsAdd(1); return 1;
}
// The appraiser's script ($21:8866) has no menu and there is no room for one: the same 20 bytes put in another order make one of a
// single line, and hall.inc gives that line and two more their words and places. Only while the option is on, and never while it runs.
static int garageByte(int on, int i) {   // on: draw anew, a menu of one line (which hall.inc takes back), "Come again!", end; choosing an item, back to the menu. Off: as it was
    int a = on != 0 ? 0x002B012A : -0x77797AFE, b = on != 0 ? 0x5F300207 : 0x7D08012A, c = on != 0 ? -0x7AFDFFFA : 0x07012A88, d = on != 0 ? 0x7D08887D : 0x065F3002;
    if (i == 16) return on != 0 ? 0x88 : 0;
    return (i < 4 ? a : i < 8 ? b : i < 12 ? c : d) >> (i & 3) * 8 & 255;
}
static void garageScript() {
    int i, at = 0x10887D, on = optVis != 0 || (optGba != 0 && extraAt(0x135) != 0) ? 1 : 0;
    if (romSize != 2621440 || (on != 0) == (rom[at] == 0x2A) || (wram[0x92] == 0x21 && w2(0x90) >= 0x8866 && w2(0x90) <= 0x888E && hallFrom != 0x21887D)) return;
    for (i = 0; i < 17; i++) rom[at + i] = (u8)garageByte(on, i);
}
