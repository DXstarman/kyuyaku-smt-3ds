// The dungeons of game 1 for real 3D (C/C# common subset). The map is a grid of 128x64 squares at $04:8000, two bytes each: four
// walls of two bits (north, east, south, west from the top; 0 none, 1 wall, 3 doorway) and a kind (bit 7: nothing there).
// The game draws a corridor from strips of tiles, 19 across; strips 3-15 of a wall right ahead are the wall seen flat. sceneTile
// looks such a strip up in the game's own tables, so the textures are made from whatever graphics the area has loaded.
// The original's perspective is not a true one (sizes halve with each square). The 3D camera that fits best stands 0.75 squares behind
// the middle of the square, 1.25 from the wall ahead; horizon at row 65 of the 112, the floor 23/128 below it, the ceiling 43/128 above.
static int sceneViewOne;   // sceneView holds game 1's table
static int sceneTwo() { return romSize != 2097152 ? 1 : 0; }   // game 2: the same kind of map at $05:BDE5, but its views are put together from pieces
static int sceneWall(int x, int y, int side) {
    if (x < 0 || x > 127 || y < 0 || y > 63) return 0;
    return rom[(romSize != 2097152 ? 0x2BDE5 : 0x20000) + y * 256 + x * 2] >> (6 - side * 2) & 3;
}
static int sceneKind(int x, int y) { return x < 0 || x > 127 || y < 0 || y > 63 ? 128 : sceneTwo() != 0 ? 0 : rom[0x20001 + y * 256 + x * 2]; }
static int rom4(int p) { return rom[0x18000 + p] | rom[0x18001 + p] << 8; }       // bank 04, p = 8000-FFFF
// Game 2 keeps 27 pieces ($05:84E9, seven words each: place, then the data for the three kinds of wall, twice as there are two sets of
// styles). Numbers 3, 11 and 20 are the walls right ahead after 0-2 squares, each the left half; the right half is its mirror image.
// A piece is 14 rows of tiles, plain or packed (runs of the same tile or of tiles in a row).
static void scenePiece(int at, int col, int mirror, int to) {
    int p = 0x28000 + (at & 0x7FFF), head = rom[p], wide = (head & 127) + 1, left = wide * 14, n = 0, hi = 0, c, run, lo, t, x;
    p++;
    while (left > 0) {
        if ((head & 128) == 0) { lo = rom[p]; hi = rom[p + 1] & 0xDF; p += 2; run = 1; c = 0; }
        else {
            c = rom[p]; p++;
            if ((c & 14) != 0) { hi = c & 0xDF; continue; }
            run = (c >> 4) + 1; lo = rom[p]; p++;
        }
        t = hi << 8 | lo;
        while (run > 0 && left > 0) {
            x = n % wide; x = mirror != 0 ? col + wide - 1 - x : col + x;
            if (x >= 0 && x < 32) sceneView[to + n / wide * 32 + x] = mirror != 0 ? t ^ 0x4000 : t;
            hi = t >> 8;                          // stays for the next run
            if ((c & 1) != 0) t++;
            n++; left--; run--;
        }
    }
}
static int sceneTileOne(int kind, int far, int col, int row) {   // game 1: from the game's own tables
    int ray = 0, first = 0, wide = 0, set, p, n;
    for (ray = 0; ray < 19; ray++) {
        n = rom[0x1AF8 + ray * 2] / 14;
        if (col < first + n) { wide = n; break; }
        first += n;
    }
    set = rom[0x1AD2 + ray * 2]; p = rom4(rom4(rom4(0xC400 + kind * 2) + set * 2) + far * 2);
    n = col - first;
    if (ray < 10) return rom4(p + (n * 14 + row) * 2);
    return rom4(p + ((wide - 1 - n) * 14 + row) * 2) ^ 0x4000;
}
static void sceneViews() {   // the view with a wall of each kind after 0-2 squares, in game 1 0-3 (always the same: looked up once)
    int kind, far, to, row, p, alt = (wram[0xFF] & 128) != 0 ? 1 : 0;
    if (sceneTwo() == 0) {
        if (sceneViewOne == 0) { sceneViewOne = 1; for (kind = 0; kind < 4; kind++) for (far = 0; far < 4; far++) for (p = 0; p < 448; p++) sceneView[(kind * 4 + far) * 448 + p] = sceneTileOne(kind, far, p & 31, p >> 5); }
        return;
    }
    sceneViewOne = 0;
    for (kind = 0; kind < 4; kind++) for (far = 0; far < 3; far++) {
        to = (kind * 3 + far) * 448;
        scenePiece(alt != 0 ? 0xBCC5 : 0xBBA7, 0, 0, to); scenePiece(alt != 0 ? 0xBCC5 : 0xBBA7, 16, 1, to);
        if (kind == 0) continue;
        row = 0x284E9 + (far == 0 ? 3 : far == 1 ? 11 : 20) * 14; p = row + kind * 2 + alt * 6; p = rom[p] | rom[p + 1] << 8;
        scenePiece(p, rom[row + 1], 0, to); scenePiece(p, rom[row + 1] + (rom[0x28000 + (p & 0x7FFF)] & 127) + 1, 1, to);
    }
}
static int sceneTile(int kind, int far, int col, int row) {   // a column (0-31) and row (0-13) of the view when a wall of this kind stops the eye after far squares
    if (sceneTwo() != 0) return sceneView[(kind * 3 + (far > 2 ? 2 : far)) * 448 + row * 32 + col];
    if (sceneViewOne == 0) sceneViews();
    return sceneView[(kind * 4 + far) * 448 + row * 32 + col];
}
static int scenePix(int kind, int far, int x, int y) {   // colour number of a pixel of the view, 256x112
    int t = sceneTile(kind, far, x >> 3, y >> 3), fx = (t & 0x4000) != 0 ? x & 7 : 7 - (x & 7), fy = (t & 0x8000) != 0 ? 7 - (y & 7) : y & 7;
    int a = ((ppu[0x0B] >> 4 & 15) << 13) + (t & 1023) * 32 + fy * 2;
    int p = (vram[a & 65535] >> fx & 1) | (vram[a + 1 & 65535] >> fx & 1) << 1 | (vram[a + 16 & 65535] >> fx & 1) << 2 | (vram[a + 17 & 65535] >> fx & 1) << 3;
    return (t >> 10 & 7) << 4 | p;
}
static void sceneDecode(int to, int kind, int far, int y) {   // columns 64-191 of a row of the view into sceneLine: what scenePix gives for each, but tile by tile
    int col, i, t, a, p, q, start = (ppu[0x0B] >> 4 & 15) << 13, n = to + 64;
    for (col = 8; col < 24; col++) {
        t = sceneTile(kind, far, col, y >> 3); a = start + (t & 1023) * 32 + ((t & 0x8000) != 0 ? 7 - (y & 7) : y & 7) * 2;
        p = vram[a & 65535] | vram[a + 1 & 65535] << 8; q = vram[a + 16 & 65535] | vram[a + 17 & 65535] << 8; a = (t >> 10 & 7) << 4;
        for (i = 0; i < 8; i++) { int s = (t & 0x4000) != 0 ? i : 7 - i; sceneLine[n] = (u8)(a | (p >> s & 1) | (p >> s + 8 & 1) << 1 | (q >> s & 1) << 2 | (q >> s + 8 & 1) << 3); n++; }
    }
}
// The original keeps running underneath. While the 3D view is on, the layer with the corridor leaves out every tile that is still
// as the game's own corridor drawing made it (sceneMap); what the game puts over it, such as portraits, differs and is drawn.
static int sceneLive() { return sceneOpt != 0 && storyOn != 0 ? 1 : 0; }
// An escape in game 1 moves the player back a square at once, but the game shows it only after "Started to run...": until then the old place counts
// (sceneStay 1). A step onto stairs, a way out, a shop or a room with a scene changes the place too, before the game shows what comes; then the
// eye waits in the doorway (2, and 3 once the game looks at the square), so that no empty room is seen first. It goes on when the player can walk again
// or another view is built, and at once, without walking (sceneCut), when someone appears in the room.
static int sceneX() { return sceneStay != 0 ? sceneStayX : sceneTwo() != 0 ? wram[0x418] : wram[0x70C]; }
static int sceneY() { return sceneStay != 0 ? sceneStayY : sceneTwo() != 0 ? wram[0x419] & 0x3F : wram[0x70D]; }
static int sceneNear() { return sceneStay > 1 ? 1 : 0; }
static int sceneDoes(int x, int y) {   // does something happen on this square that takes the player out of the view?
    int k;
    if (x < 0 || x > 127 || y < 0 || y > 63) return 0;
    if (sceneTwo() == 0) { k = sceneKind(x, y); k = (k & 128) != 0 ? 0 : k & 15; return k == 4 || (k > 5 && k < 15 && k != 10) ? 1 : 0; }
    k = rom[0x2BDE6 + y * 256 + x * 2] & 63;   // the game's tables at $02:8754 (before the view is built) and 87BB (after)
    return k == 29 || (k > 2 && k < 18 && k != 10) ? 1 : 0;
}
static void sceneStep() {   // the place is about to change by a step forward
    int two = sceneTwo(), x = wram[two != 0 ? 0x418 : 0x70C], y = wram[two != 0 ? 0x419 : 0x70D] & 0x3F, dir = wram[two != 0 ? 0xFB : 0x40D] & 3;
    if (sceneDoes(x + (dir == 1 ? 1 : dir == 3 ? -1 : 0), y + (dir == 2 ? 1 : dir == 0 ? -1 : 0)) != 0) { sceneStay = 2; sceneStayX = x; sceneStayY = y; }
}
static int sceneHere() {   // on the map, and not in one of the dark squares, where the player is meant to see nothing: there the original stays
    int x, y;
    if (sceneTwo() != 0) return wram[0x418] < 128 && (wram[0x304] & 128) == 0 ? 1 : 0;
    x = sceneX(); y = sceneY();
    return x < 128 && y < 64 && (rom[0x20001 + y * 256 + x * 2] & 128) == 0 ? 1 : 0;
}
static void sceneHook() {
    int i;
    if (sceneTwo() != 0) {
        if (PC == 0x0286DB) sceneStep();
        if ((PC == 0x0287AA || PC == 0x028877) && sceneStay == 2) sceneStay = 3;
        if (PC == 0x028410 || (PC == 0x05811F && sceneStay == 3)) sceneStay = 0;
        if (PC == 0x05811F) {   // the view is ready
            for (i = 0; i < 896; i++) sceneMap[i] = wram[0xA00 + i]; sceneGen++;
            sceneBusy = 30; sceneBuilt = 1;
        }
        if (PC == 0x058119 || PC == 0x058125) { sceneBusy = 60; if (PC == 0x058125) sceneSteps++; }   // the picture half way through a turn or a step
        return;
    }
    if (PC == 0x01C2B2) { sceneStay = 1; sceneStayX = wram[0x70C]; sceneStayY = wram[0x70D]; }
    if (PC == 0x01C2DE || (sceneStay == 1 && fighting() == 0)) sceneStay = 0;
    if (PC == 0x00C944) sceneStep();
    if (PC == 0x00CDCB && sceneStay == 2) sceneStay = 3;
    if (sceneStay > 1 && (PC == 0x00C367 || (PC == 0x0098B9 && sceneStay == 3))) sceneStay = 0;
    if (PC == 0x0098B9) {   // the view is ready and will go to video memory next
        for (i = 0; i < 896; i++) sceneMap[i] = wram[0x15000 + i];
        for (i = 0; i < 896; i++) sceneMap[2048 + i] = wram[0x15800 + i]; sceneGen++;
        sceneBusy = 30; sceneBuilt = 1;
    }
    if (PC == 0x009C0D || (sceneOn != 0 && (PC == 0x00C9D3 || PC == 0x00CA5B))) sceneBusy = 60;   // a turn, from its first picture on (the last two): pictures in between until the view is built again
    if (PC == 0x009846) { sceneBusy = 60; sceneSteps++; }   // a step, or a bump against a wall: the picture half way
}
static int scenePerson() {   // someone stands in the view: sprites that do not belong to the frames
    int n;
    if ((ppu[0x2C] & 16) == 0) return 0;
    for (n = sceneTwo() != 0 ? 32 : 64; n < 128; n++) if (oam[n * 4 + 1] > 7 && oam[n * 4 + 1] < 104 && (oam[n * 4 + 3] >> 4 & 3) >= 2 && (oam[512 + (n >> 2)] >> ((n & 3) * 2) & 1) == 0) return 1;
    return 0;
}
// In fights: do all squares that differ from the view as it was built differ only in their colours, all in the same way? Then 256 * the old palette
// + the new one + 1. The original does this for a single frame when someone of the party is hit; up to build 9.9.1 it was taken for a picture in between.
static int sceneFlashes(int at) {
    int i, a, b, was = 0;
    for (i = 0; i < 896; i += 2) {
        a = sceneMap[i] | sceneMap[i + 1] << 8; b = vram[at + i] | vram[at + 1 + i] << 8;
        if (a == b) continue;
        if (((a ^ b) & 0xE3FF) != 0) return 0;
        a = (a >> 10 & 7) << 8 | (b >> 10 & 7) + 1;
        if (was != 0 && a != was) return 0;
        was = a;
    }
    return was;
}
static void sceneFrame() {   // once per frame, before the picture
    if ((sceneStay == 3 || (sceneStay == 2 && sceneTwo() == 0)) && scenePerson() != 0) { sceneStay = 0; sceneCut++; }   // the room and whoever is in it appear together
    int i, on = 0, odd = 0, hide = 0, two = sceneTwo(), map = two != 0 ? 0x40 : 0x29, at = two != 0 ? 0x8000 : 0x5000;
    if (sceneBuilt == 0 && frameNo - walkFrame < 3 && (two != 0 || (w2(0xEF1) & 0x8000) == 0) && ppu[8] == map) { for (i = 0; i < (two != 0 ? 896 : 2944); i++) sceneMap[i] = vram[at + i]; sceneBuilt = 1; drawGen++; }   // after loading: nothing is over the view while the player can walk
    if (sceneLive() != 0 && sceneBuilt != 0 && (ppu[5] & 7) == 1 && ppu[8] == map && ((ppu[0x2C] | ppu[0x2D]) & 2) != 0 && sceneHere() != 0) {
        int seen = (two != 0 ? wram[0x7A5] & 1 : inFight) != 0 ? sceneFlashes(at) : 0;   // a hit: for a moment the walls have other colours
        if (seen != 0) { sceneFlash = seen; sceneFlashLeft = 8; }   // until a picture has shown it, see game_scene_texture
        else if (sceneFlashLeft > 0 && --sceneFlashLeft == 0) sceneFlash = 0;
        for (i = 0; i < 896; i += 2) if (vram[at + i] != sceneMap[i] || vram[at + 1 + i] != sceneMap[i + 1]) odd++;
        if (odd == 0 || seen != 0) { sceneOdd = 0; if (sceneBusy > 0 && sceneBusy <= 30 && (two != 0 || sceneOn == 0 || (hofs[1] & 511) == 0)) sceneBusy = 0; } else sceneOdd++;
        if (sceneBusy > 0) sceneBusy--;
        hide = sceneBusy > 0 || seen != 0 || (odd > 0 && sceneOdd < 7) ? 2 : 1;       // 2: also what differs, as it is a picture in between
        on = hide == 2 ? sceneOn != 0 ? 1 : 0 : odd < 330 ? 1 : 0;
    } else { sceneOdd = 0; sceneFlash = 0; sceneFlashLeft = 0; }
    if (on == 0) hide = 0;
    if (hide != sceneOn) { if (hide == 0 || sceneOn == 0) drawGen++; sceneOn = hide; picGen++; }   // between 1 and 2 only the rows of the view differ, see sameLine
    sceneFull = 0;
    if (hide == 1 && odd == 0 && two == 0) { sceneFull = 1; sceneApart = 0; for (i = 2048; i < 2944; i++) if (vram[at + i] != sceneMap[i]) sceneApart |= 1 << (i >> 1 & 31); }
}
// Game 2: textures for three distances from the game's own drawings, as it has other colours for each. Three times four squares as below;
// rows 68-115 of the first square are boards (sceneBoards), see sceneColour for rows 116-127. The walls begin at row sceneTop of the view and end
// at sceneEnd: outside of the wooden buildings lamps reach over their upper edge and the feet of pillars onto the floor. 128 more than a colour number: that of the empty view, to be left out.
static int sceneBoards() { return wram[0xFF] >> 4 == 2 ? 1 : 0; }   // the wooden buildings: floor and ceiling of boards
static int sceneTall() {   // from the horizon up to the ceiling, in rows at the wall right ahead. In game 1 pipes, signs, gates and pillars reach above the 43 of the plain corridors
    int a = wram[0x710];
    if (sceneTwo() != 0) return (wram[0xFF] & 128) != 0 ? 74 : 43;
    if (a == 6 || a == 9 || a == 13 || a == 16 || a == 27) return 68;
    if (a == 7 || a == 8 || a == 17 || a == 23) return 66;
    if (a == 11 || a == 12 || a == 15 || a == 18) return 79;
    return a == 19 || a == 20 ? 56 : 43;
}
static int sceneTop() { return sceneTwo() == 0 ? 65 - sceneTall() : sceneBoards() != 0 ? 22 : sceneTall() > 43 ? -11 : 16; }
static int sceneEnd() { return sceneTwo() == 0 ? 87 : sceneBoards() != 0 ? 87 : 91; }
static void sceneNumbersTwo() {
    int f, k, j, same = -1, x, y, r, px, d, e, n, to, plain = -1, wall = -1, top = sceneTop(), rows = sceneEnd() - top + 1, roof = 65 - sceneTall(), boards = sceneBoards();
    sceneViews();
    for (f = 0; f < 3; f++) for (k = 0; k < 4; k++) for (y = 0; y < 116; y++) {
        to = f * 65536 + k * 16384 + y * 128;
        if (y < (k == 0 ? 68 : rows > 68 ? rows : 68)) {
            if (k == 0) { for (x = 0; x < 128; x++) sceneNum[to + x] = 0; continue; }
            r = top + (y < rows ? y : rows - 1); e = r < 0 && f == 0 ? 1 : f;   // what is above the screen comes from the wall one square farther
            d = 65 + ((r - 65) >> e);
            j = ((k * 4 + e) * 256 + d) * 2 + (r < roof || r > 87 ? 1 : 0);
            if (y > 0 && j == same) { for (x = 0; x < 128; x++) sceneNum[to + x] = sceneNum[to + x - 128]; continue; }   // farther walls: the same row again
            same = j;
            if (wall != (k * 4 + e) * 256 + d) { wall = (k * 4 + e) * 256 + d; sceneDecode(256, k, e, d); }
            if (e == 0 && (j & 1) == 0) { for (x = 0; x < 128; x++) sceneNum[to + x] = sceneLine[320 + x]; continue; }
            if (plain != d) { plain = d; sceneDecode(0, 0, 0, d); }
            for (x = 0; x < 128; x++) { px = 128 + ((x - 64) >> e); n = sceneLine[256 + px]; sceneNum[to + x] = (u8)((r < roof || r > 87) && n == sceneLine[px] ? n | 128 : n); }
        }
        else if (f + k > 0) { for (x = 0; x < 128; x++) sceneNum[to + x] = sceneNum[y * 128 + x]; }   // the ceiling and the floor are the same in all of them
        else {
            d = 1280 - ((y - 68) % 24 * 2 + 1) * 512 / 48;               // distance from the eye, 1024 = one square
            r = y < 92 ? 65 - 43 * 1280 / d : 65 + 23 * 1280 / d;
            if (boards == 0) r = y < 92 ? (y - 68) % 12 : 111 - (y - 92) % 12;   // rock and flesh: the pattern of the nearest rows
            if (r < 0) r = 0; if (r > 111) r = 111;
            if (plain != r) { plain = r; sceneDecode(0, 0, 0, r); }
            for (x = 0; x < 128; x++) {
                px = boards == 0 ? 64 + x : 128 + (x - 64) * 1280 / d; if (px < 64) px = 64; if (px > 191) px = 191;
                sceneNum[to + x] = sceneLine[px];
            }
        }
    }
}

