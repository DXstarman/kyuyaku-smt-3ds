// The machine core with external linkage, shared by the generated code chunks.
#include "game.h"
#include <string.h>
#define static
#include "platform_c.h"
#include "core.inc"
#include "video.inc"
#include "story.inc"
#include "shared.inc"
#include "extra.inc"
#include "modern.inc"
#include "book.inc"
#include "hall.inc"
#include "audio.inc"
#include "interp.inc"
#include "fuse.inc"
#include "skill.inc"
#include "result.inc"
#include "debug.inc"
#include "memory.inc"
#include "pages.inc"
#include "wild.inc"
#include "wrap.inc"
#include "scene.inc"
#include "sharp.inc"
#undef static
void clearPlanes(int y, int but) { for (int p = 0; p < 4; p++) if (!(but >> p & 1)) memset(planes + p * 65536 + y * 256, 0, 512); }
void cellBlend(int to, int from, int x) {   // eight pixels, each the average of the store's and the sub screen's, two at a time
    u16 *d = planes + to; const unsigned *c = (const unsigned *)(ringPix + from); const int *s = subLine + x;
    for (int i = 0; i < 4; i++, d += 2, s += 2) {
        unsigned w = *c++, t; if (w == 0) continue;
        unsigned a = (unsigned)s[0], b = (unsigned)s[1];
        if ((w & 0xFFFF) != 0 && w >> 16 != 0) {
            if (a == 0) a = w & 0xFFFF; if (b == 0) b = w >> 16;
            t = a | b << 16; w = (w & t) + (((w ^ t) & 0xF7BCF7BCu) >> 1) | 0x00010001u; memcpy(d, &w, 4);
        }
        else if (w >> 16 == 0) d[0] = (u16)(a == 0 ? w : (w & a) + (((w ^ a) & 0xF7BC) >> 1) | 1);
        else { w >>= 16; d[1] = (u16)(b == 0 ? w : (w & b) + (((w ^ b) & 0xF7BC) >> 1) | 1); }
    }
}
void vramBlock(int to, int kind, int from, int n) {   // from the memory (0) or the cartridge (1) into video memory. Often the same as is there already
    u8 *d = vram + to; const u8 *s = (kind ? rom : wram) + from;
    while (n > 0) {
        int k = 32 - (to & 31), i = 0; if (k > n) k = n;
        if (k == 32) { unsigned a[8], b[8]; memcpy(a, s, 32); memcpy(b, d, 32); i = ((a[0] ^ b[0]) | (a[1] ^ b[1]) | (a[2] ^ b[2]) | (a[3] ^ b[3]) | (a[4] ^ b[4]) | (a[5] ^ b[5]) | (a[6] ^ b[6]) | (a[7] ^ b[7])) != 0; }
        else i = memcmp(d, s, k) != 0;
        if (i) { memcpy(d, s, k); vramSaw(to); }
        d += k; s += k; to += k; n -= k;
    }
}
void cellIdx(int to, int px, int pb) {   // the numbers of the colours of eight pixels, four at a time; 0 leaves what is there
    u8 *d = lineIdx + to; unsigned all = (unsigned)pb * 0x01010101u, h = (unsigned)px >> 16, w, m, o;
    for (int i = 0; i < 2; i++, d += 4, h = (unsigned)px & 0xFFFF) {
        if (h == 0) continue;
        w = (h | h << 8) & 0x00FF00FFu; w = __builtin_bswap32((w | w << 4) & 0x0F0F0F0Fu);
        m = ((w + 0x0F0F0F0Fu) >> 4 & 0x01010101u) * 255u; w += all;
        if (m != 0xFFFFFFFFu) { memcpy(&o, d, 4); w = (w & m) | (o & ~m); }
        memcpy(d, &w, 4);
    }
}
void idxClear(int y, int p) { for (int i = 0; i < 4; i++) { memset(lineIdx + i * 65536 + y * 256, 0, 256); if (y < 32) memset(lineIdx + i * 65536 + (224 + y) * 256, 0, 256); } memset(lineIdx + p, 16, 256); }
void rowRecol(int at) {
    const unsigned *s = (const unsigned *)(lineIdx + at); unsigned *d = (unsigned *)(planes + at), w;
    for (int i = 0; i < 64; i++, d += 2) { w = s[i]; if (w == 0) { d[0] = 0; d[1] = 0; } else { d[0] = recol[w & 255] | (unsigned)recol[w >> 8 & 255] << 16; d[1] = recol[w >> 16 & 255] | (unsigned)recol[w >> 24] << 16; } }
}
int tileRow(int to, int px, int pb) {   // a row of a tile in colours. 0 empty, 1 with gaps, 2 without
    unsigned *d = (unsigned *)(ringPix + to), v = (unsigned)px; const int *c = pal + pb;
    if (v == 0) { d[0] = 0; d[1] = 0; d[2] = 0; d[3] = 0; return 0; }
    if (((v | v >> 1 | v >> 2 | v >> 3) & 0x11111111u) == 0x11111111u) {
        d[0] = (c[v >> 28] & 0xFFFF) | (unsigned)c[v >> 24 & 15] << 16; d[1] = (c[v >> 20 & 15] & 0xFFFF) | (unsigned)c[v >> 16 & 15] << 16;
        d[2] = (c[v >> 12 & 15] & 0xFFFF) | (unsigned)c[v >> 8 & 15] << 16; d[3] = (c[v >> 4 & 15] & 0xFFFF) | (unsigned)c[v & 15] << 16; return 2;
    }
    for (int i = 0; i < 4; i++, v <<= 8) { unsigned a = v >> 28, b = v >> 24 & 15; d[i] = (a ? c[a] & 0xFFFF : 0) | (b ? (unsigned)c[b] << 16 : 0); }
    return 1;
}
void rowCopy(int to, int from) { memcpy(planes + to, planes + from, 512); }
void rowFill(int to, int c) { unsigned *d = (unsigned *)(planes + to), w = c | c << 16; for (int i = 0; i < 16; i++, d += 8) { d[0] = w; d[1] = w; d[2] = w; d[3] = w; d[4] = w; d[5] = w; d[6] = w; d[7] = w; } }
void cellCopy(int to, int from, int n) {   // columns from the store of decoded tiles, eight at a time; memcpy is slow here where the two do not lie alike
    u16 *d = planes + to; const unsigned *s = (const unsigned *)(ringPix + from);
    for (; n > 0; n -= 8, d += 8, s += 4) { unsigned a = s[0], b = s[1], c = s[2], e = s[3]; memcpy(d, &a, 4); memcpy(d + 2, &b, 4); memcpy(d + 4, &c, 4); memcpy(d + 6, &e, 4); }
}
void cellOver(int to, int from) {   // the same with gaps; two at a time
    u16 *d = planes + to; const u16 *s = ringPix + from;
    for (int i = 0; i < 8; i += 2) { unsigned w; memcpy(&w, s + i, 4); if ((w & 0x10001) == 0x10001) memcpy(d + i, &w, 4); else { if (w & 1) d[i] = (u16)w; if (w >> 16) d[i + 1] = (u16)(w >> 16); } }
}
static void rowFlip(u16 *a, u16 *b, int load, int keep) { u16 t[256]; if (load && keep) { memcpy(t, a, 512); memcpy(a, b, 512); memcpy(b, t, 512); } else if (load) memcpy(a, b, 512); else memcpy(b, a, 512); }
void rowsFlip(int y, int rows, int load, int keep, int mist) {   // a line's pictures and those put aside; planes without anything on them are empty in both
    int used = altPlanes[y] | linePlanes[y];
    for (int r = 0; r < rows; r++) for (int p = 0; p < 4; p++) if (r || (used >> p & 1)) { int at = p * 65536 + (y + r * 224) * 256; rowFlip(planes + at, altPix + at, load, keep); }
    if (mist) rowFlip(sceneMist + (y - 7) * 256, altMist + (y - 7) * 256, load, keep);
}
void dispatch(void);
int isLeader(int key);
void buildTable(int game);
int fallbacks;
void resetCore(void);   // generated: clears every variable of this file
int game_plain;
int game_check_every, game_check_frame;
unsigned long long game_check_work, game_check_video;
static unsigned long long fnv(const u8 *d, int n) { unsigned long long h = 14695981039346656037ull; for (int i = 0; i < n; i++) h = (h ^ d[i]) * 1099511628211ull; return h; }
void frameHook(void) {
    if (game_check_every > 0 && frameNo % game_check_every == 0) { game_check_work = fnv(wram, sizeof wram); game_check_video = fnv(vram, sizeof vram); game_check_frame = frameNo; }
}
void game_start(u8 *image, int size, u16 *planeMem, GameView *view, u8 *first, int after) {
    int every = game_check_every, plain = game_plain;
    resetCore(); game_check_every = every; game_plain = plain;
    rom = image; romSize = size; planes = planeMem;
    gameFacts();
    buildTable(romSize == 2621440 ? 2 : 1); videoInit(); coreReset();
    rom1 = first; bridge = after; storyOn = !game_plain; storyInit();
    view->planes = planes; view->bright = bright; view->save = sram; view->sound = sound;
    view->saveDirty = &sramDirty; view->soundHead = &outHead; view->planeUsed = &planeUsed;
}
int heldOver;   // the last frame ended between the clock and the block after it: see lineHold in video.inc
int game_run_frame(int buttons, int skipPicture) {
    int start = frameNo;
    pad = buttons; skipVideo = skipPicture;
    if (lineOwe) lineCatch();
    while (frameNo == start && miss == 0 && sBad == 0 && handoff < 2) {
        if (!heldOver) {
            lineHold = 1; boundary(); lineHold = 0;
            if (lineOwe && frameNo != start && hookAt[PC & 0xFF] == 0) { heldOver = 1; break; }   // not where a hook has just run: nothing may be stored there
            if (lineOwe) lineCatch();
        }
        heldOver = 0; dispatch();
        if (miss == 1) {   // not translated: interpret up to the next known block or control transfer
            miss = 0; if (PC > 0x1FFF) fallbacks++;   // game 2 always runs one small routine from memory
            while (!Step() && miss == 0 && !isLeader(PC << 2 | MX)) { }
        }
    }
    return miss | sBad;
}
void game_unhold(void) { lineOwe = 0; heldOver = 0; subTidy = 0; objFrom = 0; objTo = 256; nightFor = 0; nightOver = 0; }   // after another state was loaded
int game_over(void) { return handoff == 2; }
int game_night(void) { return nightOver; }   // the game has said good night and a button was pressed: to the title screen
int game_lines(void) { int n = lineDraws; lineDraws = 0; return n; }   // drawn since the last question
const int *game_rows(void) { return lineNew; }   // for each row, how often it has been drawn anew
int game_frame(void) { return frameNo; }
int game_mode(int y) { return lineState[y * 16 + 1] >> 8 & 7; }
int game_pc(void) { return PC; }
int game_fallbacks(void) { return fallbacks; }
void game_options(int encounters, int exp, int money, int magnetite, int book, int skills, int gba, int fromIf, int wild, int vision, int coins) { optVis = vision; optCoin = coins; optWild = wild; optSkill = skills; optGba = gba; optIf = fromIf; optBook = book; optEnc = encounters; optExp = exp; optMoney = money; optMag = magnetite; garageScript(); }
unsigned char *game_book(void) { return bookSlot; }
// The Debug page (debug.inc)
int game_debug_ask(int what, int x, int y, int map, int dir, int foe) { return debugAsk(what, x | y << 8, map, dir, foe); }
int game_debug_waiting(void) { return dbgDo; }
void game_debug_stop(void) { dbgDo = 0; dbgFoe = 0; }
void game_debug_set(int switches) { dbgSet = switches; }
int game_debug_heal(void) { if (debugFree() == 0) return 0; debugHeal(1); return 1; }
int game_debug_add(int id) { return debugFree() == 0 ? 1 : ownSlot(id) != 0 ? 2 : demonAdd(id, purse()); }
void game_debug_rich(void) { int m = romSize == 2097152 ? 0x409 : 0x309; purseSet(900000); wram[m] = 0x9F; wram[m + 1] = 0x86; wram[m + 2] = 1; }   // 99,999 of Magnetite, the most there may be
int game_debug_demons(void) { return demonCount(); }
int game_debug_areas(void) { return romSize == 2097152 ? 28 : 32; }
void game_debug_where(int *x, int *y, int *map, int *dir) {
    int one = romSize == 2097152;
    *x = one ? wram[0x70C] : wram[0x418]; *y = one ? wram[0x70D] : wram[0x419]; *map = one ? wram[0x710] : wram[0x41A]; *dir = one ? wram[0x40D] & 3 : wram[0xFB] & 3;
}
int game_debug_place(int i, int *x, int *y, int *map, int *dir) {   // the terminals, numbered as in game_place_name; 0 = no more
    int one = romSize == 2097152, at = (one ? 0x180D0 : 0x1C7AA) + (i - 1) * 3;
    if (i < 1 || i > (one ? 14 : 13)) return 0;
    *x = rom[at]; *y = rom[at + 1] & 63; *dir = rom[at + 1] >> 6; *map = rom[at + 2]; return 1;
}

