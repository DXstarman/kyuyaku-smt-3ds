// For the sharper picture (runtime/source/sharp.inc): the app lays the screen out anew, so in the rows of the view (0-118) the pieces go
// to planes of their own (C/C# common subset). 0: see-through sprites, blended half and half by the app; 1: scenery; 2: people and demons;
// 3: frames, windows, letters and the small sprites that belong to them. Rows 224-255 of plane 2 hold rows 0-31 of game 1's enemy icons.
// The tile of layer 3 (frames, windows, letters) at a place of the last picture, as in video memory
// They are kept as they were when the picture was finished: right after it the game writes the next one's into video memory, and the app looks later.
static int splitDone; static int tileFrom;   // where the kept piece of video memory begins, + 1; 0 none
static void splitKeep() {
    int i, from = (lineState[60 * 16 + 2] & 0xFC) << 9 & 65535;
    splitDone = splitOn;   // how this picture was drawn
    if (splitOn == 0 || (lineState[60 * 16 + 2] & 3) != 0) { tileFrom = 0; return; }
    for (i = 0; i < 2048; i += 4) { tileKept[i] = vram[from + i]; tileKept[i + 1] = vram[from + i + 1]; tileKept[i + 2] = vram[from + i + 2]; tileKept[i + 3] = vram[from + i + 3]; }
    tileFrom = from + 1;
}
static int splitTile(int x, int y) {
    int sc = lineState[y * 16 + 2] & 255, sx = ((lineState[y * 16 + 7] & 1023) + x) & 1023, sy = ((lineState[y * 16 + 7] >> 16 & 1023) + y + 1) & 1023;
    int e = ((sc & 0xFC) << 9) + ((sy >> 3 & 31) << 6) + ((sx >> 3 & 31) << 1) + ((sc & 1) != 0 && (sx & 256) != 0 ? 2048 : 0) + ((sc & 2) != 0 && (sy & 256) != 0 ? ((sc & 1) != 0 ? 4096 : 2048) : 0);
    if (tileFrom > 0 && e >= tileFrom - 1 && e < tileFrom + 2047) { e -= tileFrom - 1; return tileKept[e] | tileKept[e + 1] << 8; }
    return vram[e & 65535] | vram[(e + 1) & 65535] << 8;
}
// A row of game 1's panel as it is under the windows: the letters of the party list are on layers 1, 2 and 4 (mode 0), which the game leaves as they are when it opens a window on layer 3
static void splitUnder(int y) {
    int n, x, s = y * 16, on = lineState[s + 3] >> 8 & 11;
    for (x = 0; x < 256; x++) underRow[x] = (u16)pal[0];
    if ((lineState[s + 1] >> 8 & 7) != 0) return;
    for (n = 3; n >= 0; n--) if ((on >> n & 1) != 0) {
        int sc = n < 2 ? lineState[s + 1] >> (16 + n * 8) & 255 : lineState[s + 2] >> (n * 8 - 16) & 255, from = (lineState[s + 2] >> (16 + n * 4) & 15) << 13, sy = ((lineState[s + 5 + n] >> 16 & 1023) + y + 1) & 1023;
        for (x = 0; x < 256; x++) {
            int sx = ((lineState[s + 5 + n] & 1023) + x) & 1023;
            int e = ((sc & 0xFC) << 9) + ((sy >> 3 & 31) << 6) + ((sx >> 3 & 31) << 1) + ((sc & 1) != 0 && (sx & 256) != 0 ? 2048 : 0) + ((sc & 2) != 0 && (sy & 256) != 0 ? ((sc & 1) != 0 ? 4096 : 2048) : 0);
            int t = vram[e & 65535] | vram[(e + 1) & 65535] << 8, b = (t & 0x4000) != 0 ? sx & 7 : 7 - (sx & 7), r = (t & 0x8000) != 0 ? 7 - (sy & 7) : sy & 7;
            int a = (from + (t & 1023) * 16 + r * 2) & 65535, k = (vram[a] >> b & 1) | (vram[a + 1] >> b & 1) << 1;
            if (k != 0) underRow[x] = (u16)pal[n * 32 + (t >> 10 & 7) * 4 + k];
        }
    }
}
static int ownPage;   // game 1's status pages. They have the frame of a view at row 60, but its side goes on at row 117, where a view has its lower corner. The map's does too; its pictures come from another place in video memory
static void splitFrame() {   // once per frame, before the picture
    int on = splitOpt != 0 && (ppu[5] & 7) == 1 ? 1 : 0, was = tileFrom;
    tileFrom = 0; ownPage = romSize == 2097152 && (ppu[5] & 7) == 1 && (ppu[0x0B] & 15) != 4 && (splitTile(12, 60) & 0x3FF) == 0xFC && (splitTile(12, 117) & 0x3FF) == 0xFC ? 1 : 0; tileFrom = was;
    if (on != 0) { int kept = tileFrom; tileFrom = 0; int t = splitTile(12, 60) & 0x3FF; tileFrom = kept; if (romSize == 2097152 ? t != 0xFC : t != 0xBB) on = 0; }   // only with the frame of the view: not in titles and other pictures
    if (ownPage != 0) on = 0;   // all of it is one page: split at row 119 its letters were cut there
    if (on != 0 && romSize == 2097152 && fighting() != 0) on = 2;   // 2: with icons
    if (on != splitOn) { splitOn = on; picGen++; drawGen++; }
}
