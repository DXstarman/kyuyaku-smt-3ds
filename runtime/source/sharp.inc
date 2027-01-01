// The sharper picture: the screens with a view and frames laid out anew for the whole 400x240. Only the view with its people and demons
// is enlarged, one and a half times and evenly; frames, windows and letters are the game's own pixels, one for one, taken from the
// planes (core/sharp.inc). Longer frames are the same frames with their straight parts longer. A screen that is not exactly one of the
// known kinds (maps, status pages, anything with a window in an unusual place) is drawn as without the option. While windows open and
// close there are pictures in between that are none of them: then the last good one stays for a moment (sharpLook).
// All numbers are places on the original's 256x224 (from) and on the 3DS's screen (to).
typedef struct { int why, first, kind, held, zoom, window, panel; bool icons; int left, leftTall, mid, midEnd, midTall, right, rightTall, bottom, cards, clean, was, tall, box, boxEnd, boxTop, boxLow; bool menu, two, names; } Sharp; static Sharp sh;   // kind: 0 none, 1 or 2 the game
static C3D_Tex tableTex; static u16 *table, *tableUp; static bool tableNew, tableAll;   // game 1's party list, kept for when a window covers it: rows 135-222
static u16 sharpAt(int x, int y) { return view.planes[3 * 65536 + y * 256 + x]; }
// The scenery (0) and the people and demons (1), one and a half times as large. Every new pixel has one of the original's colours: the
// original is taken three times as large with its slanting lines continued, then of each four pixels the commonest colour stays, or
// the darkest, which keeps the outlines whole. Rows 11-108. The scenery only while it stands still, as it takes a few milliseconds.
static struct { C3D_Tex tex; u16 *up; unsigned sum, row[98], made[98]; int seen[98]; int late, since; bool any, good, whole; } crisp[2];   // row: a sum over each row, made: the sums the texture was made from, seen: how often the row had been drawn, whole: all of it was made that way
static int inkOf(u16 c) { return c ? (c >> 11 & 31) * 3 + (c >> 6 & 31) * 6 + (c >> 1 & 31) : 9999; }
static u16 oneOf(u16 a, u16 b, u16 c, u16 d) {
    if (a == b) { if (c == d && c != a) return inkOf(c) < inkOf(a) ? c : a; return a; }
    if (a == c) { if (b == d) return inkOf(b) < inkOf(a) ? b : a; return a; }
    if (a == d) { if (b == c) return inkOf(b) < inkOf(a) ? b : a; return a; }
    if (b == c || b == d) return b;
    if (c == d) return c;
    int m = inkOf(a), k; if ((k = inkOf(b)) < m) { m = k; a = b; } if ((k = inkOf(c)) < m) { m = k; a = c; } if (inkOf(d) < m) a = d;
    return a;
}
static void thrice(const u16 *s, int from, int to, u16 *o) {   // a row, three rows of three times the width: o, o + 768, o + 1536
    for (int x = from; x < to; x++) {
        const u16 *q = s + x; int l = x > 0 ? -1 : 0, r = x < 255 ? 1 : 0; u16 b = q[-256], d = q[l], e = q[0], f = q[r], h = q[256], *p = o + x * 3;
        p[0] = p[1] = p[2] = p[768] = p[769] = p[770] = p[1536] = p[1537] = p[1538] = e;
        if (b == h || d == f) continue;
        u16 a = q[l - 256], c = q[r - 256], g = q[l + 256], i = q[r + 256];
        if (d == b) p[0] = d;
        if ((d == b && e != c) || (b == f && e != a)) p[1] = b;
        if (b == f) p[2] = f;
        if ((d == b && e != g) || (d == h && e != a)) p[768] = d;
        if ((b == f && e != i) || (h == f && e != c)) p[770] = f;
        if (d == h) p[1536] = d;
        if ((d == h && e != i) || (h == f && e != g)) p[1537] = h;
        if (h == f) p[1538] = f;
    }
}
static bool mapHere;   // a map drawn in squares: enlarged plainly, so that its squares and lines stay straight
static bool isMap(int p) {   // the same again eight pixels on, nearly everywhere, and not just empty
    int same = 0, all = 0, change = 0;
    for (int y = 14; y < 106; y += 3) { const u16 *q = view.planes + p * 65536 + y * 256; for (int x = 24; x < 224; x++) { all++; same += q[x] == q[x + 8]; change += q[x] != q[x + 1]; } }
    return same * 100 > all * 85 && change * 12 > all;
}
static void plainMake(int n) {
    crisp[n].whole = false;
    const u16 *s = view.planes + (n + 1) * 65536 + 11 * 256; u16 *up = crisp[n].up;
    for (int y = 0; y < 147; y++) { const u16 *q = s + y * 2 / 3 * 256; u16 *o = up + y * 512; for (int x = 0; x < 256; x += 2, o += 3) { o[0] = o[1] = q[x]; o[2] = q[x + 1]; } }
    GSPGPU_FlushDataCache(up, 512 * 256 * 2); sceneUpload(up, &crisp[n].tex, 512, 256);
}
static void crispMake(int n) {
    if (mapHere) { plainMake(n); return; }

    static u16 six[6 * 768]; const u16 *s = view.planes + (n + 1) * 65536; u16 *up = crisp[n].up;
    bool all = !crisp[n].whole, some = false; const unsigned *sum = crisp[n].row, *old = crisp[n].made;
    for (int y = 0; y < 98; y += 2) {   // only what has changed: a pair of rows is made from itself and its neighbours
        if (!all && sum[y] == old[y] && sum[y + 1] == old[y + 1] && (y == 0 || sum[y - 1] == old[y - 1]) && (y == 96 || sum[y + 2] == old[y + 2])) continue;
        some = true; memset(up + y * 3 / 2 * 512, 0, 512 * 3 * 2);
        const u16 *q = s + (11 + y) * 256; int at = 0;
        while (at < 256) {   // stretch by stretch: what is empty in both rows stays empty
            int from = at, to; const unsigned *a = (const unsigned *)q, *b = a + 128;
            while (from < 256 && !(a[from >> 1] | b[from >> 1])) from += 2;
            if (from == 256) break;
            to = from + 2; for (int gap = 0; to + gap < 256 && gap < 8; ) if (a[(to + gap) >> 1] | b[(to + gap) >> 1]) { to += gap + 2; gap = 0; } else gap += 2;
            at = to; from = from > 2 ? from - 2 : 0; to = to < 254 ? to + 2 : 256;
            thrice(q, from, to, six); thrice(q + 256, from, to, six + 2304);
            for (int j = 0; j < 3; j++) { const u16 *t = six + j * 1536; u16 *o = up + (y * 3 / 2 + j) * 512; for (int x = from * 3 / 2; x < to * 3 / 2; x++) { const u16 *z = t + x * 2; o[x] = z[0] == z[1] && z[768] == z[769] && z[0] == z[768] ? z[0] : oneOf(z[0], z[1], z[768], z[769]); } }
        }
    }
    memcpy(crisp[n].made, crisp[n].row, sizeof crisp[n].made); crisp[n].whole = true; if (!some) return;
    GSPGPU_FlushDataCache(up, 512 * 147 * 2); sceneUpload(up, &crisp[n].tex, 512, 256);
}
static void crispForget(void) { for (int n = 0; n < 2; n++) { memset(crisp[n].seen, 0, sizeof crisp[n].seen); crisp[n].good = crisp[n].whole = false; } }   // another game, or another state of it
static void crispLook(void) {
    static unsigned count; if (count++ % 8 == 0 || !sh.was) { bool was = mapHere; mapHere = isMap(1) || isMap(2); if (mapHere != was) crisp[0].good = crisp[1].good = false; }
    for (int n = 0; n < 2; n++) {
        unsigned sum = 17; bool all = false; int moved = 0; const int *drawn = game_rows() + 11;
        crisp[n].any = *view.planeUsed >> (n + 1) & 1; if (!crisp[n].any || !crisp[n].up) { crisp[n].good = false; continue; }
        for (int y = 0; y < 98; y++) {
            if (crisp[n].seen[y] != drawn[y] + 1) {   // + 1: 0 is a row never looked at
                const unsigned *q = (const unsigned *)(view.planes + (n + 1) * 65536 + (11 + y) * 256), *end = q + 128; unsigned h = 17, ink = 0;
                while (q < end) { ink |= *q; h = (h ^ *q++) * 16777619u; }
                h = ink ? h | 1 : 0; moved += h != crisp[n].row[y]; crisp[n].row[y] = h; crisp[n].seen[y] = drawn[y] + 1;
            }
            all |= crisp[n].row[y] != 0; sum = (sum ^ crisp[n].row[y]) * 16777619u;
        }
        crisp[n].any = all; if (!all) continue;
        bool still = sum == crisp[n].sum; crisp[n].sum = sum;
        if (still && crisp[n].good) continue;
        crisp[n].since++; if (moved > 30) { if (crisp[n].since < 5) crisp[n].late = 5; crisp[n].since = 0; } else if (crisp[n].late) crisp[n].late--;   // big changes in quick succession, so a fade or a sliding picture: the scenery is made once it has come to rest, not after every step
        crisp[n].good = (still && !crisp[n].late) || n == 1; if (crisp[n].good) crispMake(n);
    }
}
static bool sharpOwn(void) { return option[SHARP] && option[SCREEN] == 0 && big; }
static void sharpInit(void) {
    for (int n = 0; n < 2; n++) if (C3D_TexInit(&crisp[n].tex, 512, 256, GPU_RGBA5551)) { C3D_TexSetFilter(&crisp[n].tex, GPU_NEAREST, GPU_NEAREST); crisp[n].up = linearAlloc(512 * 256 * 2); if (crisp[n].up) memset(crisp[n].up, 0, 512 * 256 * 2); }
    table = calloc(96 * 256, 2); tableUp = linearAlloc(256 * 128 * 2);
    if (!table || !tableUp || !C3D_TexInit(&tableTex, 256, 128, GPU_RGBA5551)) { table = NULL; return; }
    C3D_TexSetFilter(&tableTex, GPU_NEAREST, GPU_NEAREST); memset(tableUp, 0, 256 * 128 * 2);
}
static void sharpForget(void) { crispForget(); if (table) memset(table + 8 * 256, 0, 88 * 512); tableNew = tableAll = true; memset(&sh, 0, sizeof sh); }   // the line with the headings stays, it is always the same
static bool sharpEmpty(int x, int w, int y, int h) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) if (sharpAt(i, j)) return false; return true; }
static bool sharpTile(int x, int y, int t) { return (game_tile(x, y) & 0x3FF) == t; }
static bool sharpRed(int x, int y) { int c = sharpAt(x, y); return (c >> 11 & 31) > 14 && (c >> 6 & 31) < 5 && (c >> 1 & 31) < 5; }
// ---- Which kind of screen is it? ----
static bool no(int why) { sh.why = why; return false; }   // for the tests
static bool sharpFramed(int y) { for (int j = y; j < y + 4; j += 3) for (int x = 28; x < 232; x += 8) { int t = game_tile(x, j) & 0x3FF; if (t >= 0xD8 && t <= 0xDA) return true; } return false; }   // a piece of a window's frame in these four rows
static bool lookOne(void) {
    static const u8 mark[8] = { 0x04, 0x26, 0x3C, 0x64, 0x26, 0x3C, 0x64, 0x24 };   // the # over the party list
    if (!sharpTile(12, 60, 0xFC) || !sharpTile(12, 9, 0xFA) || !sharpTile(100, 9, 0xFB) || !sharpTile(12, 117, 0xFD) || !sharpTile(20, 117, 0xFE) || !sharpTile(244, 117, 0xFD)) return no(1);
    int ink = sharpAt(13, 135);
    int wrong = 0, blank = 0;
    for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) { wrong += (sharpAt(8 + x, 135 + y) == ink) != (mark[y] >> (7 - x) & 1); blank += sharpAt(8 + x, 135 + y) == ink; }
    sh.names = wrong && blank == 64;   // the letters to choose a name from are there instead
    if (wrong && !sh.names) return no(2);
    sh.window = sh.zoom = 0;
    for (int y = 141; y < 214; y++) { int n = 0; for (int x = 8; x < 21; x++) n += (sharpAt(x, y) >> 11 & 31) > 5; if (n == 13) return no(17); }   // a grey line right across: half of the next picture (the bar over a name is blue)
    while (sh.zoom < 96 && !(sharpTile(28 + sh.zoom, 109, 0xD8) && sharpTile(226 - sh.zoom, 109, 0xD8))) sh.zoom += 8;   // a window that opens or closes is narrower
    if (sh.zoom < 96) {
        int l = 25 + sh.zoom, r = 230 - sh.zoom, white = sharpAt(l, 112), y = 112;
        while (y < 222 && (sharpAt(l, y) == white || sharpAt(r, y) == white)) y++;   // the blue bar may reach over one side
        sh.window = y;   // its last row
        if (y - 107 > 112) return no(3);
        if (sh.names && y > 145) return no(4);
    } else if (sh.names || !sharpTile(100, 117, 0xFE) || !sharpTile(200, 117, 0xFE)) return no(5);
    for (int y = 11; y < 107; y++) if ((sharpAt(79, y) && sharpAt(80, y)) || (sharpAt(183, y) && sharpAt(184, y))) return no(6);   // something lies across two of the three parts
    sh.panel = game_split_panel(); sh.icons = game_split() == 2;
    if (table && !sh.names) for (int band = 0; band < 86; band += 4) {   // the party list, as far as no window covers it, four rows at a time
        static u8 calm[22]; bool differs = false;
        for (int y = band; y < band + 4 && y < 86; y++) {
            const u16 *from = view.planes + 3 * 65536 + (y + 135) * 256; u16 *to = table + y * 256;
            if (memcmp(from, to, 48) || memcmp(from + 232, to + 232, 48)) { memcpy(to, from, 48); memcpy(to + 232, from + 232, 48); tableNew = true; }
            differs |= (!sh.window || y + 135 > sh.window) && memcmp(from, to, 512);
        }
        if (!differs || sharpFramed(band + 135)) { calm[band / 4] = 0; continue; }
        if (++calm[band / 4] < 2) continue;   // the tiles are those of the next picture: only when the one before had no window here either
        calm[band / 4] = 0;
        for (int y = band; y < band + 4 && y < 86; y++) if (!sh.window || y + 135 > sh.window) { memcpy(table + y * 256, view.planes + 3 * 65536 + (y + 135) * 256, 512); tableNew = true; }
    }
    if (table && !sh.names && sh.window) {   // and what a window does cover: from the layers under it, four rows with each picture, as long as they agree with what is seen beside the window
        static int turn; turn = (turn + 4) % 88; int first = tableAll ? 0 : turn, end = tableAll ? 88 : turn + 4; tableAll = false;
        for (int y = first; y < end && y < 86 && y + 135 <= sh.window; y++) {
            const u16 *seen = view.planes + 3 * 65536 + (y + 135) * 256, *from = game_under(y + 135); u16 *to = table + y * 256;
            if (memcmp(from, seen, 48) || memcmp(from + 232, seen + 232, 48) || !memcmp(from, to, 512)) continue;
            memcpy(to, from, 512); tableNew = true;
        }
    }
    return table != NULL;
}
static int sharpTall(int x) { int y = 11; while (y < 60 && sharpAt(x, y)) y++; return y > 11 ? y : 0; }
static bool lookTwo(void) {
    if (!sharpTile(4, 60, 0xBF) || !sharpTile(12, 60, 0xBB) || !sharpTile(4, 117, 0xC1) || !sharpTile(100, 117, 0xBE) || !sharpTile(12, 117, 0xC0)) return no(7);
    int lit = 0; for (int y = 120; y < 215; y += 5) for (int x = 1; x < 9; x += 2) lit |= sharpAt(x, y) & 0xFFFE;
    if (!lit) return no(39);   // the panel has been painted black, with its tiles still there: the good night after saving
    // the plates at the top
    sh.leftTall = sharpTall(40); sh.rightTall = sharpTall(200); sh.midTall = sharpTall(120); sh.left = sh.right = sh.mid = 0;
    if (sh.leftTall > 50 || sh.rightTall > 50 || sh.midTall > 40) return no(8);
    if (sh.leftTall) { sh.left = 40; while (sh.left < 120 && sharpAt(sh.left, 28)) sh.left++; if (sh.left > 80 || sh.leftTall < 29) return no(9); }
    if (sh.midTall) {
        sh.mid = 120; while (sh.mid > 16 && sharpAt(sh.mid - 1, 15)) sh.mid--;
        sh.midEnd = 120; while (sh.midEnd < 240 && sharpAt(sh.midEnd, 15)) sh.midEnd++;
        if (sh.left && sh.mid <= sh.left) sh.mid = sh.left;
        if (sh.midEnd > 239) return no(10);
        if (sh.rightTall && sh.midEnd > 200) sh.rightTall = 0;   // it was the middle one
    }
    if (sh.rightTall) { sh.right = 200; while (sh.right > 120 && sharpAt(sh.right - 1, 15)) sh.right--; if (sh.right < 150) return no(11); }
    for (int y = 51; y < 105; y += 3) if (!sharpEmpty(16, 224, y, 1)) return no(12);
    // the message window
    int ink = sharpAt(25, 125); sh.window = ink && ink != sharpAt(20, 125) && ink == sharpAt(230, 125) && sharpAt(24, 125) != sharpAt(20, 125);
    sh.tall = 0; if (sh.window) { int y = 125; while (y < 200 && sharpAt(25, y) == ink) y++; if (y > 184) return no(13); if (y > 145) sh.tall = y - 116; }   // of several lines
    if (!sh.tall && sharpTile(12, 150, 0xAF) && sharpTile(12, 141, 0xC4)) {   // a menu of up to four lines
        sh.menu = true;
        int dark = sharpAt(12, 170);
        for (int y = 147; y < 215; y++) {
            int k = (y - 151) & 15, n = 0;
            if (y >= 151 && k != 2 && k != 3 && k != 4) continue;                    // these rows are left out
            for (int x = 12; x < 245; x++) n += sharpAt(x, y) != dark && !((sharpAt(x, y) >> 6 & 31) < 5 && (sharpAt(x, y) >> 1 & 31) < 5);   // the red outline may be there
            if (n) return no(14);
        }
        sh.two = true;
        for (int y = 156; y < 215; y++) if (sharpAt(130, y) != dark && sharpAt(131, y) != dark && !sharpRed(130, y) && !sharpRed(131, y)) sh.two = false;
        return true;
    }
    if (!sharpTile(12, 150, 0xCA)) return no(15);
    sh.menu = false; sh.clean = -1;
    sh.box = -1;   // yes or no: a small box over the plates, seen in the black line between them; the red frame of the chosen plate crosses it too, in two shades of pure red
    for (int x = 10; x < 246; x++) if ((sharpAt(x, 178) & 0x7FE) != 0) { if (sh.box < 0) sh.box = x; sh.boxEnd = x; }
    if (sh.box >= 0) {
        int edge = sharpAt(sh.box, 178); if (sh.boxEnd - sh.box < 12) return no(16);
        sh.boxTop = sh.boxLow = 178; while (sh.boxTop > 145 && sharpAt(sh.box, sh.boxTop - 1) == edge) sh.boxTop--; while (sh.boxLow < 215 && sharpAt(sh.box, sh.boxLow + 1) == edge) sh.boxLow++;
        sh.box--; sh.boxEnd++; sh.boxTop--; sh.boxLow += 2;   // with its black outline
    }
    for (int pass = 0; pass < 2 && sh.clean < 0; pass++)   // first one that the red frame of the plate to its left does not reach over either
    for (int k = 0; k < 3; k++) if ((pass || ((sh.tall || !sharpRed(9 + 80 * k, 160)) && !sharpRed(9 + 80 * k, 200))) && (sh.box < 0 || sh.box > 85 + 80 * k || sh.boxEnd < 8 + 80 * k) && (sh.tall || !sharpRed(10 + 80 * k, 160)) && !sharpRed(10 + 80 * k, 200)) sh.clean = k;
    return sh.clean >= 0;
}
// ---- Menus over the whole screen: every pixel as it is, the frame made wider and taller where it is empty ----
static struct { int left, right, top, low, score[2]; bool good, files; u8 row[225]; } wide;   // columns and rows that can be repeated; row: 0 those columns, 1 a pattern eight wide, 2 the party's plates,  3 between them, 4 the three tabs and 5 the two halves of game 2's file screen
static u16 planeAt(int p, int x, int y) { return view.planes[p * 65536 + y * 256 + x]; }
static bool sameColumn(int x) { for (int p = 0; p < PLANES; p++) if (*view.planeUsed >> p & 1) for (int y = 0; y < 224; y++) if (planeAt(p, x, y) != planeAt(p, x + 1, y)) return false; return true; }
static bool sameRow(int y) { for (int p = 0; p < PLANES; p++) if (*view.planeUsed >> p & 1) if (memcmp(&view.planes[p * 65536 + y * 256], &view.planes[p * 65536 + y * 256 + 256], 512)) return false; return true; }
static bool fewColours(void) {   // a menu, not a picture
    static u16 seen[49]; int n = 0;
    for (int p = 0; p < PLANES; p++) if (*view.planeUsed >> p & 1) for (int y = 1; y < 224; y += 3) { u16 last = 0; for (int x = 0; x < 256; x++) {
        u16 c = planeAt(p, x, y); if (!c || c == last) continue; last = c;
        int i = 0; while (i < n && seen[i] != c) i++;
        if (i == n) { if (n == 48) return false; seen[n++] = c; } } }
    return n > 1;
}
static int columnScore(int x) {   // how often the colour changes going down: few in a frame, many through letters
    int n = 0; for (int p = 0; p < PLANES; p++) if (*view.planeUsed >> p & 1) for (int y = 1; y < 224; y++) n += planeAt(p, x, y) != planeAt(p, x, y - 1);
    return n;
}
static int bestColumn(int from, int to, int step, int *score) {
    int best = -1, least = 9999;
    for (int x = from; x != to; x += step) if (sameColumn(x)) { int s = columnScore(x); if (s < least) least = s; }
    for (int x = from; x != to && best < 0; x += step) if (sameColumn(x) && (*score = columnScore(x)) <= least + 6) best = x;   // the innermost of the plain ones
    return best;
}
static void wideRows(void) {
    // box: a message window and its outline. It reaches over the edge of the plates, and all of its rows have to go the same way
    memset(wide.row, 0, sizeof wide.row); if (game == 0) return;
    if (wide.files) { for (int y = 47; y < 224; y++) wide.row[y] = y < 71 ? 4 : 5; return; }
    int grid = 0, plates = 0, cards = 0; static bool body[224], can[224], in[224], box[226];
    for (int y = 0; y < 224; y++) {
        bool same = true, plain = true; int lit = 0; body[y] = false; can[y] = in[y] = true; box[y + 1] = false;
        for (int p = 0; p < PLANES; p++) if (*view.planeUsed >> p & 1) {
            const u16 *q = view.planes + p * 65536 + y * 256;
            same &= !memcmp(q + 8, q + 240, 16); for (int x = 9; x < 16; x++) plain &= q[x] == q[8];
            for (int c = 0; c < 3; c++) can[y] &= q[83 + 80 * c] == q[84 + 80 * c];
            in[y] &= q[20] == q[21] && q[235] == q[236];
            for (int e = 23; e < 28; e++) { int w = q[e]; box[y + 1] |= (w >> 11 & 31) > 20 && (w >> 6 & 31) > 20 && (w >> 1 & 31) > 20 && q[e - 1] != w && q[255 - e] == w && q[256 - e] != w; }
            bool edge = true; for (int c = 0; c < 3; c++) edge &= q[85 + 80 * c] == 1 && q[87 + 80 * c] == 1 && q[86 + 80 * c] > 1 && q[84 + 80 * c] > 1;
            cards += edge; body[y] |= edge || (q[167] == 1 && q[247] == 1 && q[168] > 1 && q[168] == q[248] && q[166] > 1 && q[87] > 1); lit += q[8] > 1;
        }
        if (same) { wide.row[y] = 1; grid += !plain && lit; }
        plates += body[y];
    }
    for (int y = 1, n = 0; y < 226; y++) if (y < 225 && box[y]) n++; else { if (n < 16) while (n) box[y - n--] = false; n = 0; }   // letters can look like its edges, but not for that many rows
    if (plates > 14) { for (int y = 0; y < 224; y++) { bool near = false; for (int d = -5; d <= 5; d++) near |= y + d >= 0 && y + d < 224 && body[y + d]; wide.row[y] = near && can[y] && !(box[y] || box[y + 1] || box[y + 2]) ? 2 : in[y] && cards > 30 ? 3 : 0; } }
    else if (grid < 100) memset(wide.row, 0, sizeof wide.row);
}
static bool viewEmpty(void) { for (int p = 1; p < 3; p++) if (*view.planeUsed >> p & 1) for (int y = 60; y < 104; y += 3) for (int x = 18; x < 238; x += 3) if (planeAt(p, x, y) > 1) return false; return true; }
static bool cardsUp(void) {   // the six places of the CHANGE screen, over the view
    int n = 0; for (int y = 0; y < 110; y++) for (int p = 1; p < PLANES; p++) if (*view.planeUsed >> p & 1) { const u16 *q = view.planes + p * 65536 + y * 256; if (q[85] == 1 && q[87] == 1 && q[165] == 1 && q[167] == 1 && q[86] > 1 && q[86] == q[166]) { n++; break; } }
    return n > 12;
}
static bool framed(void) {   // a menu has a frame down both sides, a title has not
    int n[2] = { 0, 0 }, most = game_split() ? 90 : 180;   // the frame of a view alone is enough where one is known to be
    for (int y = 0; y < 224; y++) for (int s = 0; s < 2; s++) for (int p = 0; p < PLANES; p++) if ((*view.planeUsed >> p & 1) && planeAt(p, s ? 254 : 1, y) > 1) { n[s]++; break; }
    return n[0] > most && n[1] > most;
}
static bool fileScreen(void) {   // game 2: NEW GAME, LOAD and SAVE over two halves
    if (game == 0) return false;
    for (int p = 0; p < PLANES; p++) if (*view.planeUsed >> p & 1) {
        bool yes = planeAt(p, 7, 58) != planeAt(p, 6, 58) && planeAt(p, 247, 58) != planeAt(p, 246, 58) && planeAt(p, 3, 46) != planeAt(p, 3, 44) && planeAt(p, 3, 70) != planeAt(p, 3, 68) && planeAt(p, 3, 214) != planeAt(p, 3, 212);
        for (int y = 74; y < 212 && yes; y += 6) yes = planeAt(p, 127, y) != planeAt(p, 126, y) && planeAt(p, 128, y) != planeAt(p, 129, y) && planeAt(p, 126, y) == planeAt(p, 125, y) && planeAt(p, 0, y) != planeAt(p, 1, y);
        if (yes) return true;
    }
    return false;
}
static bool painted(void) { return game == 0 && (columnScore(1) > 6 || columnScore(254) > 6); }   // game 1: the frame of a menu changes its colour three times on the way down, the sunset in the Law ending ten times
// The page of a demon in game 1: its picture ends at 232, black follows. The edge stretched to the right must lie in that black: inside the picture its ground went on to the frame until the last rows were written
static bool portrait(void) {
    if (game == 0) for (int p = 0; p < PLANES; p++) if (*view.planeUsed >> p & 1) { int c = planeAt(p, 231, 30); if (c > 1 && planeAt(p, 228, 30) == c && planeAt(p, 228, 90) == c && planeAt(p, 231, 90) == c && planeAt(p, 234, 30) != c && planeAt(p, 234, 90) != c) return true; }
    return false;
}
static bool lookWide(void) {
    if (game_mode(60) == 7 || game_mode(170) == 7) return wide.good = no(38);   // the river after a defeat, flights: no menu, though white all over looks like one
    if (game_split() && (game == 0 ? sharpAt(18, 125) > 1 && sharpTile(12, 117, 0xFD) : !viewEmpty() && !cardsUp())) return wide.good = no(31);
    static int none;   // pictures: not looked at again for a while
    for (int y = 0; y < 224; y++) if (view.bright[y] > 15) return wide.good = no(32);
    if (fileScreen()) {
        wide.files = wide.good = true; wide.left = 10; wide.right = 245; wide.score[0] = wide.score[1] = 0; wide.top = 2; wide.low = 220;
        wideRows(); return true;
    }
    if (wide.files) wide.files = wide.good = false;
    if (wide.good && !painted() && !(wide.right < 234 && portrait()) && sameColumn(wide.left) && sameColumn(wide.right) && columnScore(wide.left) <= wide.score[0] && columnScore(wide.right) <= wide.score[1]) {
        if (wide.top >= 0 && !sameRow(wide.top)) wide.top = -1;
        if (wide.low >= 0 && !sameRow(wide.low)) wide.low = -1;
        wideRows(); return true;
    }
    wide.good = false; if (none > 0) { none--; return no(33); }
    bool lit = false;
    int l = bestColumn(game ? 14 : 26, 7, -1, &wide.score[0]), r = bestColumn(portrait() ? 234 : 228, 248, 1, &wide.score[1]);
    if (l < 0 || r < 0) return no(34);
    for (int p = 0; p < PLANES; p++) if (*view.planeUsed >> p & 1) for (int y = 0; y < 224; y++) lit |= planeAt(p, l, y) > 1 || planeAt(p, r, y) > 1;
    if (!lit) return no(36);   // black: what comes next is looked at at once
    if (!framed()) { none = 2; return no(37); }
    if (painted()) { none = 2; return no(40); }
    if (!fewColours()) { none = 10; return no(35); }
    wide.left = l; wide.right = r; wide.top = wide.low = -1; wide.good = true;
    for (int y = 0; y < 30 && wide.top < 0; y++) if (sameRow(y) && sameRow(y + 1)) wide.top = y;
    for (int y = 222; y > 200 && wide.low < 0; y--) if (sameRow(y) && sameRow(y - 1)) wide.low = y;
    wideRows(); return true;
}
static bool sharpKind(void) {
    sh.kind = 0;
    if (!sharpOwn() || view.bright[60] > 15 || view.bright[170] > 15) return false;
    if (!(game_split() && (game == 0 ? lookOne() : lookTwo()))) { int first = sh.why; if (lookWide()) sh.kind = 3; sh.first = first; return sh.kind; }
    sh.kind = game + 1; wide.good = false;
    return true;
}
static int sharpUsed;   // the planes that were in use in the picture shown
enum { HOLD = 14 };   // pictures
static bool sharpSkip;   // this picture is left out: the 3D corridor too
static bool sharpLook(void) { sharpSkip = false;   // once per picture, before the planes go up. True: these planes are not to be shown, the last ones stay
    static Sharp last; static bool scene; int was = sh.kind, held = sh.held;
    static int fresh;   // the first picture with a view: the core knows of it from the next one on, so this one is left out
    if (sharpOwn() && !game_split() && game_mode(60) == 1 && sharpTile(12, 60, game ? 0xBB : 0xFC) && sharpTile(12, 117, game ? 0xC0 : 0xFD) && fresh < 2) { fresh++; sharpSkip = true; return true; }
    if (game_split()) fresh = 0;
    bool good = sharpKind(); sh.was = was;
    if (good && sh.kind == 2 && held < HOLD && !sh.window && sharpAt(25, 134) != sharpAt(20, 134)) good = no(18);   // half of a message window
    if (good && sh.kind == was && last.kind == was && last.window && !sh.window && held < 5 && scene == sc.on) { int why = sh.why, first = sh.first; sh = last; sh.why = why; sh.first = first; sh.held = held + 1; return true; }   // between two messages the games take the window away for about three frames: it stays until it is clear that it is gone
    if (!good && was && held < HOLD && scene == sc.on && sharpOwn() && (was == 3 || game_split()) && view.bright[60] <= 15 && view.bright[170] <= 15) { int why = sh.why, first = sh.first; sh = last; sh.why = why; sh.first = first; sh.held = held + 1; return true; }
    sh.held = 0; scene = sc.on; sharpUsed = *view.planeUsed; if (!good || sh.kind == 3) { last = sh; return false; }
    last = sh;
    if (tableNew && game == 0) {
        for (int y = 0; y < 86; y++) memcpy(tableUp + y * 256, table + y * 256, 512);
        GSPGPU_FlushDataCache(tableUp, 256 * 128 * 2); sceneUpload(tableUp, &tableTex, 256, 128); tableNew = false;
    }
    crispLook();
    return false;
}
// ---- Drawing ----
static void cutTex(C3D_Tex *tex, float texTall, int top, float sx, float sy, float sw, float sh_, float dx, float dy, float dw, float dh, int bright, int alpha) {
    if (!bright) return;
    C2D_ImageTint tint; C2D_PlainImageTint(&tint, C2D_Color32(0, 0, 0, alpha), 1.0f - bright / 15.0f);
    Tex3DS_SubTexture s = { (u16)sw, (u16)sh_, sx / 256.0f, 1 - (sy - top) / texTall, (sx + sw) / 256.0f, 1 - (sy - top + sh_) / texTall };
    if (sw == 1 && dw != 1) s.left = s.right = (sx + 0.5f) / 256.0f;   // a stretched column or row: only its middle is read, as the 3DS reckons too coarsely to stay inside its edges
    if (sh_ == 1 && dh != 1) s.top = s.bottom = 1 - (sy - top + 0.5f) / texTall;
    C2D_Image img = { tex, &s };
    C2D_DrawImageAt(img, dx, dy, 0.5f, &tint, dw / sw, dh / sh_);
}
// A piece of a plane. Rows of different brightness are drawn apart; a stretched piece has the brightness of its first row.
static void slice(int p, int sx, int sy, int w, int h, float dx, float dy, float dw, float dh) {
    for (int y = sy; y < sy + h; ) {
        int own = sy >= 224 ? 224 : 0, b = view.bright[y - own] & 15, end = dh == h ? y + 1 : sy + h;
        while (end < sy + h && (view.bright[end - own] & 15) == b) end++;
        cutTex(&planeTex[p], 256, 0, sx, y, w, end - y, dx, dy + (y - sy), dw, dh == h ? end - y : dh, b, 255);
        y = end;
    }
}
static void put(int sx, int sy, int w, int h, float dx, float dy) { slice(3, sx, sy, w, h, dx, dy, w, h); }
static void across(int p, int sx, int sy, int h, float dx, float dy, float dw) { slice(p, sx, sy, 1, h, dx, dy, dw, h); }   // one column, repeated
static void down(int sx, int sy, int w, float dx, float dy, float dh) { slice(3, sx, sy, w, 1, dx, dy, w, dh); }      // one row, repeated
static void dot(int x, int y, float dx, float dy, float dw, float dh) { slice(3, x, y, 1, 1, dx, dy, dw, dh); }         // one pixel's colour
// Game 1 paints its rooms (bar, church, shops...) only as wide as its own view, columns 16-239, and ours is wider: is this such a picture?
static bool narrowRoom(void) {
    if (game || sc.on || !(*view.planeUsed & 2)) return false;
    if (option[DUNGEONS]) return true;   // with the 3D dungeons every flat view is a scene or a change of scene, and what is beside it was never meant to be seen
    int seen = 0; for (int y = 14; y < 105; y += 5) { const u16 *q = view.planes + 65536 + y * 256; if ((q[0] | q[4] | q[8] | q[12] | q[15] | q[240] | q[244] | q[248] | q[252] | q[255]) > 1) return false; seen += (q[16] > 1 || q[18] > 1) && (q[237] > 1 || q[239] > 1); }
    return seen > 5;
}
// The outermost 20 columns of such a picture once more as in a mirror, instead of what is beside it; what is too much goes under the frame. wide: columns of the game's in the whole texture
static void mirrored(C3D_Tex *tex, float wide, float top, float bottom, int h, float x, float y, int light) {
    C2D_ImageTint tint; C2D_PlainImageTint(&tint, C2D_Color32(0, 0, 0, 255), 1.0f - light / 15.0f);
    for (int side = 0; side < 2; side++) {
        Tex3DS_SubTexture part = { 30, h * 3 / 2, (side ? 240 : 36) / wide, top, (side ? 220 : 16) / wide, bottom };
        C2D_Image more = { tex, &part }; C2D_DrawImageAt(more, side ? x + 360 : x - 6, y, 0.5f, &tint, 1, 1);
    }
}
static void sharpView(C3D_RenderTarget *target, float slider, int eye) {
    int x = game ? 16 : 0, w = game ? 224 : 256, y = 11, h = game ? 97 : 96, light = view.bright[60] & 15;
    if (sc.on) { C2D_TargetClear(big, 0); C2D_SceneBegin(big); sceneDraw(big, slider * 256 / 384.0f * 1.5f, eye, light); }
    C2D_TargetClear(target, C2D_Color32(0, 0, 0, 255)); C2D_SceneBegin(target);
    float to = game ? 32 : 8, down = game ? 11 : 5, by = slider * (eye == 0 ? -1.0f : 1.0f);
    if (sc.on) {
        Tex3DS_SubTexture sub = { w * 2, h * 2, x / 256.0f, 1 - y / 256.0f, (x + w) / 256.0f, 1 - (y + h) / 256.0f };
        C2D_Image img = { &bigTex, &sub }; C2D_DrawImageAt(img, to, down, 0.5f, NULL, 0.75f, 0.75f);
    }
    for (int i = 0; i < 2; i++) {
        float shift = floorf((i ? 2.3f : 4.7f) * by + 0.5f);
        bool mirror = i == 0 && narrowRoom();
        if (!crisp[i].any || !light) continue;
        if (i == 0 && shift != 0) slice(1, shift > 0 ? x : x + w - 1, y, 1, h, shift > 0 ? to : to + w * 1.5f + shift, down, fabsf(shift), h * 1.5f);   // in 3D the scenery's last column fills the gap at its edge
        if (!crisp[i].good) { slice(i + 1, x, y, w, h, to + shift, down, w * 1.5f, h * 1.5f); if (mirror) mirrored(&planeTex[1], 256, 1 - y / 256.0f, 1 - (y + h) / 256.0f, h, to + shift, down, light); continue; }   // it moves: quickly drawn
        C2D_ImageTint tint; C2D_PlainImageTint(&tint, C2D_Color32(0, 0, 0, 255), 1.0f - light / 15.0f);
        Tex3DS_SubTexture sub = { w * 3 / 2, h * 3 / 2, x * 1.5f / 512, 1, (x + w) * 1.5f / 512, 1 - (h * 3 / 2) / 256.0f };
        C2D_Image img = { &crisp[i].tex, &sub }; C2D_DrawImageAt(img, to + shift, down, 0.5f, &tint, 1, 1);
        if (mirror) mirrored(&crisp[0].tex, 512 / 1.5f, 1, 1 - (h * 3 / 2) / 256.0f, h, to + shift, down, light);
    }
    if (game == 0) { int from = sh.panel ? 88 : 16; cutTex(&planeTex[0], 256, 0, from, y, 240 - from, h, to + from * 1.5f + 2.3f * by, down, (240 - from) * 1.5f, h * 1.5f, light, 128); }
}
// The heroes' status page in game 1: the game leaves old letters under the list of items or spells, which covers them exactly. At another depth
// they would show beside it, so this page is level with the screen. The demons' page has a picture with a plain ground instead, and keeps its depth.
static bool levelPage(void) {
    if (sc.on || !game_page()) return false;
    for (int p = 0; p < PLANES; p++) if (*view.planeUsed >> p & 1) { u16 a = planeAt(p, 156, 15); if (a > 1 && a == planeAt(p, 228, 15) && a == planeAt(p, 156, 98) && a == planeAt(p, 228, 98)) return false; }
    return true;
}
// A menu: all planes, one pixel for one, 144 columns more and 8 rows more at the top and the bottom
static float clipFrom, clipTo; static bool edgeKept;
static void clipped(int p, int sx, int sy, int w, int h, float dx, float dy, float dw, float tall) {   // a slice, but nothing outside clipFrom to clipTo; w is dw, or one column repeated
    if (edgeKept && w > 1) { if (sx < 2) { dx += 2 - sx; w -= 2 - sx; dw = w; sx = 2; } if (sx + w > 254) dw = w = 254 - sx; if (w < 1) return; }   // those columns are there already
    float a = dx < clipFrom ? clipFrom : dx, b = dx + dw > clipTo ? clipTo : dx + dw; if (b <= a) return;
    if (w == 1) slice(p, sx, sy, 1, h, a, dy, b - a, tall); else slice(p, sx + (int)(a - dx), sy, (int)(b - a), h, a, dy, b - a, tall);
}
static void wideStrip(int p, int kind, int a, int h, float shift, float y, float tall) {   // rows a to a + h, all of one kind
    clipFrom = 0; clipTo = 400; edgeKept = shift != 0;
    if (shift != 0) {   // in 3D the outermost two columns stay where they are, and the next one fills the gap
        slice(p, 0, a, 2, h, 0, y, 2, tall); slice(p, 254, a, 2, h, 398, y, 2, tall); clipFrom = 2; clipTo = 398;
        if (shift > 0) clipped(p, 2, a, 1, h, 2, y, shift, tall); else clipped(p, 253, a, 1, h, 398 + shift, y, -shift, tall);
    }
    if (kind == 2) {
        int from = 0;
        for (int c = 0; c < 4; c++) { int end = c < 3 ? 84 + 80 * c : 256; clipped(p, from, a, end - from, h, from + 48 * c + shift, y, end - from, tall); if (c < 3) clipped(p, end - 1, a, 1, h, end + 48 * c + shift, y, 48, tall); from = end; }
        return;
    }
    if (kind >= 4) {   // each tab 48 wider, or each half 72, with what is in it in the middle
        int cells = kind == 4 ? 3 : 2, w = kind == 4 ? 80 : 128, more = kind == 4 ? 24 : 36, edge = kind == 4 ? 8 : 0;
        if (edge) { clipped(p, 0, a, 8, h, shift, y, 8, tall); clipped(p, 248, a, 8, h, 392 + shift, y, 8, tall); }
        for (int c = 0; c < cells; c++) {
            int s = edge + w * c; float d = edge + (w + 2 * more) * c + shift;
            clipped(p, s, a, 3, h, d, y, 3, tall); clipped(p, s + 3, a, 1, h, d + 3, y, more, tall); clipped(p, s + 3, a, w - 6, h, d + 3 + more, y, w - 6, tall);
            clipped(p, s + w - 4, a, 1, h, d + w - 3 + more, y, more, tall); clipped(p, s + w - 3, a, 3, h, d + w - 3 + 2 * more, y, 3, tall);
        }
        return;
    }
    int l = kind == 1 ? 16 : kind == 3 ? 21 : wide.left, r = kind == 1 ? 240 : kind == 3 ? 236 : wide.right;
    clipped(p, 0, a, l, h, shift, y, l, tall); clipped(p, l, a, r - l, h, l + 72 + shift, y, r - l, tall); clipped(p, r, a, 256 - r, h, r + 144 + shift, y, 256 - r, tall);
    if (kind == 1) for (int i = 0; i < 9; i++) { clipped(p, 8, a, 8, h, 16 + 8 * i + shift, y, 8, tall); clipped(p, 240, a, 8, h, 312 + 8 * i + shift, y, 8, tall); }
    else { clipped(p, l, a, 1, h, l + shift, y, 72, tall); clipped(p, r, a, 1, h, r + 72 + shift, y, 72, tall); }
}
static void sharpWide(C3D_RenderTarget *target, float slider, int eye) {
    C2D_TargetClear(target, C2D_Color32(0, 0, 0, 255)); C2D_SceneBegin(target);
    bool level = levelPage();
    bool split = game_split();
    for (int m = 0; m < (split ? 2 * PLANES : PLANES); m++) {   // split: the rows of the view first, then those under it, where the planes are in their usual order
        int n = m % PLANES, under = m / PLANES, p = split && !under && n < 2 ? n ^ 1 : n, last = split && !under ? 119 : 224; if (!(sharpUsed >> p & 1)) continue;
        float shift = level ? 0 : floorf((PLANES - 1 - p) * 1.5f * slider * (eye == 0 ? -1.0f : 1.0f) + 0.5f);   // whole pixels
        for (int a = under ? 119 : 0; a < last; ) {
            int b = a + 1; while (b < last && wide.row[b] == wide.row[a] && b != wide.top && b != wide.low) b++;
            float y = a + (wide.top < 0 || a >= wide.top ? 8 : 0) + (wide.low >= 0 && a >= wide.low ? 8 : 0);
            if (a == wide.top) wideStrip(p, wide.row[a], a, 1, shift, a, 8);
            if (a == wide.low) wideStrip(p, wide.row[a], a, 1, shift, a + 8, 8);
            wideStrip(p, wide.row[a], a, b - a, shift, y, b - a); a = b;
        }
    }
}
static void tableRow(int from, float to) {   // a line of the party list, its columns further apart
    static const int part[5][3] = { { 8, 24, 16 }, { 32, 72, 48 }, { 104, 64, 168 }, { 168, 32, 264 }, { 200, 48, 328 } };
    for (int i = 0; i < 5; i++) cutTex(&tableTex, 128, 135, part[i][0], from, part[i][1], 8, part[i][2], to, part[i][1], 8, view.bright[from] & 15, 255);
}
static void sharpOne(void) {
    if (sh.icons) slice(2, 16, 224 + 11, 224, 14, 16 + 72, 5, 224, 14);
    if (sh.panel) cutTex(&planeTex[0], 256, 0, 16, 11, 72, 96, 8, 5, 72, 96, view.bright[60] & 15, 128);
    put(16, 11, 64, 96, 8, 5); put(80, 11, 104, 96, 152, 5); put(184, 11, 56, 96, 336, 5);
    // the frame of the view
    put(8, 6, 8, 5, 0, 0); across(3, 20, 6, 5, 8, 0, 384); put(240, 6, 8, 5, 392, 0);
    down(8, 100, 8, 0, 5, 144); down(240, 100, 8, 392, 5, 144);
    put(8, 115, 8, 4, 0, 149); across(3, 20, 115, 4, 8, 149, 384); put(240, 115, 8, 4, 392, 149);
    // and of the party list
    put(0, 128, 16, 7, 0, 153); across(3, 20, 128, 7, 16, 153, 368); put(240, 128, 16, 7, 384, 153);
    down(0, 160, 7, 0, 160, 73); down(249, 160, 7, 393, 160, 73);
    put(0, 216, 16, 7, 0, 233); across(3, 20, 216, 7, 16, 233, 368); put(240, 216, 16, 7, 384, 233);
    if (sh.names) { put(8, 148, 240, 68, 80, 164); int h = sh.window - 107 + 1; put(24, 107, 208, h, 96, 161 - h); return; }
    tableRow(135, 161); for (int i = 0; i < 6; i++) tableRow(147 + 12 * i, 180 + 9 * i);
    if (sh.window) { int h = sh.window - 107 + 1, y = 140; if (y + h > 238) y = 238 - h; put(24 + sh.zoom, 107, 208 - 2 * sh.zoom, h, 96 + sh.zoom, y);
        int low = y + h, cut = (low - 180) % 9;   // the rows of the party list stand closer here: a box that ends inside one left half letters under it. That row is black below the box, as the game's own box covers it whole
        if (low > 180 && low < 233 && cut > 2 && cut < 8) dot(12, 210, 96 + sh.zoom, low, 208 - 2 * sh.zoom, 8 - cut);
    }
}
static void sharpTwo(void) {
    // the bar at the top and the sides
    dot(5, 60, 0, 0, 400, 10); dot(15, 60, 31, 0, 1, 10); dot(240, 60, 32, 0, 1, 10); dot(15, 60, 367, 0, 1, 10); dot(240, 60, 368, 0, 1, 10); dot(15, 60, 0, 10, 400, 1);
    dot(5, 60, 0, 11, 16, 144); down(0, 60, 16, 16, 11, 144); down(240, 60, 16, 368, 11, 144); dot(250, 60, 384, 11, 16, 144);
    dot(240, 60, 0, 11, 31, 1); dot(240, 60, 369, 11, 31, 1); dot(15, 60, 0, 155, 32, 1); dot(15, 60, 368, 155, 32, 1);
    // its plates
    if (sh.midTall) {
        int from = sh.mid, w = sh.midEnd - from;
        if (sh.left && sh.mid == sh.left) { across(3, sh.left + 4, 0, sh.midTall, 128, 0, sh.left + 72 - 128); dot(240, 60, 128, 0, 1, sh.midTall); }   // its beginning is under the left plate
        put(from, 0, w, sh.midTall, from + 72, 0);
    }
    if (sh.left) put(0, 0, sh.left, sh.leftTall, 0, 0);
    if (sh.right) put(sh.right, 0, 256 - sh.right, sh.rightTall, sh.right + 144, 0);
    put(16, 105, 224, 10, 88, sh.tall > 49 ? 195 - sh.tall : 146);   // the commands of a battle and of the player's menu; a box of several lines pushes them up, they stand on it
    // the strip under the view, with the message
    put(0, 115, 16, 1, 0, 156); across(3, 20, 115, 1, 16, 156, 368); put(240, 115, 16, 1, 384, 156);
    down(0, 117, 16, 0, 157, 18); across(3, 20, 117, 1, 16, 157, 368); dot(20, 119, 16, 158, 368, 17); down(240, 117, 16, 384, 157, 18);
    put(0, 138, 16, 1, 0, 175); across(3, 20, 138, 1, 16, 175, 368); put(240, 138, 16, 1, 384, 175);
    if (!sh.window) put(24, 118, 208, 17, 96, 158);
    down(0, 170, 9, 0, 176, 64); down(246, sharpRed(249, 170) ? 210 : 170, 10, 390, 176, 64);   // not where the red frame of a chosen plate is
    if (sh.menu) {
        dot(12, 170, 12, 176, 376, 60);
        put(8, 139, 15, 4, 8, 176); across(3, 20, 139, 4, 23, 176, 354); put(233, 139, 15, 4, 377, 176);
        down(8, 170, 4, 8, 180, 56); down(244, 170, 4, 388, 180, 56);
        put(8, 216, 16, 4, 8, 236); across(3, 20, 216, 4, 24, 236, 352); put(232, 216, 16, 4, 376, 236);
        for (int k = 0; k < 4; k++) for (int side = 0; side < 2; side++) {   // each line without three empty rows
            int x = side ? 131 : 12, w = side ? 112 : 119, to = x + (side && sh.two ? 64 : 0), y = 151 + 16 * k, d = 182 + 13 * k;
            if (k == 0) put(x, 150, w, 1, to, 181);
            if (side && k == 3 && !sharpRed(239, 213)) w = 109;   // beside the last line the arrow begins; a red frame lies over it
            put(x, y, w, 2, to, d); put(x, y + 5, w, k == 3 ? 10 : 11, to, d + 2);
        }
        put(240, 139, 8, 9, 384, 176); put(243, 205, 5, 9, 387, 225); put(240, 214, 8, 3, 384, 234);   // the arrows of a longer list lie over the corners of the frame
    } else for (int k = 0; k < 6; k++) {   // the six plates of the party: frames from one that is not chosen
        int c = k % 3, r = k / 3, e = 9 + 80 * sh.clean, o = sh.tall ? 40 : 0, x = 9 + 128 * c, y = 176 + 32 * r, from = 147 + 40 * r;
        put(e, 179 + o, 4, 3, x, y); across(3, e + 5, 179 + o, 3, x + 4, y, 117); put(e + 73, 179 + o, 5, 3, x + 121, y);
        put(e, 147 + o, 4, 26, x, y + 3); dot(e + 5, 150 + o, x + 4, y + 3, 117, 26); put(e + 73, 147 + o, 5, 26, x + 121, y + 3);
        put(e, 176 + o, 4, 3, x, y + 29); across(3, e + 5, 176 + o, 3, x + 4, y + 29, 117); put(e + 73, 176 + o, 5, 3, x + 121, y + 29);
        if (r || !sh.tall) put(14 + 80 * c, from, 68, 26, x + 29, y + 3);
        int rx = 10 + 80 * c, ry = 160 + 40 * r;
        if ((r || !sh.tall) && sharpRed(rx, ry)) { dot(rx, ry, x, y, 126, 1); dot(rx, ry, x, y + 31, 126, 1); dot(rx, ry, x, y, 1, 32); dot(rx, ry, x + 125, y, 1, 32); }
    }
    if (sh.tall) { int h = sh.tall + 2, y = 207 - h; int own = sh.box >= 0 && sh.box < 232 && sh.boxTop > 115 && sh.boxTop - 115 < h ? sh.boxTop - 115 : h;   // the yes or no box lies over its last rows: there only the left edge, and the same mirrored
        put(24, 115, 4, h, 24, y); across(3, 28, 115, h, 28, y, 344); put(228, 115, 4, own, 372, y); put(28, 115, 200, own, 28, y);
        for (int j = own; j < h; j++) for (int i = 0; i < 4; i++) dot(27 - i, 115 + j, 372 + i, y + j, 1, 1);
    }   // up over the view, as the party's second row stays free
    else if (sh.window) {   // as wide as the strip; the letters begin where they did
        for (int i = 0; i < 4; i++) { static const int from[4] = { 116, 121, 141, 142 }, tall[4] = { 1, 18, 1, 1 }, to[4] = { 157, 158, 176, 177 };
            put(24, from[i], 4, tall[i], 24, to[i]); if (i != 1) across(3, 100, from[i], tall[i], 28, to[i], 344); else dot(26, 121, 28, 158, 344, 18);
            put(228, from[i], 4, tall[i], 372, to[i]); }
        put(28, 121, 200, 18, 28, 158);
    }
    if (!sh.menu && sh.box >= 0) { int h = sh.boxLow - sh.boxTop + 1; put(sh.box, sh.boxTop, sh.boxEnd - sh.box + 1, h, sh.box + 120, 217 - h / 2); }
}
static void drawSharp(C3D_RenderTarget *target, float slider, int eye) {
    if (sh.kind == 3) { sharpWide(target, slider, eye); return; }
    sharpView(target, slider, eye);
    if (sh.kind == 1) sharpOne(); else sharpTwo();
}