static void nameAt(int p, char *to, int size) {   // the games' letters: 0-9, A-Z, a-z, then a few marks that differ
    int one = romSize == 2097152, n = 0;
    for (; rom[p] != 0xFF && n < size - 1; p++) {
        int v = rom[p];
        to[n++] = v == 0 || v == (one ? 0xCF : 0x51) ? ' ' : v <= 10 ? '0' + v - 1 : v <= 36 ? 'A' + v - 11 : v <= 62 ? 'a' + v - 37 : v == (one ? 0x99 : 0x45) ? '\'' : (one && (v == 0x98 || v == 0x9B)) ? '.' : '-';
    }
    to[n] = 0;
}
static void nameOf(int id, char *to, int size) { nameAt(demonName(id), to, size); }
const unsigned char *game_memories(int *used, int *stamp) { *used = memUsed; *stamp = memStamp; return mem; }
unsigned char *game_memory_slots(void) { return memSlot; }
int game_side(int i) { return sideKey(i) < 0 ? -1 : (memSide[i] & 1) == 0 || (i == 0 && romSize != 2097152 && storyFlag(0x2E) != 0 && sideDone(0) == 0) ? 0 : 1 + sideDone(i); }   // game 2: once Hiruko has come the priest gives up; what was not finished by then cannot be
void game_vision_bought(int first, int rest) { visBuyA = first; visBuyB = rest; }   // the first 24 items, the others
int game_casino_coins(void) { return casinoCoins(); }
int game_casino_kind(void) { return casinoKind(); }
int game_casino_add(int n) { return casinoAdd(n); }
int game_garage_mend(int k) { return garageMend(k); }
int game_vision_broken(int k) { return visBroken(k); }   // the number of the k-th that comes damaged (from 0), -1 after the last
int game_vision_state(int i) { int k = 0; if ((memSide[24 + (i >> 3)] >> (i & 7) & 1) == 0) return 0; while (visBroken(k) >= 0 && visBroken(k) != i) k++; return visBroken(k) < 0 || (memSide[30] >> k & 1) != 0 ? 2 : 1; }   // game 2: 0 not found, 1 damaged, 2 whole
int game_late_news(void) { int n = lateNews; lateNews = 0; return n; }   // 1 = the bag was full and something waits, 2 = what waited is in the bag
int game_vision_new(void) {
    for (int i = 0; i < 48; i++) { int *n = i < 24 ? &visNew : &visNewB; if (*n >> i % 24 & 1) { *n &= ~(1 << i % 24); return i + 1; } }
    return 0;
}
void game_vision_all(void) {   // the Debug page: every item, also in both saves
    for (int i = 0; visKey(i) >= 0; i++) for (int k = 0; k < 3; k++) *(k ? &memSlot[(k - 1) * 16640 + 4 + 24 + i / 8] : &memSide[24 + i / 8]) |= 1 << i % 8;
}
int game_flag(int n) { return storyFlag(n); }
int game_begun(void) { return (wram[0x1001] & 0xC0) != 0; }
static int sceneSum(void) {   // of the graphics of the corridor layer
    const unsigned *from = (const unsigned *)(vram + ((ppu[0x0B] >> 4 & 7) << 13)); unsigned h = 17; int n = (ppu[0x0B] >> 4 & 7) == 7 ? 2048 : 8192;
    for (int i = 0; i < n; i++) h = (h ^ from[i]) * 16777619u;
    return h == 0 ? 1 : (int)h;
}
static int sceneTiles(void) {   // only of the tiles the walls are made of: others in the same place change all the time, in battle and while game 1 turns
    const unsigned prime = 16777619u; int two = romSize != 2097152; unsigned h = 17u ^ wram[two ? 0xFF : 0x710]; unsigned char used[1024]; int from = (ppu[0x0B] >> 4 & 15) << 13;
    memset(used, 0, sizeof used); sceneViews();
    for (int i = 0; i < (two ? 5376 : 7168); i++) { h = (h ^ (unsigned)sceneView[i]) * prime; used[sceneView[i] & 1023] = 1; }
    for (int t = 0; t < 1024; t++) if (used[t]) { const unsigned *w = (const unsigned *)(vram + (from + t * 32 & 65535)); for (int i = 0; i < 8; i++) h = (h ^ w[i]) * prime; }
    return h == 0 ? 1 : (int)h;
}
void game_split_option(int on) { splitOpt = on; barOpt = 1; }
int game_split(void) { return splitDone; }
int game_page(void) { return ownPage; }
int game_tile(int x, int y) { return splitTile(x, y); }
const unsigned short *game_under(int y) { splitUnder(y); return underRow; }
int game_split_panel(void) { return oam[42 * 4 + 1] < 119 && oam[42 * 4] < 24; }
void game_draw_anew(void) { ringGen = -1; drawGen++; oamGen++; sceneStay = 0; objFrom = 0; objTo = 256; for (int i = 0; i < 256; i++) lineClean[i] = lineBack[i] = altGood[i] = idxGood[i] = lineFew[i] = 0; }   // for game_redraw, which is made by build_arm.sh
void game_scene_option(int on) { if (sceneOpt != on) { sceneOpt = on; picGen++; drawGen++; } }
u8 sceneUses[128], sceneSpotOf[128]; int scenePalWas[128], sceneShares[6], sceneSpots[8192], sceneSpotCount, sceneInkWas, sceneFlashWas;   // not static: build_arm.sh clears every variable of the core by name
static int sceneInkSum(void) { unsigned h = 17; for (int i = 0; i < 112; i++) h = (h ^ (unsigned)sceneInk[i]) * 16777619u; return (int)h; }
static void sceneTexture(unsigned short *to, int far) {
    unsigned short *strip = to + 116 * 512; int part[2] = { 256, 256 };
    if (far > 0) for (int i = 0; i < 2; i++) {   // boards, rock and flesh: the same ones, but as dark as the rows there
        int near = i ? sceneRows(88, 109) : sceneRows(2, 22), then = i ? (far == 1 ? sceneRows(78, 87) : sceneRows(74, 77)) : far == 1 ? sceneRows(23, 40) : sceneRows(41, 48);
        if (!sceneBoards()) { near = i ? sceneRows(100, 111) : sceneRows(0, 11); then = i ? (far == 1 ? sceneRows(86, 90) : sceneRows(76, 80)) : far == 1 ? sceneRows(20, 24) : sceneRows(39, 43); }   // rows at 1.25 and 2.25 squares from the eye
        part[i] = near < 1 ? 0 : then >= near ? 256 : then * 256 / near;
    }
    if (far == 0) { for (int i = 0; i < 128; i++) scenePalWas[i] = pal[i]; sceneInkWas = sceneInkSum(); sceneFlashWas = sceneFlash; }
    sceneShares[far * 2] = part[0]; sceneShares[far * 2 + 1] = part[1];
    // Three tables from a pixel's number to its colour: as it is, ceiling boards, floor boards. Only colours 2F and 3F change from line to line.
    unsigned short table[3][256];
    for (int i = 0; i < 3; i++) for (int n = 0; n < 128; n++) { int c = pal[n], s = i ? part[i - 1] : 256; if (s != 256) c = sceneShare(c, s); table[i][n] = (unsigned short)(c | 1); table[i][n + 128] = (unsigned short)(c & 0xFFFE); }
    for (int y = 0; y < 116; y++) for (int k = 0; k < 4; k++) {
        const u8 *from = sceneNum + far * 65536 + k * 16384 + y * 128; int which = y < 68 || k > 0 ? 0 : 1 + (y >= 92);
        int row = k > 0 || y < 68 ? 65 + ((sceneTop() + y - 65) >> far) : y < 92 ? (y - 68) % 12 : 111 - (y - 92) % 12, ink = sceneInk[row < 0 ? 0 : row > 111 ? 111 : row];
        if (which && part[which - 1] != 256) ink = sceneShare(ink, part[which - 1]);
        unsigned short *t = table[which]; t[0x2F] = t[0x3F] = (unsigned short)(ink | 1); t[0xAF] = t[0xBF] = (unsigned short)(ink & 0xFFFE);
        for (int x = 0; x < 128; x += 4, from += 4, to += 4) { to[0] = t[from[0]]; to[1] = t[from[1]]; to[2] = t[from[2]]; to[3] = t[from[3]]; }
    }
    int rows[112]; for (int r = 0; r < 112; r++) rows[r] = sceneRowColour(r);   // the strips, see sceneColour
    for (int x = 0; x < 512; x++) {
        int z = x * 2 + 1 - 128, a = z < 1 ? 111 : 65 + 3680 / z, b = z < 1 ? 0 : 65 - sceneTall() * 160 / z;
        strip[x] = (u16)rows[a < 0 ? 0 : a > 111 ? 111 : a]; strip[6 * 512 + x] = (u16)rows[b < 0 ? 0 : b > 111 ? 111 : b];
    }
    for (int y = 1; y < 6; y++) { memcpy(strip + y * 512, strip, 1024); memcpy(strip + (6 + y) * 512, strip + 6 * 512, 1024); }
}

