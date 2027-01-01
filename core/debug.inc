// The Debug page for both games (C/C# common subset): warping, any demon, any fight. Nothing here happens unless the player asks for it.
// dbgDo waits until the player is free to walk: 1 = warp to dbgPos (x, y << 8), dbgMap, dbgDir; 2 = fight demon dbgFoe - 1. dbgFree: when that last was
// (in a dungeon), dbgOver: the same on a map seen from above. The games' own code does the work: game 1's stairs, game 2's map change.
static void debugHook() {
    int one = romSize == 2097152 ? 1 : 0;
    if (one != 0) {
        if (PC == 0x01B299 && dbgFoe > 0) {                // the enemies are chosen and about to be built: one of these instead
            set2(0x50A, dbgFoe - 1); set2(0x50C, 0xFFFF); set2(0x506, demonRace(dbgFoe - 1)); set2(0x524, 0); set2(0x50E, 1); set2(0x510, 0); dbgFoe = 0;
        }
        if (PC == 0x00C367) {
            dbgFree = frameNo;
            if (dbgBack != 0) { dbgBack = 0; MX = dbgMX; }
            if (dbgDo == 1) {
                dbgDo = 0; wram[0x40D] = wram[0x40E] = (u8)dbgDir;
                push16(0xC366); push8(getP()); MX = 0; X = dbgPos; A = dbgMap; PC = 0x00CF59;
            } else if (dbgDo == 2) {
                dbgDo = 0; dbgBack = 1; dbgMX = MX; wram[0x455] = 1; wram[0x456] = 0; wram[0x457] = 0; push16(0xC366); MX = 3; PC = 0x00D31B;
            }
        }
        if (PC == 0x0280CD) {
            dbgOver = frameNo;
            if (dbgDo == 1) { dbgDo = 0; wram[0x70C] = (u8)dbgPos; wram[0x70D] = (u8)(dbgPos >> 8); wram[0x40D] = wram[0x40E] = (u8)dbgDir; wram[0x710] = (u8)dbgMap; wram[0xC4F] = 1; }
        }
        return;
    }
    if (PC == 0x3B80C7 && dbgFoe > 0) { set2(0x79F, dbgFoe - 1); set2(0x7A1, 0xFFFF); dbgFoe = 0; }
    if (PC == 0x028410 || PC == 0x01AF13 || PC == 0x009244) {   // the last: after a pass of the walking loop, which wipes 0738
        if (PC == 0x028410) dbgFree = frameNo; if (PC == 0x01AF13) dbgOver = frameNo;
        if (dbgDo == 1 && PC != 0x028410 && debugFree() != 0) {                                   // both loops end on the top bit of 0738, and the map is built anew
            dbgDo = 0; wram[0x418] = (u8)dbgPos; wram[0x419] = (u8)(dbgPos >> 8); wram[0xFB] = (u8)dbgDir; wram[0xFC] = 0; wram[0x41A] = wram[0xFD] = (u8)dbgMap; set2(0x738, 0x8000);
            if (PC == 0x009244) wram[0x35A] = 1;            // to another inside, not out of the door
        } else if (dbgDo == 1 && PC == 0x028410) {          // leaves the walking loop with nothing to do, and comes to 009244
            MX = 0; A = 1; PC = 0x0280A6;
        } else if (dbgDo == 2 && PC == 0x028410) {
            dbgDo = 0; MX = 3; PC = 0x029252;                  // where a step starts one
        }
    }
}
// 0 = busy, 1 = on a map seen from above, 2 = in a dungeon. Game 2's mark for a battle stays after it, so only the walking counts
static int debugFree() { int a = frameNo - dbgFree, b = frameNo - dbgOver; return dbgFree > 0 && a >= 0 && a < 20 ? 2 : dbgOver > 0 && b >= 0 && b < 20 ? 1 : 0; }
// 0 = it will happen (or has), 1 = not now, 2 = only inside
static int debugAsk(int what, int pos, int map, int dir, int foe) {
    if (debugFree() == 0) return 1;
    if (what == 2 && debugFree() != 2) return 2;
    dbgPos = pos; dbgMap = map; dbgDir = dir & 3; dbgFoe = what == 2 ? foe + 1 : 0; dbgDo = what;
    return 0;
}
// Everyone in the party and in the COMP: HP and MP full; raise: also the dead and the ill
static void debugHeal(int raise) {
    int x, one = romSize == 2097152 ? 1 : 0, hp = one != 0 ? 0x2E : 0x10;
    for (x = 0x1000; x < (one != 0 ? 0x1600 : 0x1540); x += 0x60) {
        if ((wram[x + 1] & 0x80) == 0) continue;
        if (raise != 0) set2(x + 2, 0);
        if (raise == 0 && w2(x + hp) == 0) continue;
        set2(x + hp, w2(x + hp + 2)); set2(x + hp + 4, w2(x + hp + 6));
    }
}
static void debugFrame() {                                  // the switches: 1 = HP and MP stay full, 2 = every enemy has 1 HP
    int x, one = romSize == 2097152 ? 1 : 0, hp = one != 0 ? 0x2E : 0x10;
    if (storyOn == 0 || (wram[0x1001] & 0xC0) == 0) return;
    if ((dbgSet & 1) != 0) debugHeal(0);
    if ((dbgSet & 2) != 0 && fighting() != 0) for (x = one != 0 ? 0x1600 : 0x1540; x < (one != 0 ? 0x1900 : 0x1840); x += 0x60)
        if ((wram[x + 1] & 0x80) != 0 && w2(x + hp) > 1) set2(x + hp, 1);
}