static int sceneBeams() { return wram[0xFF] >> 4 == 1 || wram[0xFF] == 0x58 ? 1 : 0; }   // a pipe or beam under the ceiling at the edge of every square
static int sceneRowPlain(int r) { int n = scenePix(0, 0, 128, r); return (n & 0x6F) == 0x2F ? sceneInk[r] : pal[n]; }   // colours 2F and 3F change from line to line
static int sceneBright(int c) { return (c >> 11 & 31) + (c >> 6 & 31) + (c >> 1 & 31); }
static int sceneRowColour(int r) {
    int c = sceneRowPlain(r), i, o;
    if (sceneBeams() != 0 && r < 60) for (i = -3; i < 4; i += 6) if (r + i >= 0) { o = sceneRowPlain(r + i); if (sceneBright(o) < sceneBright(c)) c = o; }   // the 3D view has its own
    return c;
}
static int sceneShare(int c, int part) {   // a colour times part / 256
    return (c >> 11 & 31) * part >> 8 << 11 | ((c >> 6 & 31) * part >> 8) << 6 | ((c >> 1 & 31) * part >> 8) << 1 | 1;
}
static int sceneRows(int first, int last) {   // how bright these rows are without walls
    int x, y, sum = 0;
    for (y = first; y <= last; y++) for (x = 66; x < 190; x += 9) { int n = scenePix(0, 0, x, y), c = (n & 0x6F) == 0x2F ? sceneInk[y] : pal[n]; sum += (c >> 11 & 31) + (c >> 6 & 31) + (c >> 1 & 31); }
    return sum * 2 / (last - first + 1);
}
static int sceneColour(int f, int x, int y) {   // a pixel of the 512x128 texture for this distance
    int r, z, n;
    if (y >= 116) {   // floor (116-121) and ceiling (122-127) by distance from the eye: 64 columns are a square, the eye is at column 64
        z = x * 2 + 1 - 128;                      // 128 = one square
        r = z < 1 ? (y < 122 ? 111 : 0) : y < 122 ? 65 + 3680 / z : 65 - sceneTall() * 160 / z;
        return sceneRowColour(r < 0 ? 0 : r > 111 ? 111 : r);
    }
    n = sceneNum[f * 65536 + (x >> 7) * 16384 + y * 128 + (x & 127)]; if (n > 127) return pal[n & 127] & 0xFFFE;
    n = pal[n];
    if (y >= 68 && f > 0) {   // boards: the same ones, but as dark as the rows there
        int near = y < 92 ? sceneRows(2, 22) : sceneRows(88, 109), then = y < 92 ? (f == 1 ? sceneRows(23, 40) : sceneRows(41, 48)) : (f == 1 ? sceneRows(78, 87) : sceneRows(74, 77));
        n = sceneShare(n, near < 1 ? 0 : then >= near ? 256 : then * 256 / near);
    }
    return n;
}
// The colour numbers of the textures, four squares of 128x128: nothing, wall, passage, doorway. Rows 0-65 the wall, 68-91 the
// ceiling and 92-115 the floor from the wall (first row) to the middle of the square. Taller walls reach down to row 101, with the
// floor in rows 104-127; their ceiling is plain, and only in the first square.
static int sceneGlow() { int a = wram[0x710]; return sceneTwo() == 0 && (a == 5 || a == 10 || a == 24 || a == 25) ? 1 : 0; }   // the areas full of light
static int scenePlain(int first, int last) {   // the commonest colour of the middle of these rows with a wall two squares ahead
    int y, i, c, n, best = 0, most = 0;
    for (y = first; y <= last; y++) {
        c = scenePix(1, 1, 128, y); n = 0; for (i = 0; i < 8 * (last - first + 1); i++) if (scenePix(1, 1, 124 + (i & 7), first + (i >> 3)) == c) n++;
        if (n > most) { most = n; best = c; }
    }
    return best;
}
static void sceneNumbers() {
    int k, x, y, r, px, d, e, glow = sceneGlow();   // where it gets lighter with distance the floor has that in its colours, so only one of them is used
    int area = wram[0x710], roof, ground, beam, tall = sceneTall(), top = sceneTop(), to, far, wide, last = -1, line;
    if (sceneTwo() != 0) { sceneNumbersTwo(); return; }
    roof = scenePlain(0, 20); ground = scenePlain(90, 111); beam = roof;
    if (area == 11 || area == 12 || area == 15 || area == 18) for (y = 24; y < 42 && beam == roof; y++) beam = scenePix(1, 2, 128, y);   // the steel gates have beams across
    for (k = 0; k < 4; k++) for (y = 0; y < (tall > 43 ? 128 : 116); y++) {
        // each row is one colour (d) or comes from row r of the wall after far squares; wide: 1024 as it is, more or less for the floor and ceiling
        to = k * 16384 + y * 128; d = -1; far = 0; wide = 1024; r = top + y;
        if (tall > 43) {
            if (y >= 104) { if (k == 0) d = ground; e = 1280 - ((y - 104) * 2 + 1) * 512 / 48; r = 65 + 23 * 1280 / e; if (r < 90) r = 90; wide = e; }
            else if (k == 0) d = y >= 68 && y < 71 && beam != roof ? beam : tall == 56 && y == 68 ? scenePix(1, 1, 128, 32) : tall == 56 && y == 75 ? scenePix(1, 1, 128, 16) : roof;   // the temple has a panel in every square
            else if (r < 0) { far = 1; r = 65 + ((r - 65) >> 1); }   // above the screen: from the same wall one square farther
            else if (r > 87) r = 87;
        } else {
            r = y >= 66 && y < 68 ? 87 : 22 + y;
            if (y >= 68) {
                e = 1280 - ((y - 68) % 24 * 2 + 1) * 512 / 48;               // distance from the eye, 1024 = one square
                r = y < 92 ? 65 - 43 * 1280 / e : 65 + 23 * 1280 / e; wide = e;
                if (r < 0) r = 0; if (y < 92 && r > 20) r = 20; if (y >= 92 && r < 90) r = 90;   // without the line along the wall
            }
            if (k == 0 || (glow != 0 && y >= 68)) d = glow != 0 ? scenePix(1, 1, 128, y < 92 ? 0 : 111) : y >= 92 ? ground : y < 71 ? beam : roof;
        }
        if (d >= 0) { for (x = 0; x < 128; x++) sceneNum[to + x] = (u8)d; continue; }
        line = (k * 4 + far) * 256 + r; if (line != last) { last = line; sceneDecode(0, k, far, r); }
        if (far != 0) for (x = 0; x < 128; x++) sceneNum[to + x] = sceneLine[128 + ((x - 64) >> 1)];
        else if (wide == 1024) for (x = 0; x < 128; x++) sceneNum[to + x] = sceneLine[64 + x];
        else for (x = 0; x < 128; x++) { px = 128 + (x - 64) * 1280 / wide; sceneNum[to + x] = sceneLine[px < 64 ? 64 : px > 191 ? 191 : px]; }
    }
}
static int sceneDoorTop() {   // the row where a doorway begins: from the drawing of an open one, which the tall styles do not have
    int r;
    if (sceneTall() > 43) return 32;
    for (r = 24; r < 50; r++) if ((sceneNum[2 * 16384 + (r - sceneTop()) * 128 + 64] & 15) == 0) return r;
    return 32;
}
// How bright the wall ahead is after 0-3 squares, 0-9999: the game has darker (in four areas lighter) tiles for each distance.
static int sceneLight(int far) {
    if (sceneTwo() != 0 && far == 3) { int a = sceneLight(1), b = sceneLight(2); return a > 0 ? b * b / a : 0; }   // game 2 has no wall there
    int x, y, sum = 0, top = far == 0 ? 24 : far == 1 ? 45 : far == 2 ? 56 : 61, end = far == 0 ? 86 : far == 1 ? 76 : far == 2 ? 70 : 67, half = far == 0 ? 60 : far == 1 ? 30 : far == 2 ? 15 : 7;
    for (y = top; y < end; y++) {
        sceneDecode(256, 1, far, y);
        for (x = 384 - half; x < 384 + half; x++) { int c = pal[sceneLine[x]]; sum += (c >> 11 & 31) + (c >> 6 & 31) + (c >> 1 & 31); }
    }
    return sum * 100 / ((end - top) * half * 2);
}
