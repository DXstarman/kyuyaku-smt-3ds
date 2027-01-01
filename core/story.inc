// The two games as one story (C/C# common subset). All text and pictures come from the player's own ROMs.
// Game 1: the credit cards are taken out of the ending, and it stops at the last fade instead of showing the emblem and END.
// Game 1: its opening leaves out the company logo and the spinning insignia, which the app's own title already shows.
// Game 2: no company logo or notice at the start. After game 1's ending it opens with the statue scene from its own credits.
//         Its real credits show both games' names, each under a title.

static void addChar(int c) { if (rollChars < 2048) rollText[rollChars++] = (u8)c; }
// kind: 0 name, 1 heading, 2 title
static void endLine(int start, int kind, int gap) {
    while (rollChars > start && rollText[rollChars - 1] == 0) rollChars--;
    if (rollChars == start || rollCount > 126) return;
    rollY[rollCount] = rollEnd; rollFrom[rollCount] = start; rollTo[rollCount] = rollChars; rollKind[rollCount] = kind; rollCount++;
    rollEnd += gap;
}
static int lineWidth(int n) { return (rollTo[n] - rollFrom[n]) * 8; }
// Game 1's ending script, bank $3D at $B000. Text codes are letters; the rest are commands, some with operands.
static int opSize(int c) { return c == 0xD6 || c == 0xE6 ? 5 : c == 0xD7 || c == 0xDF || c == 0xE1 || c == 0xEA ? 2 : 1; }
// Walks the script in rom1. A credit card is everything between a fade to black (D1) and the next scene (D6, D7 or E6).
// cut = 1 removes the cards from the script, cut = 0 collects their text for the credits.
static void cards(int cut) {
    int o = 0x1EB000, end = o + 0x1000, w = o, card = 0, start = rollChars, first = 1, c, n;
    while (o < end && rom1[o] != 0xFF) {
        c = rom1[o]; n = opSize(c);
        if (card != 0 && (c == 0xD6 || c == 0xD7 || c == 0xE6)) {
            if (cut == 0 && rollChars > start) { endLine(start, first, first != 0 ? 64 : 32); start = rollChars; }
            if (cut != 0 && card == 2) { rom1[w] = 0xE1; rom1[w + 1] = 7; w += 2; }   // back to the normal text speed
            card = 0;
        }
        if (card != 0) {
            if (c != 0xE1) card = 2;
            if (cut == 0) {
                if (c == 0xF9 || c == 0xFA || c == 0xD2) {
                    if (rollChars > start) { endLine(start, first, first != 0 ? 64 : 32); first = 0; start = rollChars; }
                    if (c != 0xF9) { if (first == 0) rollEnd += 32; first = 1; }
                }
                else if (c == 0xCF) { if (rollChars > start) addChar(0); }
                else if (c == 0x9B) addChar(0x40);
                else if (c == 0x5A) addChar(0x49);
                else if (c == 0x3F || c == 0x99) addChar(c == 0x3F ? 0x3F : 0x45);
                else if (c > 0 && c < 0x3F) addChar(c);
            }
        }
        else if (cut != 0) { for (int i = 0; i < n; i++) rom1[w + i] = rom1[o + i]; w += n; }
        if (c == 0xD1) { card = 1; first = 1; start = rollChars; }
        o += n;
    }
    if (cut != 0) while (w <= o) rom1[w++] = 0xFF;
}
static void addTitle(int second) {
    int s = rollChars, i;
    // "Shin Megami Tensei Credits" in game 2's letter codes: A = 0B, a = 25, space = 0
    for (i = 0; i < 18; i++) addChar(titleText[i]);
    if (second != 0) { addChar(0); addChar(0x13); addChar(0x13); }
    for (i = 18; i < 26; i++) addChar(titleText[i]);
    endLine(s, 2, 64);
}
static void storyInit() {
    int i, slot = 4;
    sharedInit();
    fadeVol = 256; handoff = 0; roll = 0; rollCount = 0; rollChars = 0; rollEnd = 0;
    if (storyOn == 0) return;
    if (romSize == 2097152) { rom1 = rom; cards(1); return; }
    // Long names in the original credits wiped out the first letters of the next name, because their sprites overlap.
    // Enough sprite slots for each line: two for a name, three for a heading.
    for (i = 0; i < 29; i++) {
        int e = 0x192417 + i * 9, need = (rom[e + 7] | rom[e + 8] << 8) < 0xA8C6 ? 3 : 2;
        if (slot + need > 0x1B) slot = 4;
        rom[e + 2] = (u8)slot; slot += need;
    }
    if (rom1 != null) { addTitle(0); cards(0); rollEnd += 64; }
    addTitle(1);
}
// "Will you keep playing?" No: both games wish a good night, ask to turn off the power and stand still for good. Here any button then leads to the
// title screen: nightOver tells the app. Game 1 stands on the waiting command D3 at 34:815E; game 2 has two jumps to themselves, 21:8780 (terminals
// and the Recording Stone) and 21:F774 (the voice), where 051D is the target and 0090 lies behind the jump.
static int nightFor, nightPad, nightOver;
static void nightFrame() {
    int at = wram[0x51D] | wram[0x51E] << 8, still = romSize == 2097152 ? ((wram[0xC0] | wram[0xC1] << 8) == 0x815E && wram[0xC2] == 0x34 && rom[0x1A015E] == 0xD3 ? 1 : 0) : ((at == 0x8780 || at == 0xF774) && (wram[0x90] | wram[0x91] << 8) == at + 3 && wram[0x92] == 0x21 ? 1 : 0);
    if (still == 0) { nightFor = 0; nightOver = 0; }
    else if (nightFor < 30) nightFor++;
    else if (pad != 0 && nightPad == 0) nightOver = 1;
    nightPad = pad;
}
// Once per frame
static void storyFrame() {
    nightFrame();
    if (handoff == 1 && fadeVol > 0) fadeVol -= 2;
    if (roll == 1 || roll == 2) {
        rollPos++;
        // The game's list starts rolling when the second title has made room for it.
        if (roll == 1 && rollY[rollCount - 1] + 224 - (rollPos >> 1) < 200) roll = 2;
        if (rollY[rollCount - 1] + 240 - (rollPos >> 1) < 0) { roll = 3; picGen++; drawGen++; }
    }
}
static void rollDraw(int y) {
    for (int n = 0; n < rollCount; n++) {
        int row = y - (rollY[n] + 224 - (rollPos >> 1));
        if (row < 0 || row > 11) continue;
        int w = lineWidth(n), x = rollKind[n] == 2 ? (256 - w) >> 1 : rollKind[n] == 1 ? 8 : w > 120 ? 248 - w : 128, colour = rollKind[n] == 2 ? 0xFE99 : 0xFFFF;
        planeUsed = planeUsed | 8;
        for (int i = rollFrom[n]; i < rollTo[n]; i++) {
            int c = rollText[i], g = rom[0x7955F + c * 24 + row * 2 + 1];
            for (int b = 0; b < 8; b++) if (c != 0 && (g >> (7 - b) & 1) != 0 && x + b >= 0 && x + b < 256) planes[3 * 65536 + y * 256 + x + b] = (u16)colour;
            x += 8;
        }
    }
}
// Runs one of game 2's own far routines, then carries on at back.
static void callFar(int to, int back, int a) { push8(back >> 16); push16(back - 1 & 0xFFFF); A = a; PC = to; }
static void farReturn() { S = (S + 3) & 0xFFFF; PC = (wram[S] << 16) | (((wram[S - 1] << 8 | wram[S - 2]) + 1) & 0xFFFF); }
// Called before a block runs when the low byte of PC matches one of the addresses below.
static void story() {
    int p;
    if (storyOn == 0) return;
    if (romSize == 2097152) {
        wrapHook();
        if (PC == 0x0FF764 && rom[0x1EB000 + (wram[0xD0F] | wram[0xD10] << 8) + 1] == 0xFF) handoff = 1;
        if (PC == 0x0FF644) handoff = 2;
        if (PC == 0x008035) PC = 0x008039;                  // company logo: the title of the whole app has shown it. The game skips it the same way when it restarts
        // The spinning insignia belongs to the title of the whole app, so the game's own opening goes straight to "199X". It is
        // left out where its music would start, also when the title screen has waited and the opening comes round again.
        if (PC == 0x0C807A && wram[S + 1] == 0x5A && wram[S + 2] == 0xC9 && wram[S + 3] == 0x0F) { farReturn(); push16(0xC97B); PC = 0x0FCA7E; }   // its set-up also turned the frame interrupt on
        return;
    }
    if (PC == 0x008035) PC = 0x008039;                      // company logo
    if (PC == 0x298508) farReturn();                        // notice
    // Any button leaves the opening out. R makes the app run faster, so it must not. After game 1 only START does: people still press A from the ending.
    if (PC == 0x3290BB) { wram[0x92D] = (u8)(wram[0x92D] & (bridge != 0 ? 15 : 239)); if (bridge != 0) wram[0x92E] = (u8)(wram[0x92E] & 31); }
    // After game 1 the opening ends with its title fading in, and a new game starts by itself: nothing to choose, no file menu.
    if (PC == 0x3290BB && bridge != 0) {
        p = (D + 0xC1) & 0xFFFF;                            // stage 1 step $0D waits for a button, step $0F fades out
        if (wram[p] == 1 && wram[p + 1] == 0x0D && ++hold >= 150) wram[p + 1] = 0x0F;
    }
    if (PC == 0x2A8CEB && bridge != 0) {                    // the file menu: do what its NEW GAME does
        bridge = 0;
        wram[0x3F7] = wram[0x3F9] = wram[0x3FA] = wram[0x34A]; wram[0x3F8] = wram[0x3FB] = wram[0x34B]; wram[0x39E] = 0;
        fC = 1; farReturn();
    }
    if (PC == 0x329FBF) {
        p = (D + 0xC1) & 0xFFFF;                            // stage and step: 0 load, 1 names, 2 statue, 3 done
        if (wram[p] >= 3) {                                 // all names shown, and the statue after them: fade the music and stop
            handoff = fadeVol > 0 ? 1 : 2; PC = 0x329FBB;
        } else if (wram[p] == 1 && wram[p + 1] == 0) {
            if (roll == 0) { roll = 1; rollPos = 0; }
            if (roll == 1) PC = 0x329FBB;                   // wait another frame
        }
    }
}
