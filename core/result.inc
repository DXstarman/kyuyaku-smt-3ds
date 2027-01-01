// The fusion master's last list names the demon each choice would give, under RESULT, where the game had only a sign.
// Both games can write that name themselves (it was left in behind held buttons); this turns it on, moves the heading and clears the sign.
// Choices that give nothing keep the game's sign for that.
static bool resultLast() { return wram[0xB3C] + 1 == wram[0xA3B]; }     // game 1: choosing the last demon
static bool resultIs() { return w2(0xC0B) < 0x100 || extraAt(w2(0xC0B)) != 0; }
static void resultHook() {
    int i, p;
    if (romSize == 2097152) {
        if (PC == 0x03E2B1 && resultLast() && resultIs()) PC = 0x03E2BE;       // writes the name at 28
        else if (PC == 0x03E2F7 && resultLast()) PC = 0x03E342;                         // its class would go over it
        else if ((PC == 0x03E599 || PC == 0x03E630) && resultLast()) { if (resultIs()) PC += 4; else wram[0xA33] = 0x28; }
        else if (PC == 0x039632 && resultLast() && w2(0xC3) == 0xFF89 && wram[0xA33] == 0x24) wram[0xA33] = 0x28;   // "1st Choice"
        else if (PC == 0x03E3C2 && resultLast()) {
            for (i = 5; i >= 0; i--) set2(0x12E + i * 2, w2(0x12A + i * 2));
            set2(0x12A, 0x20CF); set2(0x12C, 0x20CF);
        }
    } else {
        if (PC == 0x29C375 && wram[0x159E4] == 0x1C && wram[0x159E6] == 0x0F) {
            for (i = 11; i >= 0; i--) wram[0x159E8 + i] = wram[0x159E4 + i];
            for (i = 0; i < 4; i++) wram[0x159E4 + i] = 0;
        }
        if (PC == 0x29CDE1 || PC == 0x29CDF7) {
            p = 0x10000 + ((X - 4) & 0xFFFF);
            if (w2(0x6E0) != 0xFFFF) { set2(0x3FE, w2(0x808) & 0xFF00); PC = 0x29CDE6; }   // in the sign's colour: the new demon's alignment
            else { set2(p + 4, w2(p)); PC = 0x29CE09; }
            set2(p, w2(p + 2));
        } else if (PC == 0x29CE09) set2(0x3FE, 0);
    }
}
