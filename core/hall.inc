// The compendium's line in the fusion masters' own menus (C/C# common subset), only while the option is on (optBook).
// Game 2's appraisers get theirs from here too, with the Repair Garage (extra.inc) as hallAsk = 2, and the casinos' cashiers one for 3DS Play Coins, hallAsk = 3.
// Both games describe a menu in their scripts as a list of words with what each leads to; one more is slipped in before the way out.
// Choosing it sets hallAsk and shows the menu again. The app draws the compendium over it and clears hallAsk when it is closed.
// The new word goes into the copy of the image in memory: game 1 has free space there, game 2 a word left over from testing (BGM1).

static int hallWord(int i) {   // "Compendium" in the games' letters
    if (i == 0) return 13;
    if (i == 1) return 51;
    if (i == 2) return 49;
    if (i == 3) return 52;
    if (i == 4) return 41;
    if (i == 5) return 50;
    if (i == 6) return 40;
    if (i == 7) return 45;
    if (i == 8) return 57;
    if (i == 9) return 49;
    return 255;
}
static int coinWord(int i) {   // "Play Coins" in game 2's letters
    if (i == 0) return 26;
    if (i == 1) return 48;
    if (i == 2) return 37;
    if (i == 3) return 61;
    if (i == 4) return 81;
    if (i == 5) return 13;
    if (i == 6) return 51;
    if (i == 7) return 45;
    if (i == 8) return 50;
    if (i == 9) return 55;
    return 255;
}
static void hallInit() {
    int i, at = romSize == 2097152 ? 0x18A040 : 0x6685;
    hallAsk = 0; hallFrom = 0;
    if (romSize == 2097152) rom[at++] = 0xCF;   // a space, as before the other lines
    for (i = 0; i < 11; i++) rom[at + i] = (u8)hallWord(i);
    if (romSize == 2097152) { hookAt[0x49] = 1; hookAt[0xB2] = 1; hookAt[1] = 1; hookAt[0x32] = 1; rom[0x18A050] = 0x40; rom[0x18A051] = 0xA0; }
    else { hookAt[0xF7] = 1; hookAt[0x37] = 1; }
}
static void hallPairs() {   // the longer list, for game 1
    int i, n = hallLines, p = (hallFrom >> 16 & 0x7F) << 15 | (hallFrom & 0x7FFF);
    if (hallFrom == 0 || romSize != 2097152) return;
    for (i = 0; i < n * 2 + 2; i++) rom[0x18A000 + i] = i < n * 2 - 2 ? rom[p + i] : i == n * 2 - 2 || i == n * 2 - 1 ? (u8)0xFE : rom[p + i - 2];
}
static void hallHook() {
    int i, n, p, two = 0, three = 0;
    if (romSize == 2097152) {
        if (PC == 0x038749) {               // a menu: A = its lines - 1, the script pointer at the first of its pairs (word, label)
            hallFrom = 0; n = (A & 0xFF) + 1; p = (wram[0xC2] & 0x7F) << 15 | (w2(0xC0) & 0x7FFF);
            if (optBook == 0 || n > 5) return;
            for (i = 0; i < n; i++) { if (rom[p + i * 2] == 7) two = 1; if (rom[p + i * 2] == 8) three = 1; }
            if (two == 0 || three == 0) return;
            hallFrom = wram[0xC2] << 16 | w2(0xC0); hallLines = n;
            hallPairs();
            wram[0xC2] = 0x31; set2(0xC0, 0xA000);
            A = A + 1;
        }
        if (PC == 0x0387B2 && hallFrom != 0 && wram[0xC2] == 0x31 && w2(0xC0) == 0xA000 + hallLines * 2 + 2) { wram[0xC2] = (u8)(hallFrom >> 16); set2(0xC0, hallFrom + hallLines * 2); }
        if (PC == 0x039632 && w2(0xA39) == 0xFE) { set2(0xA39, 0); set2(0xC3, 0xA050); wram[0xC5] = 0x31; }   // the word, by way of a list of one
        if (PC == 0x038301 && hallFrom != 0 && (A & 0xFF) == 0xFE) {
            hallAsk = 1; n = 2; p = (hallFrom >> 16 & 0x7F) << 15 | (hallFrom & 0x7FFF);
            for (i = 3; i < 80 && n == 2; i++) if (rom[p - i] == 0xFA) n = i;       // back to the question, which starts a new page
            wram[0xC2] = (u8)(hallFrom >> 16); set2(0xC0, hallFrom - n);
            i = pop16(); PC = 0x030000 | ((i + 1) & 0xFFFF);
        }
    } else {
        if (PC == 0x03C5F7) {               // a menu just read: words at 0638, where they lead at 0678, A = lines
            hallFrom = 0; n = A;
            if (w2(0x90) == 0x892C && wram[0x92] == 0x21 && n == 4) {   // the casinos' cashier: his four lines and "Play Coins", which shares its place with "Compendium"
                if ((optCoin & 1) == 0) return;
                hallFrom = 0x218919; for (i = 0; i < 11; i++) rom[0x6685 + i] = (u8)coinWord(i); rom[0x6691] = 0xFF;
                wram[0x63C] = 0x3A; set2(0x680, 0x8919);
                A = 5; return;
            }
            if (w2(0x90) == 0x8884 && wram[0x92] == 0x21 && n == 1) {   // the appraiser's, see garageScript(): Analyze Item, Repair Garage, Leave
                hallFrom = 0x21887D; set2(0x90, 0x8881);
                wram[0x638] = 8; wram[0x639] = 0x5D; wram[0x63A] = 0x1F; set2(0x678, 0x8887); set2(0x67A, 0x887D); set2(0x67C, 0x8881);
                A = 3; return;
            }
            if (optBook == 0 || n > 7) return;
            for (i = 0; i < n; i++) { if (wram[0x638 + i] == 0x32) two = 1; if (wram[0x638 + i] == 0x33) three = 1; }
            if (two == 0 || three == 0) return;
            hallFrom = w2(0x90) - n * 3 - 2; for (i = 0; i < 11; i++) rom[0x6685 + i] = (u8)hallWord(i); rom[0x6691] = 0xFF;   // as many words as before, or those after it would move up
            wram[0x638 + n] = 0x3A; set2(0x678 + n * 2, hallFrom);   // after the others: their places stay
            A = n + 1;
        }
        if (PC == 0x03C637 && hallFrom != 0) { n = wram[0x638 + wram[0x613] * 2 + wram[0x612]]; if (n == 0x3A) hallAsk = hallFrom == 0x218919 ? 3 : 1; if (n == 0x5D && hallFrom == 0x21887D) { garageScript(); hallAsk = 2; } }
    }
}