// Game 2: the colours the 3D view is painted with. Others may change all the time, like those of the gauge below, without the view being painted anew.
static void sceneUsed(void) {
    memset(sceneUses, 0, sizeof sceneUses); memset(sceneSpotOf, 0, sizeof sceneSpotOf); sceneSpotCount = 0; if (romSize == 2097152) return;
    unsigned last = 0, four; sceneUses[0] = 1;   // rows of one colour are common, so four at a time
    for (int i = 0; i < 3 * 65536; i += 4) { memcpy(&four, sceneNum + i, 4); if (four == last) continue; last = four; for (int j = 0; j < 4; j++) sceneUses[four >> (j * 8) & 127] = 1; }
    for (int y = 0; y < 112; y++) { sceneUses[scenePix(0, 0, 128, y) & 127] =  2; for (int x = 66; x < 190; x += 9) sceneUses[scenePix(0, 0, x, y) & 127] |= 1; }   // sceneRowPlain, sceneRows
    for (int far = 0; far < 3; far++) for (int y = 24; y < 86; y++) { sceneDecode(256, 1, far, y); for (int x = 324; x < 444; x++) sceneUses[sceneLine[x] & 127] |= 1; }   // sceneLight
}
int sceneLast, sceneLastAt, sceneFreeAt, sceneArea;   // not static, see sceneUses
// Game 1 turns and walks by loading drawings of the way over the tiles of the walls, and puts these back afterwards. The walls of the 3D view are not
// painted from what is there meanwhile: other tiles count only once they stay, except in a fight, in a new area and right after the view has appeared.
static int sceneWaits(int all) {
    if (all != sceneLast) { sceneLast = all; sceneLastAt = frameNo; }
    if (sceneArea != wram[0x710] + 1) { sceneArea = wram[0x710] + 1; sceneFreeAt = frameNo + 30; }
    if (all == sceneWhole || sceneHash == 0 || inFight != 0 || frameNo < sceneFreeAt) return 0;
    int still = frameNo - sceneLastAt; return still >= 0 && still < (frameNo - walkFrame < 3 ? 6 : 30);
}
int game_scene(GameScene *s) {
    if (sceneOn == 0) { sceneFreeAt = frameNo + 30; return 0; }
    int two = romSize != 2097152;
    if (sceneOn == 1 && (sceneSeen != picGen || sceneHash == 0 || (!two && sceneLast != sceneWhole))) {
        int all = sceneSeen != picGen || sceneHash == 0 || two ? sceneSum() ^ (two ? wram[0xFF] << 8 : 0) : sceneLast; sceneSeen = picGen;
        if ((two || !sceneWaits(all)) && (all != sceneWhole || sceneHash == 0)) { sceneWhole = all; sceneHash = sceneTiles(); }
    }
    s->x = sceneX(); s->y = sceneY(); s->dir = (two ? wram[0xFB] : wram[0x40D]) & 3; s->steps = sceneSteps; s->graphics = sceneHash ^ sceneGlow();
    s->planks = two; s->busy = sceneOn == 2; s->near = sceneNear(); s->cut = sceneCut;
    { int a = wram[0x710]; s->lamps = two || a < 5 || a == 14 || a == 26; }
    s->boards = s->mist = s->beams = 0; s->top = sceneTop(); s->end = 87; s->tall = sceneTall(); s->door = 32; s->opens = 0;
    if (two) {   // the floor's colour changes from line to line, so what counts is the colours themselves
        unsigned h = 17; for (int i = 16; i < 128; i++) if ((sceneUses[i] || sceneFlash != 0) && ((i & 0x6F) != 0x2F || (hdmaEn & 0x18) == 0)) h = (h ^ (unsigned)pal[i]) * 16777619u;
        for (int i = 0; i < 112; i++) h = (h ^ (unsigned)sceneInk[i]) * 16777619u;
        s->colours = (int)(h & 0x7FFFFFFF) ^ sceneFlash << 8; { int a = wram[0xFF] >> 4; s->boards = a == 2 ? 1 : a == 3 ? 2 : a == 0 ? 3 : 0; }
        s->beams = sceneBeams() == 0 ? 0 : wram[0xFF] == 0x58 ? 1 : 3; s->top = sceneTop(); s->end = sceneEnd(); s->tall = sceneTall(); s->door = sceneDoorTop(); { int a = wram[0xFF] >> 4; s->opens = a == 2 ? 1 : a == 1 ? 2 : a == 4 ? 3 : a == 5 ? 4 : a == 3 ? 5 : 0; } s->mist = (ppu[0x31] & 2) != 0 && (ppu[0x2D] & 1) != 0 && (ppu[0x30] & 2) != 0; return 1;
    }
    s->colours = 0; for (int i = 1; i < 8; i++) if (palStamp[i] > s->colours) s->colours = palStamp[i];
    s->colours ^= sceneFlash << 20;
    return 1;
}
// Walls with points that glimmer, as in the Abyss: paints only the points whose colours are new, in all three textures (one after the other from to).
// Returns which of them changed, a bit each, or -1: too much is new, paint everything.
int game_scene_touch(unsigned short *to) {
    u8 fresh[128]; int more = 0, some = 0, done = 0;
    if (romSize == 2097152 || sceneFlash != 0 || sceneFlashWas != 0 || sceneInkSum() != sceneInkWas) return -1;
    for (int i = 0; i < 128; i++) {
        fresh[i] = i > 15 && sceneUses[i] != 0 && pal[i] != scenePalWas[i] && ((i & 0x6F) != 0x2F || (hdmaEn & 0x18) == 0); if (!fresh[i]) continue;
        if ((i & 0x6F) == 0x2F || (sceneUses[i] & 2) != 0) return -1;
        some = 1; if (!sceneSpotOf[i]) { sceneSpotOf[i] = 1; more = 1; }
    }
    if (more) {   // where the points are: looked up once
        sceneSpotCount = 0;
        for (int i = 0; i < 3 * 65536; i++) if (sceneSpotOf[sceneNum[i] & 127] && (i >> 7 & 127) < 116) {
            if (sceneSpotCount == 8192) { sceneSpotCount = 0; memset(sceneSpotOf, 0, sizeof sceneSpotOf); return -1; }
            sceneSpots[sceneSpotCount++] = i;
        }
    }
    if (some) for (int i = 0; i < sceneSpotCount; i++) {
        int at = sceneSpots[i], n = sceneNum[at], far = at >> 16, y = at >> 7 & 127, k = at >> 14 & 3, c; if (!fresh[n & 127]) continue;
        c = pal[n & 127]; if (k == 0 && y >= 68) { int s = sceneShares[far * 2 + (y >= 92)]; if (s != 256) c = sceneShare(c, s); }
        to[far * 65536 + y * 512 + k * 128 + (at & 127)] = (unsigned short)(n > 127 ? c & 0xFFFE : c | 1); done |= 1 << far;
    }
    for (int i = 0; i < 128; i++) if (fresh[i]) scenePalWas[i] = pal[i];
    return done;
}
int game_scene_wall(int x, int y, int side) { return (sceneKind(x, y) & 128) != 0 ? -1 : sceneWall(x, y, side); }
void game_scene_numbers(void) { sceneNumbers(); sceneUsed(); }
void game_scene_light(int light[4]) { for (int i = 0; i < 4; i++) light[i] = sceneLight(i); }
const int *game_scene_bend(void) { return sceneBend; }
const unsigned short *game_scene_mist(void) { return sceneMist; }
static void sceneTextureNow(unsigned short *to, int far) {
    if (sceneTwo() != 0) { sceneTexture(to, far); return; }
    for (int y = 0; y < 128; y++) for (int k = 0; k < 4; k++) { const u8 *from = sceneNum + k * 16384 + y * 128; for (int x = 0; x < 128; x++) *to++ = (u16)pal[*from++]; }
}
void game_scene_texture(unsigned short *to, int far) {
    int was[16], from = sceneFlash >> 8 << 4, by = ((sceneFlash & 255) - 1) << 4, k;   // a flash: these walls with the other palette
    if (sceneFlash != 0) for (k = 0; k < 16; k++) { was[k] = pal[from + k]; pal[from + k] = pal[by + k]; }
    sceneTextureNow(to, far); if (sceneFlashLeft > 1) sceneFlashLeft = 1;
    if (sceneFlash != 0) for (k = 0; k < 16; k++) pal[from + k] = was[k];
}
void game_place_name(int place, char *to, int size) {
    int p = 0x44095; to[0] = 0;
    if (place < 1 || place > 14) return;
    if (romSize == 2097152) while (--place > 0) { while (rom[p] != 0xFF) p++; p++; }
    else { p = 0x204258 + (place - 1) * 2; p = 0x200000 + ((rom[p] | rom[p + 1] << 8) & 0x7FFF); }
    nameAt(p, to, size);
}
int game_foes(GameFoe *out) {
    for (int i = 0; i < foeCount; i++) {
        out[i].id = foeId[i]; out[i].level = demonLevel(foeId[i]); out[i].met = foeMet[i]; nameOf(foeId[i], out[i].name, sizeof out[i].name);
        for (int k = 0; k < 16; k++) out[i].takes[k] = demonTakes(foeId[i], k);
    }
    return foeCount;
}
int game_party(int *ids) {
    int one = romSize == 2097152, n = 0;
    if ((wram[0x1001] & 0xC0) == 0) return 0;
    for (int x = one ? 0x1180 : 0x10C0; x < (one ? 0x1600 : 0x1540) && n < 12; x += 0x60) {
        int id = w2(x + 4), k = 0;
        if ((wram[x + 1] & 0x80) == 0 || (id > 254 && (id < 0x147 || extraAt(id) == 0))) continue;
        while (k < n && ids[k] != id) k++;
        if (k == n) ids[n++] = id;
    }
    return n;
}
void game_demon_name(int id, char *to, int size) { nameOf(id, to, size); }
void game_class_name(int c, char *to, int size) { nameAt(raceName(c), to, size); }
int game_demon_level(int id) { return demonLevel(id); }
int game_demon_class(int id) { return demonRace(id); }
int game_class_first(int c) { return raceFirst(c); }
int game_demon_price(int id) { return demonPrice(id); }
int game_money(void) { return purse(); }
int game_hero_level(void) { return wram[0x100A]; }
int game_registered(int id) { return bookBit(64, id); }
int game_owned(int id) { return ownSlot(id) != 0; }
int game_extra_there(int id) { return extraAt(id) != 0; }
int game_extra(int id) { return extraMine(id); }
int game_extra_face(int id, unsigned short *px) {   // the same pieces the battle draws (tools/gba/pack.cs)
    int p = extraAt(id), lay, cols, rows, pal, sheet, x0, y0, cell = 0;
    if (p == 0) return 0;
    lay = 0x30000 + ((rom2(p + 12) & 0x7FFF) + 0); if (romSize == 2097152) lay = 0x1F8000 + ((rom2(p + 12) + 0x1200) & 0x7FFF); else lay = rom2(lay) >= 0x7000 ? 0x30000 + ((rom2(lay) + 0x8B90) & 0x7FFF) : 0x78000 + ((rom2(lay) + 0x9960) & 0x7FFF);
    pal = extraBank(id) * 0x8000 + (rom2(p + 4) & 0x7FFF); sheet = rom[p + 8] * 0x8000 + (rom2(p + 6) & 0x7FFF);
    cols = rom[lay + 1] + 1; rows = rom[lay + 2] + 1; x0 = 40 - cols * 8; y0 = rows * 16 > 88 ? 46 - rows * 8 : 88 - rows * 16;
    for (int i = 0; i < 92; i++) for (int k = 0; k < 80; k++) px[i * 128 + k] = romSize == 2097152 ? 0x63DD : 0x318D;   // the backing of the old portraits in demons.bin
    for (lay += 5; cell < cols * rows; lay += 2) {
        if (rom[lay] == 0) { cell += rom[lay + 1] / 2; continue; }
        int tile = rom[lay] & 0x7F, x = x0 + cell % cols * 16, y = y0 + cell / cols * 16; cell++;
        for (int v = 0; v < 16; v++) for (int u = 0; u < 16; u++) {
            int t = sheet + (tile + u / 8 + v / 8 * 16) * 32 + v % 8 * 2, b = 7 - u % 8, c, at = (y + v) * 128 + x + u;
            c = (rom[t] >> b & 1) | (rom[t + 1] >> b & 1) << 1 | (rom[t + 16] >> b & 1) << 2 | (rom[t + 17] >> b & 1) << 3;
            if (c == 0 || x + u < 0 || x + u > 79 || y + v < 0 || y + v > 91) continue;
            c = rom2(pal + c * 2); px[at] = (unsigned short)((c & 31) << 11 | (c >> 5 & 31) << 6 | (c >> 10 & 31) << 1 | 1);
        }
    }
    return 1;
}
int game_demon_takes(int id, int kind) { return demonTakes(id, kind); }
int game_fuse(int a, int b) { int r = fuse(a, b); return r < 0 ? -1 : r + fuseRandom * 1024; }
unsigned game_fuse_key(void) { int one = romSize == 2097152; return (unsigned)fnv(wram + (one ? 0x7C0 : 0xE00), one ? 32 : 48) * 200 + wram[0x100A] * 2 + (unsigned)(optIf != 0); }
int game_buy(int id) { return demonBuy(id); }
void game_wild_art(int on) { wildArt = on; }
int game_special(void) { return wildOwn(); }
int game_hall(void) { return hallAsk; }   // 1 the compendium, 2 the Repair Garage, 3 Play Coins at a casino
int game_chips(void) { return chips(); }
int game_garage_chips(int id) { return extraNeeds(id, 0); }
int game_garage_fee(int id) { return extraFee(id); }
int game_garage_old(int id) { return extraNeeds(id, 3); }
int game_garage_way(int id) { return extraWay(id); }
int game_garage_may(int id) { return extraMay(id); }
int game_garage_make(int id) { return extraMake(id); }
int game_garage_reduce(int id) { return extraReduce(id); }
int game_garage_gift(void) { return garageGift(); }
void game_hall_again(void) { hallPairs(); }
void game_hall_close(void) { hallAsk = 0; }
int game_skill_ask(void) { return skillAsk == 1; }
int game_skills(GameSkill *out) {
    for (int i = 0; i < skillCount; i++) { out[i].from = skillFrom[i]; out[i].cost = skillCost(skillPool[i]); out[i].on = skillOn[i]; nameAt(skillName(skillPool[i]), out[i].name, sizeof out[i].name); }
    return skillCount;
}
int game_skill_most(void) { return skillMost(); }
int game_skill_demon(int from) { int x; if (from == 0) return skillNew; x = skillParent(from - 1); return x ? w2(x + 4) : 255; }
void game_skill_done(const unsigned char *on) { for (int i = 0; i < skillCount; i++) skillOn[i] = on[i]; if (skillAsk == 1) skillDone(); }
void game_skill_cancel(void) { if (skillAsk == 1) skillAsk = 4; }
