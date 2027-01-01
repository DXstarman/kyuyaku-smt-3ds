// Pages and lines that are too long (C/C# common subset). Game 1's window holds seven rows of 24 letters. The English text is longer than the
// Japanese was, and in some talks (the Messian church after a donation, Vishnu, Lilith...) it ran out of the window and over the pictures in
// video memory. Where an eighth row would begin the game's own commands are used instead: FC waits for a button, FA starts a new page.
// $0A28: the row, $0A2D: the command, $0A33: twice the column, $C0: where it reads. Battles (texts from bank 3A) scroll by themselves.
static int pageAt() { return (wram[0xC2] & 0x7F) << 15 | (w2(0xC0) & 0x7FFF); }
static int pageNext() { int c; if (wram[0xC2] < 0x30 || wram[0xC2] >= 0x3A || wram[0xA3C] != 0) return 0; c = rom[pageAt()]; return c > 0 && c < 0xD0 ? 1 : 0; }   // a letter or a space comes
static void pageSwap(int at, int from) { if (rom[at] == from) rom[at] = 0xF9; }
// Game 2. Its text code starts a new line by itself at the right edge and scrolls three rows, so nothing leaves the window; but it cut words
// in two, some English messages lost their end mark and ran into the next one, and some rows scrolled away before anyone could read them.
static void pagePut(int slot, int to, int from, int mid, int add, int next, int end) {   // a message is put together anew at to: from-mid, the command add (F0: the end), next-end; slot: where the game looks up its place
    int at = (rom[slot + 2] & 0x7F) << 15 | ((rom[slot] | rom[slot + 1] << 8) & 0x7FFF), n;
    if (at != from || rom[to] != 0xFF && rom[to] != 0) return;          // another translation
    rom[slot] = (u8)to; rom[slot + 1] = (u8)(to >> 8 & 0x7F | 0x80); rom[slot + 2] = (u8)(to >> 15);
    for (n = from; n < mid; n++) { rom[to] = rom[n]; to++; }
    if (add != 0) { rom[to] = 0xFF; rom[to + 1] = (u8)(add == 0xF0 ? 0 : add); to += 2; }
    for (n = next; n < end; n++) { rom[to] = rom[n]; to++; }
}
static void pageWait(int at) { if (rom[at] == 0xFF && rom[at + 1] == 3) rom[at + 1] = 1; }   // a new line, but only after a button
static void pageTwo() {
    if (rom[0x232B2B] == 0x3D && rom[0x232B2D] == 0x39) { rom[0x232B2B] = 0; rom[0x232B2C] = 0; rom[0x232B2D] = 0; }   // the way to the Kongokai: "If you you want"
    if (rom[0x230730] == 0x32 && rom[0x230731] == 0x29 && rom[0x23073B] == 0xFF && rom[0x23073C] == 3) { for (int i = 0x23073B; i > 0x230731; i--) rom[i] = rom[i - 1]; rom[0x230731] = 0x38; rom[0x23073C] = 0; }   // the disco: "a dance conest"
    if (rom[0x24685D] == 0x25 && rom[0x24685E] == 0x4D) rom[0x24685E] = 0x47;   // the sign "Akihabara": the closing mark was a stroke
    if (rom[0x246015] == 0xFF && rom[0x246016] == 2 && rom[0x246017] == 0 && rom[0x246018] == 0x44) for (int i = 0x246017; i < 0x246200; i++) { rom[i] = rom[i + 1]; if (rom[i] == 0 && rom[i - 1] == 0xFF) break; }   // Satan's "..is the one" began with a space
    pagePut(0x107346, 0x27A000, 0x2108DA, 0x2108E5, 0xF0, 0x000000, 0x000000);   // 0057
    pagePut(0x107B0E, 0x27A00D, 0x21C28F, 0x21C2A1, 0xF0, 0x000000, 0x000000);   // 02EF
    pagePut(0x11821F, 0x27A021, 0x237AF8, 0x237B0F, 0xF0, 0x000000, 0x000000);   // 30B5
    pagePut(0x118228, 0x27A03A, 0x237B5D, 0x237B71, 0xF0, 0x000000, 0x000000);   // 30B8
    pagePut(0x11822B, 0x27A050, 0x237B73, 0x237B89, 0xF0, 0x000000, 0x000000);   // 30B9
    pagePut(0x118381, 0x27A068, 0x23A114, 0x23A15B, 0xF0, 0x000000, 0x000000);   // 312B
    pagePut(0x1183C3, 0x27A0B1, 0x23B7F6, 0x23B883, 0xF0, 0x000000, 0x000000);   // 3141
    pagePut(0x11861E, 0x27A140, 0x2421DC, 0x2421E3, 0xF0, 0x000000, 0x000000);   // 320A
    pagePut(0x118783, 0x27A149, 0x247254, 0x2472DC, 0xF0, 0x000000, 0x000000);   // 3281
    pagePut(0x1400D2, 0x27A1D3, 0x2488A5, 0x2488B2, 0x0F, 0x000000, 0x000000);   // 4046
    pagePut(0x140621, 0x27A1E2, 0x24BEB3, 0x24BECB, 0x0F, 0x000000, 0x000000);   // 420B
    pagePut(0x140642, 0x27A1FC, 0x24BFAA, 0x24BFBA, 0x0F, 0x000000, 0x000000);   // 4216
    pagePut(0x140684, 0x27A20E, 0x24C179, 0x24C185, 0x0F, 0x000000, 0x000000);   // 422C
    pagePut(0x14080A, 0x27A21C, 0x24CEA1, 0x24CEBF, 0x0F, 0x000000, 0x000000);   // 42AE
    pagePut(0x140C2D, 0x27A23C, 0x24F8B3, 0x24F907, 0x0F, 0x000000, 0x000000);   // 440F
    pagePut(0x1411C4, 0x27A292, 0x2536B3, 0x2536D0, 0x0F, 0x000000, 0x000000);   // 45EC
    pagePut(0x141383, 0x27A2B1, 0x254563, 0x25458A, 0x0F, 0x000000, 0x000000);   // 4681
    pagePut(0x1415BD, 0x27A2DA, 0x25597B, 0x2559A8, 0x0F, 0x000000, 0x000000);   // 473F
    pagePut(0x1415C0, 0x27A309, 0x2559A8, 0x2559D5, 0x0F, 0x000000, 0x000000);   // 4740
    pagePut(0x141911, 0x27A338, 0x257916, 0x257932, 0x0F, 0x000000, 0x000000);   // 485B
    pagePut(0x17007E, 0x27A356, 0x25ABDC, 0x25ABFE, 0xF0, 0x000000, 0x000000);   // 602A
    pagePut(0x141A04, 0x27A37A, 0x258723, 0x258750, 0x00, 0x258753, 0x258771);   // 48AC
    pagePut(0x141A07, 0x27A3C5, 0x258771, 0x25879E, 0x00, 0x2587A1, 0x2587BF);   // 48AD
    pagePut(0x141A0A, 0x27A410, 0x2587BF, 0x2587EC, 0x00, 0x2587EF, 0x25880D);   // 48AE
    pagePut(0x141A0D, 0x27A45B, 0x25880D, 0x25883A, 0x00, 0x25883D, 0x25885B);   // 48AF
    pagePut(0x141B78, 0x27A4A6, 0x2595E8, 0x259611, 0x67, 0x259611, 0x259625);   // 4928
    pagePut(0x141B7B, 0x27A4E5, 0x259625, 0x259650, 0x67, 0x259650, 0x259668);   // 4929
    pagePut(0x1184C2, 0x27A52B, 0x23F06F, 0x23F06F, 4, 0x23F06E, 0x23F092);   // 3196: "> was thrown outside the Center!" had lost its name (3195, the "> ", also opens "You were cast out...")
    pagePut(0x110564, 0x27A560, 0x232BF3, 0x232C01, 0, 0x210893, 0x210896);   // 21CC: "En-no-ozuno:Welcome" had no space
    pagePut(0x110453, 0x27A590, 0x22FEB5, 0x22FED1, 0, 0x22FECF, 0x22FEE6);   // 2171, in Binah: "you returned Fury's ..." gave the name of whatever item came up last, as nobody had said which: "Robe" is written out
    if (rom[0x27A5AC] == 0x37 && rom[0x27A5AD] == 0 && rom[0x27A5AE] == 0xFF && rom[0x27A5AF] == 0x1B) { rom[0x27A5AC] = 0x1C; rom[0x27A5AD] = 0x33; rom[0x27A5AE] = 0x26; rom[0x27A5AF] = 0x29; }
    if (rom[0x10F71C] == 1 && rom[0x10F71D] == 0x5F && rom[0x10F71E] == 0x26 && rom[0x10F71F] == 0xF7) rom[0x10F71D] = 0x5C;   // he offered "Switch" for going home (kaeru means both): "Go back"
    pageWait(0x225590); pageWait(0x231D69); pageWait(0x239249); pageWait(0x23A8DF); pageWait(0x23ACEE); pageWait(0x23ADFE); pageWait(0x23BB18);
    pageWait(0x23C398); pageWait(0x23D148); pageWait(0x23E663); pageWait(0x23FD1E); pageWait(0x23FD89); pageWait(0x2439AB); pageWait(0x2452FF);
}
static int pageName(int at) { int n = 0; while (n < 16 && rom[at + n] != 0xFF) n++; return n; }
static int pageWord() {                                    // the length of the word that comes after a space: pairs of letters are one byte, names are commands
    int at = (wram[0xB2] & 0x7F) << 15 | ((wram[0xB0] | wram[0xB1] << 8) & 0x7FFF), half = wram[0x1FFFF] == 0x66 ? 1 : 0, n = 0, i, k, c;
    for (i = 0; i < 40 && at < romSize - 1; i++) {
        c = rom[at];
        if (c == 0xFF) {
            k = rom[at + 1]; at += 2;
            if (k == 4 || k == 5) { for (c = 0; c < 8 && wram[0x310 + (k - 4) * 8 + c] != 0xFF; c++) n++; }
            else if (k == 0x18 || k == 0x19) n += pageName(demonName(w2(k == 0x18 ? 0x56F : 0x571) & 0x1FF));
            else if (k == 0x1B) { c = 0x204000 + (w2(0x566) & 0x1FF) * 2; n += pageName(0x200000 + ((rom[c] | rom[c + 1] << 8) & 0x7FFF)); }   // an item
            else if (k != 0x68 && k != 0x7C) return n;     // these two are pauses
        }
        else if (c >= 0xFD) at++;
        else if (c >= 0x60) {
            k = 0xF100 + (c - 0x60) * 2; at++;
            if (half == 0) { if (rom[k] == 0) return n; n++; }
            half = 0; if (rom[k + 1] == 0) return n; n++;
        }
        else { half = 0; at++; if (c == 0 || c == 0x51) return n; n++; }
    }
    return n;
}
static void pageHookTwo() {                                // a letter was read and is in the upper half of A
    int n, x = w2(0x508), wide = w2(0x50C);
    if ((A & 0xFFFF) != 0 || x == 0 || x >= wide) return;
    n = pageWord(); if (n > 0 && n * 8 <= wide && x + n * 8 + 5 >= wide) A = (wram[0x523] & 1) != 0 ? 0x6540 : 0x0340;   // the space becomes a new line; talks with demons have their own code for it
}
static void pagePart(int at, int was, int by) { if (rom[at] == (was & 255) && rom[at + 1] == was >> 8) { was += by; rom[at] = (u8)was; rom[at + 1] = (u8)(was >> 8); } }   // a part of the story that began a byte or two early
static void pageInit() {                                   // slips in the English text, put right in the running copy: a new row
    if (romSize == 2621440) pageTwo();
    if (romSize != 2097152) return;
    pageSwap(0x1B8C5D, 0xF0);                              // "...let that / happen": it had the command for a demon's name there
    if (rom[0x180ACE] == 0x8E && rom[0x180ACF] == 0x8B && rom[0x198E11] == 0xE5 && rom[0x198E14] == 0xE5) { rom[0x180ACE] = 0x14; rom[0x180ACF] = 0x8E; }   // the execution: the first two waves
    if (rom[0x180AD4] == 0x27 && rom[0x180AD5] == 0x8E && rom[0x198E27] == 0xE5 && rom[0x198E2A] == 0xE5) rom[0x180AD4] = 0x2A;   // came back whole every two rounds; all other fights in rounds go on at the second E5
    pagePart(0x182118, 0x9F70, 2); if (rom[0x1A9FB7] == 0xFE && rom[0x1A9FBA] == 8) rom[0x1A9FBA] = 7;   // the Gaian high priest never opened the doors to the armor
    pagePart(0x182406, 0x961C, 1);                         // the Messian one: "RWelcome"
    pagePart(0x18649C, 0xB83B, 2); pagePart(0x1864E4, 0xC1A6, 2); pagePart(0x186511, 0xC84D, 2);   // three lines of the Heavenly Kings that were jumped over
    pagePart(0x1820F4, 0x996F, 2);                         // and one of the man in the wheelchair
    pageSwap(0x1AD836, 0xCF); pageSwap(0x1C1288, 0xCF); pageSwap(0x1938D3, 0xCF); pageSwap(0x1C4159, 0xCF); pageSwap(0x1C3B79, 0x3F);   // one letter too wide
    if (rom[0x1BF45F] == 0x3F && rom[0x1BF460] == 0xE1 && rom[0x1BF464] == 0xCF) { rom[0x1BF460] = 0xF9; rom[0x1BF461] = 0xE1; rom[0x1BF462] = 0xFA; rom[0x1BF463] = 0xF3; rom[0x1BF464] = 0x9B; }   // the Asura Lord named two things in one row
    pageSwap(0x1BD989, 0xCF); pageSwap(0x1C2A57, 0xCF); if (rom[0x1C2A6C] == 0xF9 && rom[0x1C2A6D] == 0xF9) rom[0x1C2A6C] = 0xCF;   // Beelzebub, and "I am Beelzebub."
    if (rom[0x1C5CB5] == 0xF9 && rom[0x1C5CBA] == 0x25 && rom[0x1C5CC9] == 0x9B) {   // "off aburst of light." becomes "gave a / burst of light."
        rom[0x1C5CB5] = 0xCF; rom[0x1C5CB6] = 0x25; rom[0x1C5CB7] = 0xF9; for (int i = 0; i < 15; i++) rom[0x1C5CB8 + i] = rom[0x1C5CBB + i]; rom[0x1C5CC7] = rom[0x1C5CC8] = rom[0x1C5CC9] = 0xCF;
    }
}
static bool pageRow(int at) { return at == 0x196F2A || at == 0x1B58A2 || at == 0x1C601F || at == 0x1C6035; }   // and here one is missing: "the" "demons"
static void pageHook() {
    if (romSize != 2097152) { if (PC == 0x01F324) pageHookTwo(); return; }
    if (PC == 0x0383DE && wram[0xA2D] == 0xF9 && w2(0xA28) == 6 && pageNext() != 0) wram[0xA2D] = 0xFC;   // the end of the last row: wait
    if (PC != 0x0383C4 || pageNext() == 0) return;
    if (w2(0xA28) >= 7) { wram[0xA2D] = 0xFA; MX = 3; PC = 0x0383DE; }                                       // the letter is read after that
    else if (wram[0xA33] > 0 && pageRow(pageAt())) { wram[0xA2D] = (u8)(w2(0xA28) == 6 ? 0xFC : 0xF9); MX = 3; PC = 0x0383DE; }
}
