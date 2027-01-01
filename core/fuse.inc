// The games' own routines, called in a sandbox (C/C# common subset): what two demons make, and new demons for the compendium.
// Registers and working memory are set aside and the routine runs without interrupts, so every special rule of the game holds.
static int fuseRandom;                  // 1 = the last answer involved the game's dice
static int kA, kX, kY, kS, kD, kDB, kPC, kMX, kE, kN, kZ, kC, kV, kI, kDe, kT, kMul, kDiv, kQ, kP;
static void boxOpen() {
    kA = A; kX = X; kY = Y; kS = S; kD = D; kDB = DB; kPC = PC; kMX = MX; kE = E; kN = fN; kZ = fZ; kC = fC; kV = fV; kI = fI; kDe = fD; kT = T;
    kMul = mulA; kDiv = divA; kQ = quot; kP = prod;
    for (int i = 0; i < 8192; i++) fuseKeep[i] = wram[i];
    D = 0; fD = 0; E = 0; MX = 0; A = 0; X = 0; Y = 0;
}
static void boxClose() {
    for (int i = 0; i < 8192; i++) wram[i] = fuseKeep[i];
    A = kA; X = kX; Y = kY; S = kS; D = kD; DB = kDB; PC = kPC; MX = kMX; E = kE; fN = kN; fZ = kZ; fC = kC; fV = kV; fI = kI; fD = kDe; T = kT;
    mulA = kMul; divA = kDiv; quot = kQ; prod = kP;
}
// Runs a routine of the game until it returns. 1 = it did
static int boxRun(int to, int far) {
    int n = 0, end = (to & 0xFF0000) | 1;
    DB = to >> 16; if (far != 0) push8(to >> 16);
    push16(0); PC = to; miss = 0;
    while (PC != end && n < 20000 && sBad == 0) {
        if (joinBig != 0 && PC == 0x2A8A11) set2(0x808, joinBig);   // the game keeps only eight bits
        extraHook(); ifHook(); dispatch(); n++;
        if (miss == 1) { miss = 0; while (PC != end && !Step() && miss == 0) { } }
        if (miss != 0) break;
    }
    fuseSteps = n; miss = 0; MX = 0;
    return PC == end ? 1 : 0;
}
static int fuse(int a, int b) {         // demon number, or -1 when the two cannot be fused
    if (gbaAt(a) != 0 || gbaAt(b) != 0) return -1;      // as in the GBA version
    ifBox = 1;
    int i, r = -1, one = romSize == 2097152 ? 1 : 0, dice = one != 0 ? 0xED5 : 0x3F7;
    boxOpen();
    if (one != 0) {
        set2(0xBED, a); set2(0xBEF, b); set2(0xBF1, 0); wram[0xA3B] = 2; set2(0xC37, 1);
        if (boxRun(0x03EA77, 0) != 0) { r = w2(0xC0B); if (r > 0x1FF || r == 0xFF) r = -1; }
    } else {
        set2(0x56F, a); set2(0x571, b); set2(0x573, 0xFF);
        if (boxRun(0x04E505, 1) != 0 && fC == 0 && wram[0x6E0] != 0xFF) r = w2(0x6E0) & 0x1FF;
    }
    ifBox = 0; ifWas = 0;
    fuseRandom = 0;
    for (i = 0; i < 5; i++) if (wram[dice + i] != fuseKeep[dice + i]) fuseRandom = 1;
    boxClose();
    return r;
}

// ---- Compendium: every demon that has been with the player can be had again for money ----
static int demonPrice(int id) { int l = demonLevel(id); return 200 + l * 40 + l * l * 16; }
static int purseAt() { return romSize == 2097152 ? 0x405 : 0x305; }
static int purse() { int p = purseAt(); return wram[p] | wram[p + 1] << 8 | wram[p + 2] << 16; }
static int ownSlot(int id) {            // where the player keeps this demon, or 0
    int one = romSize == 2097152 ? 1 : 0;
    for (int x = one != 0 ? 0x1180 : 0x10C0; x < (one != 0 ? 0x1600 : 0x1540); x += 0x60) if ((wram[x + 1] & 0x80) != 0 && w2(x + 4) == id) return x;
    return 0;
}
static void purseSet(int v) { int p = purseAt(); wram[p] = (u8)v; wram[p + 1] = (u8)(v >> 8); wram[p + 2] = (u8)(v >> 16); }
static int demonAdd(int id, int left) { // the demon joins and this much money is left. 0 = done, 5 = no room
    int i, x = 0, ok = 0;
    boxOpen();
    if (romSize == 2097152) {           // as the cathedral does: built like an enemy, then copied to a free place
        for (i = 0x1180; i < 0x1600 && x == 0; i += 0x60) if ((wram[i + 1] & 0x80) == 0) x = i;
        if (x != 0) {
            set2(0x50A, id); set2(0x50C, 0xFFFF); set2(0x506, demonRace(id)); set2(0x524, 0); set2(0x50E, 1); set2(0x510, 0);
            ok = boxRun(0x01E09E, 1);
            for (i = 0; i < 96; i++) newDemon[i] = wram[0x1600 + i];
        }
    } else {
        A = id; joinBig = extraAt(id) != 0 || id > 255 ? id : 0; ok = boxRun(0x2A89F5, 1); joinBig = 0; if (fC != 0) ok = 0;
        if (ok != 0) x = ownSlot(id);
        if (x != 0) for (i = 0; i < 96; i++) newDemon[i] = wram[x + i];
    }
    boxClose();
    if (ok == 0 || x == 0) return 5;
    for (i = 0; i < 96; i++) wram[x + i] = newDemon[i];
    purseSet(left);
    return 0;
}
// 0 = done, 1 = not now, 2 = already there, 3 = level too high, 4 = not enough money, 5 = no room
static int demonBuy(int id) {
    int left = purse() - demonPrice(id);
    if (gbaAt(id) != 0 || bookBit(64, id) == 0 || hallAsk != 1) return 1;             // only at a fusion master
    if (ownSlot(id) != 0) return 2;
    if (demonLevel(id) > wram[0x100A]) return 3;
    if (left < 0) return 4;
    return demonAdd(id, left);
}
