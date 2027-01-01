// Choosing which skills a fused demon keeps (C/C# common subset), only while the option is on (optSkill).
// Game 1 gives a demon three skills and never hands any down. Game 2 gives six and fills free places with some of the parents' spells.
// Here the player picks from the new demon's own skills and every spell (below 40) of its parents. Techniques of the body stay behind.
// After Yes, just before the ritual, the main program waits (interrupts go on, so music and picture do too) while the app asks.
// skillAsk: 0 nothing, 1 the app must ask, 2 answered, 3 the ritual runs and the new demon gets skillPick when it is made, 4 called off.
// Calling it off goes on as if No had been the answer; nothing has been given up yet at that point.
static int skillMost() { return romSize == 2097152 ? 3 : 6; }
static int skillCost(int s) { return s >= 0x40 ? 0 : romSize == 2097152 ? spellCost(s) : cost2(s); }   // MP
static int skillOwn(int id, int i) { return rom[demonAt(id) + 16 + i]; }        // FF = none
static int skillOf(int x, int i) { return romSize == 2097152 ? wram[x + 0x3E + i * 2] : wram[x + 0x4F + i]; }
static int skillName(int s) {           // position in the image. Names end with FF; game 1 has empty ones that do not count
    int p = romSize == 2097152 ? 0x48B47 : 0x2063E3;
    if (romSize == 2097152 && s >= 0x40) s -= s >= 0x73 ? 10 : 1;   // game 1 has no 3F, nor any from 6A to 72
    while (true) {
        if (romSize == 2097152) while (rom[p] == 0xFF) p++;
        if (s-- == 0) return p;
        while (rom[p] != 0xFF) p++;
        p++;
    }
}
static int skillParent(int i) {         // where parent 0-2 is in memory, or 0
    int x, id;
    if (romSize == 2097152) { x = w2(0xC05 + i * 2); return (i == 2 && (wram[0xA3B] & 1) == 0) || x < 0x180 || x >= 0x600 ? 0 : 0x1000 + x; }
    id = w2(0x56F + i * 2); if (id == 0xFFFF) return 0;
    for (x = 0x10C0; x < 0x1540; x += 0x60) if ((wram[x + 1] & 0x80) != 0 && w2(x + 4) == id) return x;
    return 0;
}
// The choice: skillPool holds the skills, skillFrom whose they are (0 = its own, 1-3 a parent), skillOn 1 for those the game itself would give
static void skillAdd(int s, int from) {
    int i;
    if (s == 0xFF || skillCount >= 24) return;
    for (i = 0; i < skillCount; i++) if (skillPool[i] == s) return;
    skillPool[skillCount] = s; skillFrom[skillCount] = from; skillOn[skillCount] = 0; skillCount++;
}
static void skillList() {
    int i, k, x;
    skillCount = 0;
    for (i = 0; i < skillMost(); i++) skillAdd(skillOwn(skillNew, i), 0);
    if (romSize == 2097152) for (i = 0; i < skillCount; i++) skillOn[i] = 1;
    for (k = 0; k < 3; k++) { x = skillParent(k); if (x != 0) for (i = 0; i < skillMost(); i++) if (skillOf(x, i) < 0x40) skillAdd(skillOf(x, i), k + 1); }
    if (romSize != 2097152) for (i = 0; i < 6; i++) for (k = 0; k < skillCount; k++) if (skillPool[k] == wram[0x158F + i]) skillOn[k] = 1;
}
static void skillNo(int rts) {
    int i, p;
    if (romSize != 2097152) { PC = 0x29ACA6; return; }      // where game 2 goes after No: choosing the demons again
    p = (wram[0xC2] & 0x7F) << 15 | (w2(0xC0) & 0x7FFF);     // game 1: after the question the script has F8, then 10 and a jump for No
    for (i = 3; i < 200; i++) if (rom[p - i] == 0xD3 && rom[p - i - 1] == 0x10 && rom[p - i - 2] == 0xF8) { set2(0xC0, w2(0xC0) - i); PC = rts; return; }   // the ritual command is skipped
}
static void skillWait(int rts) { push16((PC - 1) & 0xFFFF); PC = rts; T = lastT + lineLeft; }   // by way of a lone RTS back to the same place
static void skillDone() {               // the app has set skillOn
    int i, k, n = 0;
    for (i = 0; i < 6; i++) skillPick[i] = 0xFF;
    for (i = 0; i < skillCount; i++) if (skillOn[i] != 0 && n < skillMost()) skillPick[n++] = skillPool[i];
    if (romSize != 2097152) for (i = 0; i < n; i++) for (k = i + 1; k < n; k++) if (skillPick[k] < skillPick[i]) { int t = skillPick[i]; skillPick[i] = skillPick[k]; skillPick[k] = t; }   // the game keeps them in order
    skillAsk = 2;
}
static void skillStart(int id, int rts) {
    if (skillAsk == 2) { skillAsk = 3; return; }
    if (skillAsk == 4) { skillAsk = 0; skillNo(rts); return; }
    if (skillAsk != 1) {
        skillAsk = 0;
        if (optSkill == 0 || (id >= 0xFF && extraAt(id) == 0)) return;
        skillNew = id; skillList();
        if (skillCount == 0) return;
        skillAsk = 1;
    }
    skillWait(rts);
}
static void skillHook() {
    int i, p;
    if (romSize == 2097152) {
        if (PC == 0x03C5BC) {           // script command 6D; before the fusion ritual 5E follows it, which makes the new demon
            p = (wram[0xC2] & 0x7F) << 15 | (w2(0xC0) & 0x7FFF);
            if (rom[p] == 0xFE && rom[p + 1] == 0x5E) skillStart(w2(0xC0B), 0x0380BA);
        }
        if (PC == 0x0F9BE0 && skillAsk == 3) {   // it has been built at 1600 and will be copied to its place
            if (w2(0x1604) == skillNew) for (i = 0; i < 3; i++) set2(0x163E + i * 2, skillPick[i]);
            skillAsk = 0;
        }
    } else {
        if (PC == 0x29AD6C && wram[0x4000] < 2) skillStart(w2(0x6E0), 0x29AE1C);
        if (PC == 0x04FA65 && skillAsk == 3) {   // the game has just handed down skills by its own rules
            if (w2(0x6E0) == skillNew) for (i = 0; i < 6; i++) wram[0x158F + i] = (u8)skillPick[i];
            skillAsk = 0;
        }
    }
}
