// TwinRun runtime. Contains no game data: ROMs are read from sdmc:/3ds/twinrun/.
#include <3ds.h>
#include <citro2d.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../core/game.h"

#define DIR_ "sdmc:/3ds/twinrun/"
#define VERSION "11.18"   // whole numbers for new features, points for fixes; the first line of the log and build/releases/<number>
#define PLANES 4
#define SAVE_SIZE 8192
#define AUDIO_BUFS 10
#define AUDIO_MAX 2048
#define DARK C2D_Color32(8, 9, 18, 255)

typedef enum { ROM_MISSING, ROM_WRONG, ROM_OK } RomState;
typedef struct { const char *label, *path; u32 size, crc; RomState state; u8 *data; bool saved; } RomSlot;
static RomSlot roms[2] = {
    { "Shin Megami Tensei", DIR_ "game1.sfc", 2097152, 0x9165294a, ROM_MISSING, NULL, false },
    { "Shin Megami Tensei II", DIR_ "game2.sfc", 2621440, 0x6a49a51a, ROM_MISSING, NULL, false },
};
static u32 crcTable[256];
static GameView view;
static C3D_Tex planeTex[PLANES];
static ndspWaveBuf waves[AUDIO_BUFS];
static s16 *audioMem;
#include "log.inc"
static bool audioOn;
static int soundTail;
static u8 lastSave[SAVE_SIZE];
static int game;   // 0 or 1: the one that is running
static const char *savePath(const char *kind) { static char s[2][48]; static int n; n ^= 1; snprintf(s[n], sizeof s[n], DIR_ "game%d.%s", game + 1, kind); return s[n]; }

// The untouched images stay in memory, so one game can lead into the other without a pause.
static u8 *loadRom(RomSlot *slot) {
    slot->state = ROM_MISSING;
    FILE *f = fopen(slot->path, "rb");
    if (!f) { logFail("%s: MISSING (errno %d)", slot->path, errno); return NULL; }
    u8 *data = malloc(slot->size + 1);
    if (!data) logFail("%s: no memory for it", slot->path);
    size_t n = data ? fread(data, 1, slot->size + 1, f) : 0;
    fclose(f);
    u32 crc = ~0u;
    for (size_t i = 0; i < n; i++) crc = (crc >> 8) ^ crcTable[(crc ^ data[i]) & 255];
    slot->state = n == slot->size && ~crc == slot->crc ? ROM_OK : ROM_WRONG;
    if (slot->state == ROM_OK) { logLine("%s: ok, %u bytes", slot->path, n); return data; }
    logFail("%s: WRONG, %u bytes with sum %08lx instead of %lu with %08lx", slot->path, n, ~crc, slot->size, slot->crc);
    free(data);
    return NULL;
}

#if __has_include("debug_page.inc") && __has_include("tests.inc")
#define TOOLS 1   // the Debug and What to test pages. The public version comes without these two files and so without the pages
#endif
static bool testing;   // in a place of the What to test page: nothing is written to the player's files (tests.inc)
// Written to a temporary file first, so losing power while saving cannot destroy the previous save.
static bool writeSave(void) {
    FILE *f = fopen(savePath("tmp"), "wb");
    if (!f) { logFail("save: the file cannot be opened (errno %d)", errno); return false; }
    bool ok = fwrite(view.save, 1, SAVE_SIZE, f) == SAVE_SIZE;
    ok = fclose(f) == 0 && ok;
    if (!ok) { logFail("save: writing failed (errno %d)", errno); return false; }
    remove(savePath("bak"));
    rename(savePath("sav"), savePath("bak"));
    if (rename(savePath("tmp"), savePath("sav")) != 0) { logFail("save: renaming failed (errno %d)", errno); return false; }
    memcpy(lastSave, view.save, SAVE_SIZE);
    return true;
}
static void readSave(void) {   // mendFiles has already put the spare copy in its place if that was needed
    FILE *f = fopen(savePath("sav"), "rb");
    if (!f) logLine("save file: none yet");
    else {
        if (fread(lastSave, 1, SAVE_SIZE, f) == SAVE_SIZE) { memcpy(view.save, lastSave, SAVE_SIZE); logLine("save file: ok"); } else logFail("save file: TOO SHORT, not used");
        fclose(f);
    }
    memcpy(lastSave, view.save, SAVE_SIZE);
}

// What the app keeps beside the save file, written whenever that is: the demon book, and the recent memories with the side objectives.
// Each has a temporary file of its own, so whenever the power goes one whole copy is left.
static u8 lastBook[256], lastMem[GAME_MEMORY_SLOTS];
static void readBeside(const char *kind, u8 *last, u8 *to, size_t size) {
    FILE *f = fopen(savePath(kind), "rb");
    if (!f || fread(last, 1, size, f) != size) memset(last, 0, size);
    if (f) fclose(f);
    memcpy(to, last, size);
}
static bool writeBeside(const char *kind, const char *spare, u8 *last, const u8 *from, size_t size) {
    if (memcmp(last, from, size) == 0) return true;
    FILE *f = fopen(savePath(spare), "wb");
    bool ok = f && fwrite(from, 1, size, f) == size;
    if (f) ok = fclose(f) == 0 && ok;
    if (ok) remove(savePath(kind));
    if (!ok || rename(savePath(spare), savePath(kind)) != 0) { logFail("save: the %s file could not be written (errno %d)", kind, errno); return false; }
    memcpy(last, from, size);
    return true;
}
static long fileSize(const char *path) {   // -1: not there
    FILE *f = fopen(path, "rb"); long n = -1;
    if (f) { if (fseek(f, 0, SEEK_END) == 0) n = ftell(f); fclose(f); }
    return n;
}
// If writing was cut short the last time, a file may be missing or too short. Then a whole copy that is still there takes its place.
// A file that is too short is kept as .bad.
static void mendFile(const char *kind, const char *spare, const char *older, long size) {
    long n = fileSize(savePath(kind));
    if (n >= size) return;
    const char *from = fileSize(savePath(spare)) >= size ? spare : older && fileSize(savePath(older)) >= size ? older : NULL;
    if (!from) return;
    if (n >= 0) { remove(savePath("bad")); rename(savePath(kind), savePath("bad")); }
    if (rename(savePath(from), savePath(kind)) == 0) logLine("game%d.%s was %s: game%d.%s took its place", game + 1, kind, n < 0 ? "missing" : "too short", game + 1, from);
    else logFail("game%d.%s is damaged and could not be mended (errno %d)", game + 1, kind, errno);
}
static void mendFiles(void) {
    int was = game;
    for (game = 0; game < 2; game++) { mendFile("sav", "tmp", "bak", SAVE_SIZE); mendFile("book", "booktmp", NULL, sizeof lastBook); mendFile("mem", "memtmp", NULL, sizeof lastMem); }
    game = was;
}

static void audioInit(void) {
    Result start = ndspInit(); audioOn = R_SUCCEEDED(start);   // needs the console's own dspfirm.cdc dump
    audioMem = linearAlloc(AUDIO_BUFS * AUDIO_MAX * 4);
    if (!audioMem) audioOn = false;
    FILE *firm = fopen("sdmc:/3ds/dspfirm.cdc", "rb"); if (firm) fclose(firm);
    if (audioOn) logLine("sound: ok"); else logFail("sound: FAILED, code %08lx, memory %s, sdmc:/3ds/dspfirm.cdc %s", start, audioMem ? "ok" : "none", firm ? "is there" : "is missing");
    if (!audioOn) return;
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    ndspChnReset(0);
    ndspChnSetInterp(0, NDSP_INTERP_LINEAR);
    ndspChnSetRate(0, 31903.0f);         // 533.2 samples per game frame at the 3DS refresh rate of 59.83 Hz
    ndspChnSetFormat(0, NDSP_FORMAT_STEREO_PCM16);
    for (int i = 0; i < AUDIO_BUFS; i++) {
        waves[i].data_vaddr = audioMem + i * AUDIO_MAX * 2;
        waves[i].status = NDSP_WBUF_DONE;
    }
}
static bool soundRuns;   // sound was sent for the picture before, so an empty queue is a gap one can hear
static int soundQueued(void) { int n = 0; for (int i = 0; audioOn && i < AUDIO_BUFS; i++) n += waves[i].status != NDSP_WBUF_DONE; return n; }
static void audioPush(void) {
    int count = (*view.soundHead - soundTail) & 4095;
    if (count == 0) return;
    int queued = soundQueued();
    if (audioOn && soundRuns && queued == 0) { countDry++; if (logDetail) logLine("sound ran dry"); }
    if (queued == AUDIO_BUFS) countFull++;
    if (audioOn && queued == 0) {   // two frames of silence first: the game may run that much late without a gap
        for (int i = 0; i < AUDIO_BUFS; i++) if (waves[i].status == NDSP_WBUF_DONE) {
            memset((void *)waves[i].data_vaddr, 0, 1066 * 4); waves[i].nsamples = 1066; DSP_FlushDataCache(waves[i].data_vaddr, 1066 * 4); ndspChnWaveBufAdd(0, &waves[i]); break;
        }
    }
    soundRuns = true;
    if (count > AUDIO_MAX) { soundTail = (soundTail + count - AUDIO_MAX) & 4095; count = AUDIO_MAX; }
    for (int i = 0; audioOn && i < AUDIO_BUFS; i++) {
        ndspWaveBuf *w = &waves[i];
        if (w->status != NDSP_WBUF_DONE) continue;
        s16 *out = (s16 *)w->data_vaddr;
        for (int k = 0; k < count; k++) {
            int s = (soundTail + k) & 4095;
            out[k * 2] = view.sound[s * 2];
            out[k * 2 + 1] = view.sound[s * 2 + 1];
        }
        w->nsamples = count;
        DSP_FlushDataCache(out, count * 4);
        ndspChnWaveBufAdd(0, w);
        break;
    }
    soundTail = *view.soundHead;   // if every buffer is still queued the sound is ahead, so drop this piece
}

// ---- Options, kept in settings.txt for both games. The first value of each is the original game. ----
enum { ENCOUNTERS, EXP, MONEY, MAGNETITE, SCREEN, COMPENDIUM, SKILLS, MEMORIES, DUNGEONS, DISTANCE, GBA, SHARP, FROMIF, VISION, WILD, COINS, OPTIONS };
static const int usual[OPTIONS] = { [COMPENDIUM] = 1, [MEMORIES] = 1, [DUNGEONS] = 1, [SHARP] = 1, [VISION] = 1 };   // everything else starts at its first choice
static int option[OPTIONS] = { [COMPENDIUM] = 1, [MEMORIES] = 1, [DUNGEONS] = 1, [SHARP] = 1, [VISION] = 1 };
static const char *const optionNames[OPTIONS] = { "Encounters", "EXP", "Money", "Magnetite", "Screen", "Compendium", "Fusion: pick skills", "Goals and memories", "3D dungeons", "Increase draw distance", "GBA demons", "Sharper picture", "SMT if... demons", "Visionary Items", "Wild Wasteland", "3DS Play Coins" };
static const char *const optionValues[4][4] = { { "Normal", "Half", "None", "Double" }, { "Normal", "x2", "x4", "Half" }, { "Full", "4:3", "Original" }, { "Off", "On" } };
static int choices(int i) { return i >= COMPENDIUM ? 2 : i == SCREEN ? 3 : 4; }
static bool gbaFile, ifFile, artFile, zombiesOld;   // gba.bin and if.bin are there and whole (addGba)
static int visCount; static bool visAny(void);   // how many scenes vision.bin has, 0 without it (vision.inc)
static int scriptScene = 1;   // tests: 0 no dungeons in 3D, 2 all of them
static u64 bought[2];   // the Visionary Items bought with Play Coins, for each game (bought.bin, playcoin.inc)
static void useOptions(void) { game_options(option[ENCOUNTERS], option[EXP], option[MONEY], option[MAGNETITE], option[COMPENDIUM], option[SKILLS], option[GBA], option[FROMIF], option[WILD], option[VISION], option[COINS] ? option[VISION] ? 3 : 1 : 0); game_vision_bought((int)(bought[game] & 0xFFFFFF), (int)(bought[game] >> 24)); game_scene_option(option[DUNGEONS] ? scriptScene : 0); game_split_option(option[SHARP] && option[SCREEN] == 0); }
// The Options pages: the first leads to the others. Few enough rows that everything is in sight; the buttons go on playing the game.
enum { TO_BUTTONS = OPTIONS, TO_SPEED, TO_DEBUG, TO_TESTS, TO_BACK, TO_SET, TO_SUB, SUBS = 4, SUB_ROWS = 9 };   // TO_SUB + n leads to submenu n
static const char *const subNames[SUBS] = { "Options", "Difficulty", "Features", "Picture" };
static const int subRows[SUBS][SUB_ROWS] = {
    { TO_SUB + 1, TO_SUB + 2, TO_SUB + 3, WILD, COINS, TO_BUTTONS, TO_SPEED, TO_DEBUG, TO_TESTS },
    { TO_SET, ENCOUNTERS, EXP, MONEY, MAGNETITE, TO_BACK, -1, -1, -1 },
    { TO_SET, COMPENDIUM, GBA, FROMIF, VISION, SKILLS, MEMORIES, TO_BACK, -1 },
    { SCREEN, SHARP, DUNGEONS, DISTANCE, TO_BACK, -1, -1, -1, -1 },
};
static int sub;   // the submenu that is open, 0 = the first page
static bool testsHere;   // tests.bin is on the card; without it the list leaves out its last row, "What to test"
static int subCount(void) { int n = SUB_ROWS; while (subRows[sub][n - 1] < 0) n--; 
#ifndef TOOLS
    if (sub == 0) return n - 2;   // Debug and What to test come last
#endif
    return sub == 0 && !testsHere ? n - 1 : n;
}
// The switch on top of submenus 1 and 2 sets the options below it at once. Changing one of them by hand makes it Custom, and going
// round to Custom brings back what the player had before trying the others.
enum { SETS = 2 };
static const int setSize[SETS] = { 4, 6 };
static const int setCustom[SETS] = { 3, 2 };   // where Custom is; the choices before it are fixed
static const char *const setNames[SETS][4] = { { "Easy", "Normal", "Hard", "Custom" }, { "Original", "Enhanced", "Custom" } };
static const int presets[SETS][3][6] = { { { 1, 1, 1, 1 }, { 0, 0, 0, 0 }, { 0, 3, 3, 3 } }, { { 0, 0, 0, 0, 0, 0 }, { 1, 1, 1, 1, 1, 1 } } };   // in the order of the rows
static int picked[SETS], own[OPTIONS];   // own: the player's own choices while a fixed one is on
static int setOption(int g, int k) { return subRows[g + 1][k + 1]; }
static void setPick(int g, int to) {
    for (int k = 0; k < setSize[g]; k++) if (picked[g] == setCustom[g]) own[setOption(g, k)] = option[setOption(g, k)];
    picked[g] = to;
    for (int k = 0; k < setSize[g]; k++) option[setOption(g, k)] = to == setCustom[g] ? own[setOption(g, k)] : presets[g][to][k];
}
static void setFind(int g) {   // which one the options amount to
    for (picked[g] = 0; picked[g] < setCustom[g]; picked[g]++) { int same = 0; for (int k = 0; k < setSize[g]; k++) same += option[setOption(g, k)] == presets[g][picked[g]][k]; if (same == setSize[g]) return; }
}
static bool optionChanged(int i) {   // to be shown lit: not as usual, unless a fixed choice says so
    for (int g = 0; g < SETS; g++) for (int k = 0; k < setSize[g]; k++) if (setOption(g, k) == i && picked[g] != setCustom[g]) return false;
    return option[i] != usual[i];
}
static bool subChanged(int s) { for (int i = 0; i < SUB_ROWS; i++) { int o = subRows[s][i]; if (o >= 0 && o < OPTIONS && optionChanged(o)) return true; } return false; }
// ---- The buttons, which can be changed on the Buttons page under Options. The same for both games. ----
enum { DO_A, DO_B, DO_MAP, DO_HEAL, DO_REPEAT, DO_FAST, ACTIONS };
static const char *const actionNames[ACTIONS] = { "Menu, talk", "Back", "Map", "Heal the party", "Battle: repeat", "Hold: faster" };
static const u32 actionKeys[ACTIONS] = { KEY_A, KEY_B, KEY_L, KEY_X, KEY_Y, KEY_R };   // what each is unless changed; the rest of the app and the games only know these
static const struct { u32 key; const char *name; } keyList[8] = { { KEY_A, "A" }, { KEY_B, "B" }, { KEY_L, "L" }, { KEY_X, "X" }, { KEY_Y, "Y" }, { KEY_R, "R" }, { KEY_ZL, "ZL" }, { KEY_ZR, "ZR" } };
static int keyOf[ACTIONS] = { 0, 1, 2, 3, 4, 5 };   // places in keyList
static int waiting = -1;   // the action whose new button is awaited
static const char *keyName(int action) { return keyList[keyOf[action]].name; }
static u32 virt(u32 k) {   // the buttons pressed -> what they stand for
    u32 out = k & ~(KEY_A | KEY_B | KEY_L | KEY_X | KEY_Y | KEY_R | KEY_ZL | KEY_ZR);
    for (int i = 0; i < ACTIONS; i++) if (k & keyList[keyOf[i]].key) out |= actionKeys[i];
    return out;
}
static void giveKey(int action, u32 down) {   // an action that had the button gets this one's old button, so nothing is ever left without
    for (int k = 0; k < 8; k++) if (down & keyList[k].key) {
        for (int i = 0; i < ACTIONS; i++) if (keyOf[i] == k) keyOf[i] = keyOf[action];
        keyOf[action] = k; return;
    }
}
static bool keysChanged(void) { for (int i = 0; i < ACTIONS; i++) if (keyOf[i] != i) return true; return false; }
static void readOptions(void) {   // the options, the form of the file (14), the buttons, the two switches, the player's own choices
    FILE *f = fopen(DIR_ "settings.txt", "r"); if (!f) f = fopen(DIR_ "settings.tmp", "r"); int v[48], n = 0, count, from = 0, seen = 0, got = 0;
    memcpy(own, option, sizeof own); for (int g = 0; g < SETS; g++) setFind(g);
    if (!f) { logLine("settings.txt: none, the usual ones are used"); return; }
    while (n < 48 && fscanf(f, "%d", &v[n]) == 1) n++;
    fclose(f);
    enum { FORM9 = FROMIF, FORM10 = VISION, FORM11 = WILD, FORM12 = COINS };   // so many options up to form 9
    // the oldest first: where they have their form, the newer ones have a choice of two
    if (n > SKILLS && v[SKILLS] == 2) { count = SKILLS; from = SKILLS + 1; }   // form 2 had no skill choice
    else if (n > MEMORIES && v[MEMORIES] == 3) { count = MEMORIES; from = MEMORIES + 1; }   // form 3 had no goals and memories
    else if (n > DUNGEONS && v[DUNGEONS] == 4) { count = DUNGEONS; from = DUNGEONS + 1; }   // form 4 had no 3D dungeons
    else if (n > GBA && v[GBA] == 5) { count = GBA; from = GBA + 1; }   // form 5 had no GBA demons
    else if (n > SHARP && v[SHARP] == 6) { count = SHARP; from = SHARP + 1; }   // form 6 had no sharper picture
    else if (n > FORM9 && (v[FORM9] == 7 || v[FORM9] == 9)) { count = FORM9; from = FORM9 + 1; }   // form 9 had no demons of SMT if...
    else if (n > FORM10 && v[FORM10] == 10) { count = FORM10; from = FORM10 + 1; }   // form 10 had no Visionary Items
    else if (n > FORM11 && v[FORM11] == 11) { count = FORM11; from = FORM11 + 1; }   // form 11 had no Wild Wasteland
    else if (n > FORM12 && v[FORM12] == 12) { count = FORM12; from = FORM12 + 1; }   // form 12 had no Play Coins
    else if (n > OPTIONS && (v[OPTIONS] == 13 || v[OPTIONS] == 14)) { count = OPTIONS; from = OPTIONS + 1; }
    else if (n > FORM9 + 1 && v[FORM9 + 1] == 8) { count = FORM9; from = FORM9 + 2; }   // form 8, only in build 3.2, had a switch for the log at the end
    else count = n < COMPENDIUM ? n : COMPENDIUM;   // before form 2 the compendium started off, so an "off" there was nobody's choice
    for (int i = 0; i < count; i++) if (v[i] >= 0 && v[i] < choices(i)) option[i] = v[i];
    if (from) while (got < ACTIONS && from + got < n && v[from + got] >= 0 && v[from + got] < 8 && !(seen >> v[from + got] & 1)) seen |= 1 << v[from + got++];
    if (got == ACTIONS) memcpy(keyOf, v + from, sizeof keyOf);
    memcpy(own, option, sizeof own);
    int at = from + ACTIONS; bool two = from && n >= at + SETS + count && v[from - 1] >= 9;   // older forms had no switches
    for (int i = 0; two && i < count; i++) if (v[at + SETS + i] >= 0 && v[at + SETS + i] < choices(i)) own[i] = v[at + SETS + i];
    if (two && v[at + 1] == 1) for (int k = 0; k < setSize[1]; k++) option[setOption(1, k)] = presets[1][1][k];   // Enhanced: also what is newer than the file
    if (from && count > VISION && v[from - 1] < 14) option[VISION] = own[VISION] = 1;   // up to form 13 the Visionary Items started off; from 14 on an "off" is the player's choice
    for (int g = 0; g < SETS; g++) { setFind(g); if (two && v[at + g] == setCustom[g]) picked[g] = setCustom[g]; }
    logLine("settings.txt: ok, %d options, buttons %s", count, got == ACTIONS ? "ok" : "as usual");
}
static void logOptions(void) {
    char s[200]; int n = 0; for (int i = 0; i < OPTIONS; i++) n += snprintf(s + n, sizeof s - n, " %d", option[i]);
    snprintf(s + n, sizeof s - n, ", buttons %s %s %s %s %s %s", keyName(0), keyName(1), keyName(2), keyName(3), keyName(4), keyName(5));
    logLine("difficulty %s, features %s, options (in the order of the source):%s", setNames[0][picked[0]], setNames[1][picked[1]], s);
}
static void writeOptions(void) {
    FILE *f = fopen(DIR_ "settings.tmp", "w");   // the old one stays until the new one is complete
    if (!f) { logFail("settings.txt: cannot be written (errno %d)", errno); return; }
    logOptions();
    for (int i = 0; i < OPTIONS; i++) fprintf(f, "%d ", option[i]);
    fprintf(f, "14"); for (int i = 0; i < ACTIONS; i++) fprintf(f, " %d", keyOf[i]);
    for (int g = 0; g < SETS; g++) { for (int k = 0; k < setSize[g]; k++) if (picked[g] == setCustom[g]) own[setOption(g, k)] = option[setOption(g, k)]; fprintf(f, " %d", picked[g]); }
    for (int i = 0; i < OPTIONS; i++) fprintf(f, " %d", own[i]);
    fprintf(f, "\n"); bool ok = !ferror(f); ok = fclose(f) == 0 && ok;
    if (ok) remove(DIR_ "settings.txt");
    if (!ok || rename(DIR_ "settings.tmp", DIR_ "settings.txt") != 0) logFail("settings.txt: writing failed (errno %d)", errno);
}

// ---- Quick save: one for each game, apart from the game's own saves. ----
static const char *quickPath(const char *kind) { static char s[2][48]; static int n; n ^= 1; snprintf(s[n], sizeof s[n], DIR_ "quick%d.%s", game + 1, kind); return s[n]; }
static bool quickExists(void) { for (int i = 0; i < 2; i++) { FILE *f = fopen(quickPath(i ? "tmp" : "bin"), "rb"); if (f) { fclose(f); return true; } } return false; }
static bool quickSave(void) {
    int size = game_quick_size(); u8 *data = malloc(size);
    if (!data) return false;
    game_quick_write(data);
    FILE *f = fopen(quickPath("tmp"), "wb");   // the old one stays until the new one is complete
    bool ok = f && fwrite(data, 1, size, f) == (size_t)size;
    if (f) ok = fclose(f) == 0 && ok;
    free(data);
    if (!ok) return false;
    remove(quickPath("bin"));
    return rename(quickPath("tmp"), quickPath("bin")) == 0;
}
enum { ROWS = 14 };   // lines of the compendium (hall.inc)
static struct { bool open, ask, yes, garage; int at, top, count, left, page; const char *note; u16 ids[300]; bool trade, special; int have; } hall;   // garage: it is the Repair Garage (garage.inc)
static struct { bool open; int at, top, count, left; const char *note; GameSkill list[24]; u8 on[24]; } sk;   // the skill choice (skills.inc)
static bool sceneAgain;      // and make the 3D view anew
static bool memForgetSoon;   // a quick save was loaded: look at the memories afresh
static bool quickRead(const char *kind) {
    FILE *f = fopen(quickPath(kind), "rb"); bool ok = false;
    if (!f) return false;
    fseek(f, 0, SEEK_END); long size = ftell(f); rewind(f);
    u8 *data = size > 0 && size < 4 << 20 ? malloc(size) : NULL;
    if (data) ok = fread(data, 1, size, f) == (size_t)size && game_quick_read(data, size);
    free(data); fclose(f);
    if (ok) { soundTail = *view.soundHead; hall.open = sk.open = false; memForgetSoon = sceneAgain = true; }
    return ok;
}
static bool quickLoad(void) { return quickRead("bin") || quickRead("tmp"); }   // the second if the power went while saving

static int snesButtons(u32 k) {
    static const u32 map[][2] = {
        { KEY_B, 0x8000 }, { KEY_Y, 0x4000 }, { KEY_SELECT, 0x2000 }, { KEY_START, 0x1000 },
        { KEY_UP, 0x0800 }, { KEY_DOWN, 0x0400 }, { KEY_LEFT, 0x0200 }, { KEY_RIGHT, 0x0100 },
        { KEY_A, 0x0080 }, { KEY_X, 0x0040 }, { KEY_L, 0x0020 }, { KEY_R, 0x0010 } };
    int out = 0;
    for (size_t i = 0; i < sizeof map / sizeof map[0]; i++) if (k & map[i][0]) out |= map[i][1];
    return out;
}

static void uploadPlanes(void) {
    bool wide = false;
    for (int y = 0; y < 224; y++) wide |= view.bright[y] > 15;
    for (int p = 0; p < 2; p++) C3D_TexSetFilter(&planeTex[p], wide ? GPU_LINEAR : GPU_NEAREST, wide ? GPU_LINEAR : GPU_NEAREST);
    for (int p = 0; p < PLANES; p++) {
        if (!(*view.planeUsed >> p & 1)) continue;
        u16 *src = view.planes + p * 65536;
        GSPGPU_FlushDataCache(src, 256 * 224 * 2);
        C3D_SyncDisplayTransfer((u32 *)src, GX_BUFFER_DIM(256, 256), (u32 *)planeTex[p].data, GX_BUFFER_DIM(256, 256),
            GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(1) | GX_TRANSFER_RAW_COPY(0) |
            GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGB5A1) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB5A1) |
            GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO));
    }
}
// The picture is put together at twice its size (512x448, sharp), then scaled smoothly to the screen, so uneven scaling does not
// make letters ragged. Rows with 512 columns fit exactly. "Original" goes straight to the screen, one pixel for one.
static C3D_Tex bigTex; static C3D_RenderTarget *big;
#include "scene3d.inc"
static void uploadPlanes(void);
#include "sharp.inc"
static void drawPlanes(float x0, float y0, float sx, float sy, float slider, int eye) {
    // The furthest plane moves most. Plane 3 (text and menus) stays at screen depth.
    bool level = levelPage();
    bool split = game_split() && !sc.on, over = sc.on || split;   // split: the scenery is in plane 1, under what is see-through in plane 0
    for (int m = 0; m < (split ? 2 * PLANES : PLANES); m++) {   // split: first the rows of the view, then those under it, where the planes are in their usual order
        int n = m % PLANES, under = m / PLANES, p = split && !under && n < 2 ? n ^ 1 : n, last = split && !under ? 119 : 224;
        if (!(*view.planeUsed >> p & 1)) continue;
        for (int y = under ? 119 : 0; y < last; ) {
            int b = view.bright[y], end = y + 1, stop = !over || p ? 224 : y < 7 ? 7 : y < 119 ? 119 : 224;
            bool half = over && !p && y >= 7 && y < 119;   // over the 3D view this plane is blended half and half
            float shift = level ? 0 : (PLANES - 1 - (half ? 2 : p)) * 1.5f * slider * (eye == 0 ? -1.0f : 1.0f);
            while (end < stop && end < last && view.bright[end] == b) end++;
            C2D_ImageTint tint;
            C2D_PlainImageTint(&tint, C2D_Color32(0, 0, 0, half ? 128 : 255), 1.0f - (b & 15) / 15.0f);
            if (b > 15) {   // 512 columns: planes 0 and 1 are the two halves, without depth
                if (p < 2) {
                    Tex3DS_SubTexture sub = { 256, end - y, 0.0f, 1.0f - y / 256.0f, 1.0f, 1.0f - end / 256.0f };
                    C2D_Image img = { &planeTex[p], &sub };
                    C2D_DrawImageAt(img, x0 + p * 128.0f * sx, y0 + y * sy, 0.1f + n * 0.2f, &tint, sx * 0.5f, sy);
                }
            } else if (b > 0) {
                // The place in the texture is moved, not the piece on the screen: beyond its edge the last column repeats, so nothing black is left at the sides.
                Tex3DS_SubTexture sub = { 256, end - y, -shift / 256.0f, 1.0f - y / 256.0f, 1.0f - shift / 256.0f, 1.0f - end / 256.0f };
                C2D_Image img = { &planeTex[p], &sub };
                C2D_DrawImageAt(img, x0, y0 + y * sy, 0.1f + n * 0.2f, &tint, sx, sy);
            }
            y = end;
        }
    }
    if (game_split() == 2 && (view.bright[12] & 15)) {   // game 1's enemy icons, which are kept apart
        C2D_ImageTint tint; C2D_PlainImageTint(&tint, C2D_Color32(0, 0, 0, 255), 1.0f - (view.bright[12] & 15) / 15.0f);
        Tex3DS_SubTexture sub = { 256, 25, 0.0f, 1.0f - 224 / 256.0f, 1.0f, 1.0f - 249 / 256.0f }; C2D_Image img = { &planeTex[2], &sub };
        C2D_DrawImageAt(img, x0, y0, 0.95f, &tint, sx, sy);
    }
}
static void drawGame(C3D_RenderTarget *target, float slider, int eye) {
    if (sh.kind) { drawSharp(target, slider, eye); return; }
    if ((option[SCREEN] == 2 && !sc.on) || !big) {
        C2D_TargetClear(target, C2D_Color32(0, 0, 0, 255));
        C2D_SceneBegin(target);
        drawPlanes(72, 8, 1, 1, slider, eye);
        return;
    }
    float w = option[SCREEN] == 2 ? 256 : option[SCREEN] == 1 ? 320 : 400, h = option[SCREEN] == 2 ? 224 : 240;
    C2D_TargetClear(big, 0);   // no alpha in this one
    C2D_SceneBegin(big);
    sceneDraw(big, slider, eye, view.bright[60] & 15);
    drawPlanes(0, 0, 2, 2, slider * 256.0f / w, eye);   // the same depth as at the original size
    C2D_TargetClear(target, C2D_Color32(0, 0, 0, 255));
    C2D_SceneBegin(target);
    Tex3DS_SubTexture sub = { 512, 448, 0.0f, 1.0f, 1.0f, 1.0f - 448 / 512.0f };
    C2D_Image img = { &bigTex, &sub };
    C2D_DrawImageAt(img, (400 - w) / 2, (240 - h) / 2, 0.5f, NULL, w / 512.0f, h / 448.0f);
}

// ---- Text and the plain title screen, used when title.bin is missing. No pictures from the games are used here. ----
static C2D_TextBuf textBuf;
static C2D_Font font;
static const char *title = "Ky\xc5\xabyaku Shin Megami Tensei";
static bool skin;   // draw in the running game's own style, see skin.inc
static void say(const char *s, float x, float y, u32 colour, float across, bool bold);
static void text(const char *s, float x, float y, float size, u32 colour, float across) {   // across: 0 left, 0.5 centre, 1 right
    if (skin) { bool bold = game && size >= 0.5f; say(s, x, y + size * 15 - (bold ? 6 : 4), colour, across, bold); return; }
    C2D_Text t;
    float w, h;
    C2D_TextFontParse(&t, font, textBuf, s);
    C2D_TextOptimize(&t);
    C2D_TextGetDimensions(&t, size, size, &w, &h);
    C2D_DrawText(&t, C2D_WithColor, x - w * across, y, 0.9f, size, size, colour);
}
static u32 mix(int r, int g, int b, float k) { return C2D_Color32((u8)(r * k), (u8)(g * k), (u8)(b * k), 255); }
static void tower(float x, float base, float wide, float tall, float glow, int marks) {
    u32 left = mix(70, 96, 128, 0.35f + 0.65f * glow), right = mix(28, 38, 62, 0.45f + 0.55f * glow);
    C2D_DrawTriangle(x, base - tall, left, x - wide, base, left, x, base, left, 0.5f);
    C2D_DrawTriangle(x, base - tall, right, x, base, right, x + wide, base, right, 0.5f);
    for (int i = 0; i < marks; i++) C2D_DrawRectSolid(x - marks * 4 + i * 8 + 2, base - 26, 0.6f, 4, 16, mix(255, 208, 96, 0.25f + 0.75f * glow));
}
// Depth in pixels at full slider: positive = behind the screen.
static void drawTitle(C3D_RenderTarget *target, float slider, int eye, int choice, int tick) {
    static float glow[2] = { 1, 0 };
    float side = slider * (eye == 0 ? -1.0f : 1.0f);
    if (eye == 0) for (int i = 0; i < 2; i++) glow[i] += ((choice == i) - glow[i]) * 0.12f;
    C2D_TargetClear(target, DARK);
    C2D_SceneBegin(target);
    u32 high = C2D_Color32(6, 7, 18, 255), low = C2D_Color32(74, 22, 30, 255);
    C2D_DrawRectangle(0, 0, 0, 400, 200, high, high, low, low);
    unsigned seed = 7;
    for (int i = 0; i < 70; i++) {
        seed = seed * 1103515245u + 12345; int x = seed >> 16 & 511;
        seed = seed * 1103515245u + 12345; int y = (seed >> 16 & 255) * 150 / 256;
        float k = 0.35f + 0.3f * sinf(tick * 0.03f + i);
        C2D_DrawRectSolid(x - 40 + 7 * side, y, 0.1f, 1.5f, 1.5f, C2D_Color32(200, 210, 255, (u8)(255 * k)));
    }
    C2D_DrawCircleSolid(200 + 5.5f * side, 128, 0.2f, 62, C2D_Color32(120, 34, 36, 255));
    C2D_DrawCircleSolid(200 + 5.5f * side, 128, 0.21f, 57, C2D_Color32(168, 58, 44, 255));
    seed = 99;
    for (int x = -20; x < 420; ) {   // ruined skyline
        seed = seed * 1103515245u + 12345; int w = 10 + (seed >> 16 & 15), h = 12 + (seed >> 20 & 31);
        C2D_DrawRectSolid(x + 4 * side, 200 - h, 0.3f, w, h, C2D_Color32(20, 14, 28, 255));
        x += w + (seed >> 26 & 3);
    }
    tower(112 + 2 * side, 206, 62, 118, glow[0], 1);
    tower(288 + 2 * side, 206, 62, 118, glow[1], 2);
    C2D_DrawRectSolid(0, 204, 0.7f, 400, 36, C2D_Color32(10, 8, 16, 255));
    float near = -1.5f * side;
    text(title, 201.5f + near, 25.5f, 0.86f, C2D_Color32(0, 0, 0, 255), 0.5f);
    text(title, 200 + near, 24, 0.86f, C2D_Color32(255, 226, 150, 255), 0.5f);
    text(roms[choice].label, 200, 210, 0.6f, C2D_Color32(235, 235, 245, 255), 0.5f);
}
static void drawBuild(C3D_RenderTarget *target) {   // the build's number, bottom left on the title screen
    bool was = skin; skin = false; C2D_SceneBegin(target);
    text("Build " VERSION, 4, 224, 0.45f, C2D_Color32(150, 146, 156, 255), 0);
    skin = was;
}
#include "title.h"
typedef struct { float x, y, w, h; } Box;
static bool visAny(void);   // vision.inc: without its files the title does not offer them
static const Box cards[2] = { { 10, 14, 146, 150 }, { 164, 14, 146, 150 } }, itemsButton = { 70, 184, 180, 25 };
static const Box saveButton = { 0, 192, 64, 48 }, loadButton = { 64, 192, 64, 48 }, demonButton = { 128, 192, 64, 48 }, optionButton = { 192, 192, 64, 48 }, titleButton = { 256, 192, 64, 48 }, yesButton = { 8, 120, 148, 48 }, noButton = { 164, 120, 148, 48 };
static Box rowBox(int i) { Box b = { 8, 21 * i, 304, 21 }; return b; }
static Box subBox(int i) { int tall = 190 / subCount(); Box b = { 8, 1 + tall * i, 304, tall }; return b; }
static bool hit(Box b, touchPosition t) { return t.px >= b.x && t.px < b.x + b.w && t.py >= b.y && t.py < b.y + b.h; }
// The lower screen during play, the same for both games: cards like the title's, in black and red.
#include "skin.inc"
static void frame(Box b, bool lit) {
    if (skin) { skinFrame(b, lit); return; }
    u32 dark = lit ? C2D_Color32(52, 5, 12, 255) : C2D_Color32(18, 8, 12, 255), black = C2D_Color32(0, 0, 0, 255);
    C2D_DrawRectSolid(b.x, b.y, 0.1f, b.w, b.h, lit ? C2D_Color32(196, 24, 40, 255) : C2D_Color32(92, 34, 42, 255));
    C2D_DrawRectangle(b.x + 2, b.y + 2, 0.2f, b.w - 4, b.h - 4, dark, dark, black, black);
}
static void button(Box b, const char *s, bool lit) {
    frame(b, lit);
    float size = b.w < 70 ? 0.5f : 0.58f;
    text(s, b.x + b.w / 2, b.y + b.h / 2 - size * 15.5f, size, C2D_Color32(240, 240, 240, 255), 0.5f);
}
static const u32 WARM = 0xFF18E2E2;   // yellow, as C2D_Color32 packs it
static void drawHallKeys(void) {   // while the compendium or the skill choice is open
    char s[8]; snprintf(s, sizeof s, "%s/%s", keyName(DO_MAP), keyName(DO_FAST));
    const char *const book[4][2] = { { "D-pad", "Choose" }, { s, "Page" }, { keyName(DO_A), "Call back" }, { keyName(DO_B), "Close" } };
    const char *const shop[4][2] = { { "D-pad", "Choose" }, { s, "Page" }, { keyName(DO_A), "OK" }, { keyName(DO_B), "Back" } };
    const char *const pick[4][2] = { { "D-pad", "Choose" }, { keyName(DO_A), "Keep or drop" }, { keyName(DO_HEAL), "Go to Done" }, { keyName(DO_B), "Cancel fusion" } };
    const char *const look[4][2] = { { "D-pad", "Choose" }, { keyName(DO_B), "Back" } };
    for (int i = 0; i < (!sk.open && hall.special ? 2 : 4); i++) { const char *const *k = !sk.open && hall.special ? look[i] : sk.open ? pick[i] : hall.garage ? shop[i] : book[i]; float y = 40 + 34 * i; say(k[0], 92, y, WARM, 0, true); say(k[1], 148, y, C2D_Color32(232, 232, 232, 255), 0, true); }
}
// During a battle: what the enemies resist, for demons met before.
static GameFoe foes[4]; static int foeKinds;
static void drawFoes(void) {
    // The kinds of attack each game knows, in the order shown
    static const u8 kinds[2][15] = { { 0, 1, 2, 3, 4, 5, 8, 9, 6, 10, 11, 12, 13, 14 }, { 0, 1, 2, 3, 4, 5, 7, 8, 6, 9, 10, 11, 12, 13, 14 } };
    static const char *const labels[2][15] = { { "Sword", "Gun", "Fire", "Ice", "Elec", "Force", "Expel", "Death", "Nerve", "Charm", "Bind", "Bite", "Claw", "Needle" },
        { "Sword", "Gun", "Fire", "Ice", "Elec", "Force", "Expel", "Death", "Nerve", "Charm", "Bind", "Bite", "Fist", "Kick", "Needle" } };
    const u32 grey = C2D_Color32(150, 150, 154, 255), white = C2D_Color32(240, 240, 240, 255), yellow = C2D_Color32(255, 224, 40, 255), red = C2D_Color32(255, 96, 80, 255), dim = C2D_Color32(100, 104, 108, 255), blue = C2D_Color32(130, 180, 255, 255);
    int n = foeKinds > 2 ? 2 : foeKinds;
    for (int i = 0; i < n; i++) {
        Box b = { 0, 96 * i, 320, 96 }; char s[16];
        blackWindow(b);
        say(foes[i].name, 14, b.y + 8, white, 0, true);
        snprintf(s, sizeof s, "Level %d", foes[i].level); say(s, 306, b.y + 11, grey, 1, false);
        if (!foes[i].met) { say("First meeting.", 160, b.y + 38, grey, 0.5f, false); say("You will know its weak points", 160, b.y + 54, grey, 0.5f, false); say("the next time.", 160, b.y + 66, grey, 0.5f, false); continue; }
        for (int k = 0; k < (game ? 15 : 14); k++) {
            float x = 38 + 61 * (k % 5), y = b.y + 25 + 22 * (k / 5); int v = foes[i].takes[kinds[game][k]];
            if (v >= 0 && v != 100) snprintf(s, sizeof s, "%d%%", v); else strcpy(s, v == 100 ? "-" : v == -1 ? "Repel" : "Drain");
            say(labels[game][k], x, y, grey, 0.5f, false);
            say(v == 0 ? "None" : s, x, y + 9, v < 0 ? red : v == 0 ? blue : v > 100 ? yellow : v == 100 ? dim : white, 0.5f, false);
        }
    }
}
static void rowIn(Box b, const char *name, const char *value, bool lit) {
    int y = b.y + (b.h - 21) / 2 + (game ? 4 : 7);
    frame(b, lit); say(name, b.x + 12, y, C2D_Color32(232, 232, 232, 255), 0, true); if (value) say(value, b.x + b.w - 12, y, WARM, 1, true);
}
static void row(int i, const char *name, const char *value, bool lit) { rowIn(rowBox(i), name, value, lit); }
static int debugSwitches;
static void drawOptions(void) {   // touch a row to change it
    for (int n = 0; n < subCount(); n++) {
        int i = subRows[sub][n]; Box b = subBox(n);
        if (i >= TO_SUB) rowIn(b, subNames[i - TO_SUB], ">", subChanged(i - TO_SUB));
        else if (i == TO_SET) rowIn(b, subNames[sub], setNames[sub - 1][picked[sub - 1]], false);
        else if (i == TO_BACK) rowIn(b, "Back", NULL, false);
        else if (i == TO_BUTTONS) rowIn(b, "Buttons", ">", keysChanged()); else if (i == TO_SPEED) rowIn(b, "Show speed", ">", false); else if (i == TO_DEBUG) rowIn(b, "Debug", ">", debugSwitches != 0);
        else if (i == TO_TESTS) rowIn(b, "What to test", ">", testing);
        else rowIn(b, optionNames[i], i == GBA && option[i] && !gbaFile ? "No gba.bin" : (i == FROMIF || i == WILD) && option[i] && !ifFile ? "No if.bin" : i == WILD && option[i] && zombiesOld ? "Old if.bin" : i == WILD && option[i] && !artFile ? "No wild.bin" : i == VISION && option[i] && !visAny() ? "No vision.bin" : optionValues[i >= COMPENDIUM ? 3 : i == SCREEN ? 2 : i > 0][option[i]], optionChanged(i));
    }
}
static void drawButtons(void) {   // touch a row, then press the button it should have
    for (int i = 0; i < ACTIONS; i++) row(i, actionNames[i], waiting == i ? "Press a button" : keyName(i), waiting == i || (waiting < 0 && keyOf[i] != i));
    row(ACTIONS, "Back to normal", NULL, false); row(ACTIONS + 1, "Done", NULL, false);
}
#include "demon_pages.inc"
#include "hall.inc"
#include "skills.inc"
#include "memories.inc"
#ifdef TOOLS
#include "debug_page.inc"
#endif
#include "vision.inc"
#ifdef TOOLS
#include "tests.inc"
#endif

static bool ifHere, gbaHere;   // if.bin and gba.bin are on the card: the title says what a build without them misses
static bool onCard(const char *path) { FILE *f = fopen(path, "rb"); if (f) fclose(f); return f != NULL; }
static void drawMissing(void) {
    if (ifHere && gbaHere) return;
    u32 warm = C2D_Color32(226, 226, 24, 255), pale = C2D_Color32(200, 196, 200, 255); char s[64];
    snprintf(s, sizeof s, "It was installed without %s%s%s", ifHere ? "" : "SMT if...", ifHere || gbaHere ? "" : " and ", gbaHere ? "" : "SMT II (GBA)");
    if (visAny()) { text("Not the full experience: see README", 160, 168, 0.44f, warm, 0.5f); return; }   // the button needs the room
    text("You are missing out on the full experience!", 160, 168, 0.47f, warm, 0.5f);
    text(s, 160, 183, 0.44f, pale, 0.5f); text("See README.md, then run the setup again.", 160, 197, 0.44f, pale, 0.5f);
}
static void drawChooser(int choice, const char *message) {
    static const char *names[2][2] = { { "Shin Megami", "Tensei" }, { "Shin Megami", "Tensei II" } };
    for (int i = 0; i < 2; i++) {
        Box b = cards[i];
        bool on = choice == i, ready = roms[i].state == ROM_OK;
        float mid = b.x + b.w / 2;
        u32 dark = on ? C2D_Color32(52, 5, 12, 255) : C2D_Color32(10, 8, 12, 255), black = C2D_Color32(0, 0, 0, 255);
        C2D_DrawRectSolid(b.x, b.y, 0.1f, b.w, b.h, on ? C2D_Color32(196, 24, 40, 255) : C2D_Color32(62, 34, 40, 255));
        C2D_DrawRectangle(b.x + 2, b.y + 2, 0.2f, b.w - 4, b.h - 4, dark, dark, black, black);
        if (art) {
            if (on) part(ORB, mid - parts[ORB].w + (i ? 1 : 2), b.y + 14, 0.3f, 1, parts[ORB].h, 2);
            part((on ? ONE_ON : ONE) + i, mid - parts[ONE + i].w, b.y + 16, 0.4f, on ? 1 : 0.5f, parts[ONE].h, 2);
        } else text(i ? "II" : "I", mid, b.y + 14, 1.1f, C2D_Color32(230, 230, 230, 255), 0.5f);
        for (int k = 0; k < 2; k++) text(names[i][k], mid, b.y + 62 + 19 * k, 0.62f, on ? C2D_Color32(240, 240, 240, 255) : C2D_Color32(140, 134, 140, 255), 0.5f);
        text(ready ? (roms[i].saved ? "Save found" : "No save yet") : roms[i].state == ROM_WRONG ? "Different version" : i == 0 ? "game1.sfc not found" : "game2.sfc not found",
             mid, b.y + 116, 0.5f, !ready ? C2D_Color32(240, 130, 110, 255) : on ? C2D_Color32(226, 226, 24, 255) : C2D_Color32(120, 118, 40, 255), 0.5f);
    }
    if (!*message) drawMissing();
    text(message, 160, 167, 0.5f, C2D_Color32(240, 150, 120, 255), 0.5f);
    if (visAny()) { Box b = itemsButton; C2D_DrawRectSolid(b.x, b.y, 0.1f, b.w, b.h, C2D_Color32(62, 34, 40, 255)); C2D_DrawRectSolid(b.x + 2, b.y + 2, 0.2f, b.w - 4, b.h - 4, C2D_Color32(10, 8, 12, 255)); }
    if (visAny()) text("X  Visionary Items", 160, 188, 0.52f, C2D_Color32(230, 230, 230, 255), 0.5f);
    text("A or touch: start    SELECT: quit", 160, 217, 0.46f, C2D_Color32(120, 116, 122, 255), 0.5f);
}

// ---- Test mode: with autotest.txt on the SD card, a game starts by itself and plays the script. ----
// Lines are "frame hexbuttons [frames held]", or: "game 2" starts the second game, "after 1" starts it as if game 1 had just ended,
// "plain 1" turns the story changes off, "state 1" loads state.bin (made by the PC tool), "title 1" stays on the title screen ("title 1200" starts it at that frame), "scene 0" keeps the flat dungeons and "scene 2" shows all in 3D, "scare 1" shows the legend first, "speed 1" shows the timings, "quicksave n" and "quickload n" do that at frame n, "fast 1" fast-forwards, "options 0 1 2 3" sets the options.
// With no button lines the player has control. Timings and checksums go to autotest.log.
static struct { int frame, buttons, held; } script[4096];
static unsigned hex4[1]; static int scriptSlider;
static int scriptFlips, scriptKinds, scriptPairs, scriptChain, films[8][2], filmCount;
static int scriptLen, scriptPos, scriptGame, scriptAfter, scriptState, scriptTitle, scriptItems, scriptScare, scriptSpeed, scriptSave, scriptLoad, scriptFast, scriptTour, scriptFreeze, scriptHang, scriptCrash, scriptQuit, stepKey, stepFrom, stepBy, stepOf, stepBase, stepAt;
static unsigned loopTour;
static int scriptIdle;
static int scriptVision = -1, scriptPage, scriptTour, scriptTourEnd;
static struct { int at, x, y; } taps[16]; static int tapCount, tapNow;   // "tap n x y" touches the screen on pass n of the main loop after a game starts
static struct { int at; u32 keys; } presses[32]; static int pressCount;   // "press n x": the 3DS buttons x (hexadecimal) on pass n
static FILE *testLog;
static void loadScript(void) {
    FILE *f = fopen(DIR_ "autotest.txt", "r");
    char line[80];
    if (!f) return;
    while (scriptLen < 4096 && fgets(line, sizeof line, f)) {
        int fr, held = 4; unsigned b;
        if (sscanf(line, "game %d", &fr) == 1) scriptGame = fr == 2;
        else if (sscanf(line, "after %d", &fr) == 1) scriptAfter = fr;
        else if (sscanf(line, "plain %d", &fr) == 1) game_plain = fr;
        else if (sscanf(line, "scene %d", &fr) == 1) scriptScene = fr;
        else if (sscanf(line, "slider %d", &fr) == 1) scriptSlider = fr;   // as if the 3D slider stood at this many percent; the film shows the left eye
        else if (sscanf(line, "film %d %d", &fr, (int *)&b) == 2) { if (filmCount < 8) { films[filmCount][0] = fr; films[filmCount++][1] = b; } }   // keeps every picture of the upper screen between these frames, in film.raw
        else if (sscanf(line, "kinds %d", &fr) == 1) scriptKinds = fr;   // the same record of changes, with the buttons of this file
        else if (sscanf(line, "chain %d", &fr) == 1) scriptChain = fr;   // with pairs: one after the other the states 000.bin and so on from the folder chain
        else if (sscanf(line, "pairs %d", &fr) == 1) scriptPairs = fr;   // keeps each picture that stands still, the game's own and the one on the screen, in pairs.raw
        else if (sscanf(line, "flips %d", &fr) == 1) scriptFlips = fr;   // press buttons at random (the number is the seed) and keep a picture of each change of the sharper picture's kind in flips.raw
        else if (sscanf(line, "tour %d", &fr) == 1) scriptTour = fr;   // loads tour0.bin, tour1.bin... in turn and writes a picture of the upper screen for each to tour.raw
        else if (sscanf(line, "step %x %d %d %d", &hex4[0], &stepFrom, &stepBy, &stepOf) == 4) stepKey = hex4[0];   // on a tour: 20 frames after each state is loaded press this, and stand still n more frames later (from, by, how many different ones)
        else if (sscanf(line, "freeze %d", &fr) == 1) scriptFreeze = fr;   // stand still from this frame on
        else if (sscanf(line, "hang %d", &fr) == 1) scriptHang = fr;   // stop dead at this frame, to test the log
        else if (sscanf(line, "crash %d", &fr) == 1) scriptCrash = fr;   // write a made-up crash at this frame, and go on
        else if (sscanf(line, "quit %d", &fr) == 1) scriptQuit = fr;   // close the app at this frame
        else if (sscanf(line, "logsize %d", &fr) == 1) logMost = fr;
        else if (sscanf(line, "detail %d", &fr) == 1) logDetail = fr;
        else if (sscanf(line, "state %d", &fr) == 1) scriptState = fr;
        else if (sscanf(line, "vision %d %d %d", &scriptVision, &scriptPage, &scriptBook) >= 2) { }   // with title 1: 100 and up: runs through (that - 100) scenes by itself, from the second number on; else scene (0: only the list, with what was really found) and page opened
        else if (sscanf(line, "items %d", &fr) == 1) scriptItems = fr;   // with a state: every Visionary Item is found
        else if (sscanf(line, "idle %d", &fr) == 1) scriptIdle = fr;   // the title may show the opening again
        else if (sscanf(line, "title %d", &fr) == 1) scriptTitle = fr;
        else if (sscanf(line, "scare %d", &fr) == 1) scriptScare = fr;
        else if (sscanf(line, "speed %d", &fr) == 1) scriptSpeed = fr;
        else if (sscanf(line, "quicksave %d", &fr) == 1) scriptSave = fr;
        else if (sscanf(line, "quickload %d", &fr) == 1) scriptLoad = fr;
        else if (sscanf(line, "fast %d", &fr) == 1) scriptFast = fr;
        else if (sscanf(line, "tap %d %d %d", &fr, (int *)&b, &held) == 3) { if (tapCount < 16) { taps[tapCount].at = fr; taps[tapCount].x = b; taps[tapCount++].y = held; } }
        else if (sscanf(line, "press %d %x", &fr, &b) == 2) { if (pressCount < 32) { presses[pressCount].at = fr; presses[pressCount++].keys = b; } }
        else if (sscanf(line, "options %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d", &option[0], &option[1], &option[2], &option[3], &option[4], &option[5], &option[6], &option[7], &option[8], &option[9], &option[10], &option[11], &option[12], &option[13], &option[14], &option[15]) >= 4) { }
        else if (sscanf(line, "%d %x %d", &fr, &b, &held) >= 2) { script[scriptLen].frame = fr; script[scriptLen].buttons = b; script[scriptLen++].held = held; }
    }
    fclose(f);
    testLog = fopen(DIR_ "autotest.log", "w");
}
static void flipLook(void) {   // only in tests
    static FILE *f; static int last = -1, n; static u16 px[256 * 224];
    int now = sh.kind | (sh.kind == 0 || sh.kind == 3 ? 0 : (sh.window > 0) << 2 | sh.icons << 3 | sh.menu << 4 | sh.names << 5 | sh.panel << 6 | (game && sh.box >= 0 && !sh.menu) << 7 | (game && sh.tall > 0) << 8 | (game && sh.left > 0) << 9 | (game && sh.mid > 0) << 10 | (game && sh.right > 0) << 11) | (view.bright[60] & 15) / 8 << 12;
    if (now == last) return;
    last = now; if (!f) f = fopen(DIR_ "flips.raw", "wb");
    for (int i = 0; i < 256 * 224; i++) { px[i] = 0; for (int p = 0; p < PLANES; p++) if (*view.planeUsed >> p & 1) { u16 c = view.planes[p * 65536 + i]; if (c) px[i] = c; } }
    if (f && n < 600) { fwrite(px, 1, sizeof px, f); fflush(f); }
    fprintf(testLog, "K %d frame %d kind %d sig %x split %d scene %d why %d first %d\n", n++, game_frame(), sh.kind, now, game_split(), sc.on, sh.why, sh.first); fflush(testLog);
}
static int chainWait;
static void pairLook(void) {   // only in tests: before the picture is drawn; what is on the screen is from the frames before, so both have to have stood still
    static FILE *f; static u32 last, kept; static int still, n; static u16 px[256 * 224], half[240 * 400];
    bool split = game_split() && !sc.on; u32 sum = 2166136261u + sh.kind; for (int y = 0; y < 224; y++) sum = (sum ^ view.bright[y]) * 16777619u;
    for (int i = 0; i < 256 * 224; i++) {
        int y = i >> 8; u16 v = 0; bool letters = false;
        for (int n2 = 0; n2 < PLANES; n2++) { int p = split && y < 119 && n2 < 2 ? n2 ^ 1 : n2; if (!(*view.planeUsed >> p & 1)) continue; u16 c = view.planes[p * 65536 + i]; if (c) { v = c; letters = p == 3; } }
        px[i] = (v & ~1) | (letters ? 1 : 0); if ((v >> 11 & 31) > 20 && (v >> 6 & 31) > 20 && (v >> 1 & 31) > 20) sum = (sum ^ i) * 16777619u;
    }
    still = sum == last ? still + 1 : 0; last = sum;
    if ((scriptChain ? chainWait != 11 : still != 4) || sum == kept || n >= 700 || (view.bright[60] & 31) != 15 || (view.bright[170] & 31) != 15) return;
    kept = sum; if (!f) f = fopen(DIR_ "pairs.raw", "wb"); if (!f) return;
    const u8 *from = gfxGetFramebuffer(GFX_TOP, GFX_LEFT, NULL, NULL); for (int i = 0; i < 400 * 240; i++) { const u8 *p = from + i * 3; half[i] = (p[0] >> 3) | (p[1] >> 3) << 5 | (p[2] >> 3) << 10; }
    u32 head[2] = { game_frame(), sh.kind | (split ? 16 : 0) }; fwrite(head, 1, 8, f); fwrite(px, 1, sizeof px, f); fwrite(half, 1, sizeof half, f); fflush(f); n++;
}
static void chainLook(void) {
    static int at; char name[64]; if (++chainWait < 14 || at >= scriptChain) return;
    chainWait = 0; snprintf(name, sizeof name, DIR_ "chain/%03d.bin", at++); game_load_state(name); game_redraw(); sceneForget(); sharpForget(); if (at == scriptChain) { fprintf(testLog, "CHAIN done\n"); fflush(testLog); }
}
static int scriptButtons(int frame) {
    if (scriptFlips) { unsigned r = (unsigned)(frame / 14 + 1) * 2654435761u + scriptFlips * 40503u; r ^= r >> 15; r *= 2246822519u; r ^= r >> 13; static const u16 b[16] = { 0x80, 0x80, 0x80, 0x80, 0x80, 0x100, 0x200, 0x400, 0x400, 0x800, 0x800, 0x800, 0x800, 0x8000, 0x8000, 0x40 }; return frame % 14 < 4 ? b[r >> 8 & 15] : 0; }
    while (scriptPos + 1 < scriptLen && script[scriptPos + 1].frame <= frame) scriptPos++;
    return scriptLen && frame >= script[scriptPos].frame && frame < script[scriptPos].frame + script[scriptPos].held ? script[scriptPos].buttons : 0;
}

static u16 *planeMem;
static u8 *image;   // the running game's own copy, which it changes
static bool prepare(void) {
    if (planeMem) return true;
    u16 *mem = linearAlloc(PLANES * 65536 * 2);
    image = malloc(roms[1].size + 0x28000);   // behind game 2: the pictures of if.bin and wild.bin
    bool ok = mem && image;
    for (int p = 0; ok && p < PLANES; p++) ok = C3D_TexInit(&planeTex[p], 256, 256, GPU_RGBA5551);
    if (ok) planeMem = mem;
    return ok;
}
// The demons only the GBA versions had (tools/gba makes the file from the owner's cartridge copies): they go into free places
// of SMT II's image, whether the option is on or not, so that one who has joined stays himself.
// A file may hold such a list for each game, one after the other; part says which of them is wanted.
static bool addPieces(const char *path, const int (*room)[2], int rooms, int part, bool use) {
    if (use && !addPieces(path, room, rooms, part, false)) return false;   // the whole file is looked through before any of it is used
    char name[4]; int head[2]; bool whole = false;
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    if (fread(name, 1, 4, f) == 4 && memcmp(name, "TWG1", 4) == 0) while (fread(head, 4, 1, f) == 1) {
        bool fits = false;
        if (head[0] < 0) { if (part-- == 0) { whole = true; break; } if (fread(name, 1, 4, f) != 4 || memcmp(name, "TWG1", 4) != 0) break; continue; }
        if (fread(head + 1, 4, 1, f) != 1) break;
        if (part > 0) { if (head[1] <= 0 || fseek(f, head[1], SEEK_CUR)) break; continue; }
        for (int i = 0; i < rooms; i++) fits |= head[0] >= room[i][0] && head[1] > 0 && head[1] <= room[i][1] - head[0];
        if (!fits || (use ? fread(image + head[0], 1, head[1], f) != (size_t)head[1] : fseek(f, head[1], SEEK_CUR) != 0)) break;
    }
    fclose(f);
    return whole;
}
static void addGba(void) {   // and those of SMT if... (tools/smtif)
    static const int room[3][2] = { { 0x37AF5, 0x37E20 }, { 0xCFBF2, 0xCFE32 }, { 0x260000, 0x278000 } };
    static const int ifRoom[5][2] = { { 0x37E20, 0x37F6E }, { 0x7F960, 0x80000 }, { 0xCFE32, 0xD0000 }, { 0x278000, 0x279000 }, { 0x280000, 0x298000 } };
    static const int oneRoom[4][2] = { { 0x37820, 0x37928 }, { 0x1F2000, 0x1F3000 }, { 0x1F8200, 0x1F8A00 }, { 0x200000, 0x21B000 } };   // in game 1; the last is behind its end
    gbaFile = addPieces(DIR_ "gba.bin", room, 3, 0, game == 1);
    if (!gbaFile && game == 1) memcpy(image, roms[1].data, roms[1].size);   // damaged: as if it were not there
    ifFile = game == 1 ? addPieces(DIR_ "if.bin", ifRoom, 5, 0, true) : addPieces(DIR_ "if.bin", oneRoom, 4, 1, true);
    zombiesOld = game == 0 && !(ifFile && image[0x1F2010 + (0x15E - 0x147) * 32] == 1);   // the school zombies came with a later if.bin
    if (!ifFile) memset(image + (game == 1 ? 0x278000 : 0x1F2000), 0, 0x1000);
    static const int artRoom[1][2] = { { 0x298000, 0x2A8000 } }, artOne[1][2] = { { 0x21B000, 0x22B000 } };
    artFile = game == 1 ? addPieces(DIR_ "wild.bin", artRoom, 1, 0, true) : addPieces(DIR_ "wild.bin", artOne, 1, 1, true);
}
static void startGame(int which, bool after) {
    game = which; soundRuns = false; logPart(AT_LOAD);
    logLine("game %d starts%s", which + 1, after ? " after the other's ending" : "");
    memcpy(image, roms[game].data, roms[game].size);
    addGba();
    memset(planeMem, 0, PLANES * 65536 * 2);
    game_start(image, roms[game].size, planeMem, &view, roms[0].data, after); game_wild_art(artFile);
    soundTail = 0;
    readSave();
    readBeside("book", lastBook, game_book(), sizeof lastBook); readBeside("mem", lastMem, game_memory_slots(), sizeof lastMem);
    if (testLog) game_check_every = 100;
    useOptions(); sceneForget(); sharpForget();   // the core starts empty: without this the walls stayed black after coming back to the same place
    loadSkin(); memForget(); memset(&hall, 0, sizeof hall); memset(&sk, 0, sizeof sk); dp.tab = FUSE; dp.top = 0; dp.race = dp.demon = -1;
    logPlaying = true; logLine("game %d ready, gba.bin %s, if.bin %s, wild.bin %s", which + 1, gbaFile ? "ok" : "missing or damaged", !ifFile ? "missing or damaged" : zombiesOld ? "OLD, without the school zombies" : "ok", artFile ? "ok" : "missing or damaged"); logOptions(); logMemory("in the game"); clockAsk();
}
static void keepSave(bool *failed) {
    if (testing) { *failed = false; logLine("test: nothing is saved"); return; }
    int was = logPart(AT_SAVE); logLine("saving");
    bool ok = memcmp(lastSave, view.save, SAVE_SIZE) == 0 || writeSave();   // what failed before still differs, so it is tried again
    ok = writeBeside("book", "booktmp", lastBook, game_book(), sizeof lastBook) && ok;
    ok = writeBeside("mem", "memtmp", lastMem, game_memory_slots(), sizeof lastMem) && ok;
    *failed = !ok;
    logLine(*failed ? "saving FAILED" : "saved"); logNow(); logPart(was);
}
static void findSaves(void) {
    int was = game; mendFiles();
    for (game = 0; game < 2; game++) {
        roms[game].saved = fileSize(savePath("sav")) >= SAVE_SIZE;
    }
    game = was;
}

int main(void) {
    static const char *names[] = { "3DS", "3DS XL", "New 3DS", "2DS", "New 3DS XL", "New 2DS XL" };
    logOpen();
    osSetSpeedupEnable(true);   // no effect on original models
    gfxInitDefault();
    cfguInit();
    u8 model = 0;
    bool known = R_SUCCEEDED(CFGU_GetSystemModel(&model)) && model < 6;
    bool stereo = known && model != CFG_MODEL_2DS && model != CFG_MODEL_N2DSXL;
    gfxSet3D(stereo);
    logDevice(known ? names[model] : "unknown model", stereo); logMemory("at the start"); clockAsk();
    bool drawing = C3D_Init(C3D_DEFAULT_CMDBUF_SIZE) && C2D_Init(4096);
    if (!drawing) { logFail("graphics: FAILED to start, the app cannot go on"); svcSleepThread(1000000000); svcBreak(USERBREAK_PANIC); }
    C2D_Prepare(); sceneInit(); sharpInit();
    C3D_RenderTarget *eyes[2] = { C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT), C2D_CreateScreenTarget(GFX_TOP, GFX_RIGHT) };
    if (C3D_TexInitVRAM(&bigTex, 512, 512, GPU_RGB8)) { C3D_TexSetFilter(&bigTex, GPU_LINEAR, GPU_LINEAR); big = C3D_RenderTargetCreateFromTex(&bigTex, GPU_TEXFACE_2D, 0, -1); }
    C3D_RenderTarget *lower = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    { bool ok = eyes[0] && eyes[1] && lower; if (ok) logLine("graphics: ok"); else logFail("graphics: a screen is missing (%d %d %d)", eyes[0] != NULL, eyes[1] != NULL, lower != NULL); }
    if (!sc.ready) logFail("3D dungeons: FAILED, not enough memory or no shader"); else logLine("3D dungeons: ok%s", sc.bend ? "" : ", but no room for the waves");
    if (!big || !table || !crisp[0].up || !crisp[1].up) logFail("sharper picture: FAILED (%d %d %d %d)", big != NULL, table != NULL, crisp[0].up != NULL, crisp[1].up != NULL); else logLine("sharper picture: ok");
    textBuf = C2D_TextBufNew(2048);
    font = C2D_FontLoadSystem(CFG_REGION_USA);
    if (C2D_FontGlyphIndexFromCodePoint(font, 0x16B) == C2D_FontGlyphIndexFromCodePoint(font, 0xFFFF)) title = "Kyuyaku Shin Megami Tensei";
    for (u32 i = 0; i < 256; i++) {
        u32 c = i;
        for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & -(c & 1));
        crcTable[i] = c;
    }
    for (int i = -1; i < 2; i++) {   // reading takes a few seconds: both screens stay black
        if (i >= 0) { logPart(AT_LOAD); roms[i].data = loadRom(&roms[i]); continue; }
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        for (int e = 0; e < 2; e++) C2D_TargetClear(eyes[e], C2D_Color32(0, 0, 0, 255));
        C2D_TargetClear(lower, C2D_Color32(0, 0, 0, 255));
        C3D_FrameEnd(0);
    }
    audioInit();
    findSaves();
    loadArt();
    if (art) logLine("title.bin: ok"); else logFail("title.bin: missing or damaged, plain title screen");
    if (art) loadSong();
    if (art && audioOn) { if (song) logLine("title.snd: ok"); else logFail("title.snd: missing or damaged, silent title"); }
    { FILE *f = fopen(DIR_ "demons.bin", "rb"); if (f) { fclose(f); logLine("demons.bin: ok"); } else logFail("demons.bin: MISSING, no portraits"); }
    visLoad(); readOptions(); testsHere = onCard(DIR_ "tests.bin"); ifHere = onCard(DIR_ "if.bin"); gbaHere = onCard(DIR_ "gba.bin");
    loadScript();
    logOptions(); logMemory("on the title screen"); logLine("title screen, saves: %d %d", roms[0].saved, roms[1].saved); logNow();
    int lastCheck = 0, since = 0;   // since: frames since the title screen opened
    int choice = roms[0].state != ROM_OK && roms[1].state == ROM_OK, stop = 0, tick = 0, quiet = 0, skipped = 0, shown = 0;
    bool playing = false, saveFailed = false, details = scriptSpeed != 0, redraw = true;
    enum { ASK_TITLE = 1, ASK_LOAD } asking = 0;
    const char *message = "";
    enum { SHUT = 45, IDLE = 30 * 60 }; int leaving = 0, replay = 0, idle = 0, shade = 0;   // leaving a game, showing the opening again: pictures since the fade began. idle: pictures without a button on the title. shade: how dark it is, SHUT is black
    double owed = 0, work = 0, plain = 0;
    int plains = 0;
    int passes = 0;
    int fast = 0, page = 0, noteLeft = 0;   // fast: pictures R has been held. page: 1 = options, 2 = demons, 3 = buttons, 4 = debug
    u32 mute = 0;
    double pictureCost = 12, plainCost = 9;   // milliseconds, averaged
    const char *note = "";
    u64 last = svcGetSystemTick();
    if (testLog) choice = scriptGame;
    if (scriptTitle > 1) since = scriptTitle;
    since--;   // the first picture is the first frame
    // Decided once per start. Tests only see it when they ask.
    hidScanInput();
    bool both = (hidKeysHeld() & (KEY_L | KEY_R)) == (KEY_L | KEY_R);
    int scare = art && (testLog ? scriptScare : both || svcGetSystemTick() / 977 % ODDS == 0) ? 1 : 0;
    while (aptMainLoop()) {
#ifdef TOOLS
        if (testing && !playing) testEnd();
#endif
        logBeat(stereo ? osGet3DSliderState() : 0, soundQueued()); logPlaying = playing; logPart(AT_INPUT);
        { static int clockWait; if (!clockFast && clockTries < 6 && ++clockWait >= 60) { clockWait = 0; clockAsk(); } }   // once a second until the fast speed is on
        hidScanInput(); mainKeys = hidKeysHeld();
        if (scriptQuit && playing && game_frame() >= scriptQuit) break;
        if (scriptTour && playing && !stop) {
            static int at = -1, wait; static FILE *f; char name[64];
            if (++wait >= (stepKey ? 80 : 30) || at < 0) {
                if (at >= 0 && f) { u8 *copy = malloc(288000); if (copy) { memcpy(copy, gfxGetFramebuffer(GFX_TOP, GFX_LEFT, NULL, NULL), 288000); fwrite(copy, 1, 288000, f); fflush(f); free(copy); } } else f = fopen(DIR_ "tour.raw", "wb");
                wait = 0; if (++at >= scriptTour) { fclose(f); scriptTour = 0; fprintf(testLog, "TOUR done\n"); fflush(testLog); }
                else { snprintf(name, sizeof name, DIR_ "tour%d.bin", at); game_load_state(name); game_redraw(); sceneForget(); sharpForget(); stepBase = game_frame() + 20; stepAt = stepKey ? stepBase + stepFrom + stepBy * (at % stepOf) : 0; }
            }
        }
        u32 down = hidKeysDown(), held = hidKeysHeld();
        touchPosition touch = { 0, 0 };
        if (down & KEY_TOUCH) hidTouchRead(&touch);
        if (logDetail && down) logLine("pressed %lx%s", down, down & KEY_TOUCH ? ", touch" : "");
        if (logDetail && (down & KEY_TOUCH)) logLine("touched %d %d", touch.px, touch.py);
        if (playing || vi.open) for (int i = 0; i < pressCount; i++) { if (presses[i].at == passes) down |= presses[i].keys; if (passes >= presses[i].at && passes < presses[i].at + 4) held |= presses[i].keys; }
        if (playing || vi.open) passes++;
        if ((playing || (scriptTitle && since >= READY)) && tapCount) { tapNow++; for (int i = 0; i < tapCount; i++) if (taps[i].at == tapNow) { down |= KEY_TOUCH; touch.px = taps[i].x; touch.py = taps[i].y; fprintf(testLog, "tap %d %d at frame %d\n", touch.px, touch.py, game_frame()); } }
        if (asking) mute = held; else mute &= held;   // the button that answers a question must not reach the game
        held &= ~mute;
        if (playing) {   // from here on the buttons are what they stand for
            if (waiting >= 0 && (down & ~KEY_TOUCH)) { giveKey(waiting, down); writeOptions(); waiting = -1; mute = held | hidKeysHeld(); held = down = 0; redraw = true; }   // any other button leaves it as it was
            down = virt(down); held = waiting >= 0 ? 0 : virt(held);
        }
        if (leaving) {   // the game goes on by itself while picture and sound fade
            down = held = 0;
            if (!playing) leaving = 0;
            else if (++leaving > SHUT || stop) { leaving = 0; keepSave(&saveFailed); playing = false; idle = 0; since = READY + 1000; songAt = -1; findSaves(); message = saveFailed ? "The save file could not be written!" : ""; logLine("back to the title screen"); }
        }
        if (playing || vi.open || scare || held || down) { idle = 0; replay = 0; }
        else if (art && since >= READY && !*message && (!testLog || scriptIdle) && (songAt < 0 || songAt >= songBlocks * 512) && ++idle >= IDLE && ++replay > SHUT) { idle = replay = 0; since = -1; songAt = -1; redraw = true; logLine("the opening again"); }
        { int want = leaving ? leaving : replay ? replay : shade > 0 ? shade - 1 : 0; if (want != shade) { shade = want; redraw = true; if (audioOn) ndspSetMasterVol(1.0f - (float)shade / SHUT); } }
        if (scare) {   // nothing but SELECT and HOME gets out of it; then the opening starts as if nothing had happened
            if (down & KEY_SELECT) break;
            songFrame(scare - 1, songBlocks, scareBlocks);
            if (++scare > SCARE) { scare = 0; songAt = -1; redraw = true; }
        } else if (vi.open) {
            if (down & KEY_SELECT) break;
            if (scriptTour) {   // every page of the scenes, one after the other
                if (vi.open == 2) down = loopTour++ % 3 ? 0 : KEY_A;
                else if (scriptTour > scriptTourEnd || scriptTour > visCount) { logLine("tour done"); scriptTour = 0; }
                else { vi.at = scriptTour++ - 1; visFound = ~0ull; visScene(vi.at); }
            }
            int was = vi.open; visKeys(down, hidKeysDownRepeat() | down); if (was != vi.open || down) redraw = true;
        } else if (!playing) {
            if (scriptVision >= 0 && since >= READY && visHave()) { visOpen(); if (scriptVision >= 100) { scriptTour = scriptPage; scriptTourEnd = scriptPage + scriptVision - 101; } else if (scriptVision) { visFound = ~0ull; vi.at = scriptVision - 1; visScene(vi.at); if (scriptPage) visPageOpen(scriptPage - 1); } scriptVision = -1; redraw = true; }
            else if (visAny() && (!art || since >= READY) && ((down & KEY_X) || ((down & KEY_TOUCH) && hit(itemsButton, touch)))) {   // open to everyone; the switch in Options is about finding them
                if (visHave()) visOpen(); else { message = visAny() ? "Put the games' ROMs on the SD card first." : "Copy vision.bin and vision2.bin to the card first."; logLine("visionary items: no scenes on the card"); }
                down = 0; redraw = true;
            }
            bool go = (down & (KEY_A | KEY_START)) || (testLog && !scriptTitle);
            if (down & KEY_SELECT) break;
            if (++since == READY - 40) redraw = true;   // the cards appear along with the title
            if (art && since < READY && (down & (KEY_A | KEY_B | KEY_START | KEY_TOUCH | KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT))) { since = since < BOOT ? BOOT : READY; songAt = -1; down = 0; go = false; redraw = true; }   // any button skips the logo, then the rest
            if (art && !go) songFrame(since - BOOT, 0, songBlocks);
            if (testLog && songBlocks && songAt == songBlocks * 512) { fprintf(testLog, "SONG sum %08lx dry %d picture %d\n", songSum, songDry, since); fflush(testLog); songAt++; }
            if (down & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT)) { choice ^= 1; message = ""; }
            for (int i = 0; i < 2; i++) if ((down & KEY_TOUCH) && hit(cards[i], touch)) { go = choice == i; choice = i; message = ""; }   // first touch chooses, second starts
            if (down) redraw = true;
            if (go) {
                if (roms[choice].state != ROM_OK) { logLine("game %d chosen, but its file is not usable", choice + 1); } 
                if (roms[choice].state != ROM_OK) message = "Put this game's ROM on the SD card first.";
                else if (!prepare()) { message = "Not enough memory to start."; logFail("not enough memory to start the game"); logMemory("then"); }
                else {
                    startGame(choice, scriptAfter);
                    if (scriptState) fprintf(testLog, "state: %d variables loaded\n", game_load_state(DIR_ "state.bin"));
                    if (scriptItems) game_vision_all();
                    playing = true; stop = 0; saveFailed = false; asking = false; page = 0; fast = 0; quiet = 0; last = svcGetSystemTick(); owed = 1;
                }
                redraw = true;
            }
        } else if (asking || stop) {
            bool yes = !stop && ((down & KEY_A) || ((down & KEY_TOUCH) && hit(yesButton, touch)));
            if (yes && asking == ASK_LOAD) { asking = 0; note = quickLoad() ? "Loaded" : "Could not load"; noteLeft = 120; if (*note == 'L') logLine("quick load: Loaded"); else logFail("quick load: FAILED"); }
            else if (yes) { asking = 0; leaving = 1; }
            else if (stop && (down & KEY_TOUCH) && hit(titleButton, touch)) {
                keepSave(&saveFailed);
                playing = false; since = READY + 1000; songAt = -1; findSaves(); message = saveFailed ? "The save file could not be written!" : ""; logLine("back to the title screen");
            } else if (!stop && ((down & KEY_B) || ((down & KEY_TOUCH) && hit(noButton, touch)))) asking = 0;
            if (down) redraw = true;
            last = svcGetSystemTick(); owed = 1; soundRuns = false;
        } else {
            u64 now = svcGetSystemTick();
            owed += (now - last) / (CPU_TICKS_PER_MSEC * 1000.0) * 59.83;
            last = now;
            if (owed > 5) { countLost += (u32)(owed - 5); owed = 5; }   // after a long pause, continue instead of racing to catch up
            if (game == 1 && game_frame() < 200) owed += 2;   // game 2 needs three dark, silent seconds to load its sound: hurry
            int run = owed < 1.5 ? 1 : (int)(owed + 0.5);
            // Skipping keeps itself going, because two frames take two refreshes. So where one frame fits into one refresh the game may stay
            // one frame behind, still with every picture; when it falls back further, one longer pass makes up for it. No frame is given up.
            static double around = 3; static u64 aroundAt; u64 rest = partSum[AT_LOOK] + partSum[AT_SCENE] + partSum[AT_DRAW] + partSum[AT_LOWER] + partSum[AT_SEND];   // the work beside the game
            double beside = (rest - aroundAt) / CPU_TICKS_PER_MSEC; aroundAt = rest; if (beside < 20) around += (beside - around) * 0.05;
            static int longAgo; longAgo++; bool due = longAgo > 60 || owed >= 3.5;   // far behind there is no waiting: the passes until then would show half the pictures
            if (pictureCost + around < 16.0) {   // a refresh is 16.7
                double extra = pictureCost + around;   // three frames in two refreshes gain one; where they do not fit, four in three do, but that shows, so once a second at most
                if (owed >= 1.5 && extra + plainCost < 15.5) run = 2;   // two frames fit into one refresh: the cheapest way to catch up, one picture
                else if (owed < 2.5) run = 1;
                else if (extra + 2 * plainCost < 32.6) run = run > 3 && extra + 3 * plainCost < 32.6 ? 4 : 3;
                else if (extra + 3 * plainCost < 49 && due) { run = 4; longAgo = 0; }
                else if (extra + 4 * plainCost < 65.5 && due) { run = 5; longAgo = 0; }   // five in four
                else run = owed < 3.5 ? 1 : 2;   // two in two would gain nothing and last for ever at half the pictures: stay behind until a longer pass is due
            } else {   // the same where one frame with its picture is too long for a refresh: two or three may fit into as many, but four would go on taking four
                int least = 2; while (least < 4 && pictureCost + around + (least - 1) * plainCost > 16.7 * least - 1.2) least++;
                if (run > least && owed < least + 2.5) run = least;
            }
            // Fast-forward: as many frames without a picture as fit into two refreshes, so slow consoles gain less than fast ones.
            fast = (held & KEY_R) || (testLog && scriptFast) ? fast + 1 : 0;   // a short press still does what it does in the game
            if (fast > 15) { run = 1 + (int)((31.0 - pictureCost) / plainCost); run = run < 2 ? 2 : run > 8 ? 8 : run; owed = run; }
            if (scriptFreeze && game_frame() >= scriptFreeze) run = 0;
            if (stepAt) { int left = stepAt - game_frame(); if (run > left) run = left < 0 ? 0 : left; }
            for (int i = 0; i < run && !stop; i++) {
                logPart(AT_GAME); u64 t0 = svcGetSystemTick(); countFrames++;
                if (scriptHang && game_frame() >= scriptHang) for (volatile int k = 0;; k++) { }
                if (scriptCrash && game_frame() >= scriptCrash) { scriptCrash = 0; ERRF_ExceptionInfo e = { .type = ERRF_EXCEPTION_DATA_ABORT, .far = 0x1234 }; CpuRegisters g = { .sp = (u32)__builtin_frame_address(0) - 2048, .pc = (u32)logCrash }; crashTest = true; logCrash(&e, &g); crashDone = crashReady = crashTest = false; }
                stop = game_run_frame(leaving || hall.open || sk.open ? 0 : stepAt ? (game_frame() >= stepBase && game_frame() < stepBase + 4 ? stepKey : 0) : testLog && (scriptLen || scriptFlips) ? scriptButtons(game_frame()) : snesButtons(held), i + 1 < run);
                double ms = (svcGetSystemTick() - t0) / CPU_TICKS_PER_MSEC;
                if (i + 1 < run) { plain += ms; plains++; } else work += ms;
                if (i + 1 < run) plainCost += (ms - plainCost) * 0.05; else pictureCost += (ms - pictureCost) * (ms < pictureCost ? 0.2 : 0.05);   // a heavy scene is over at once
                if (testLog && game_check_frame != lastCheck) {
                    lastCheck = game_check_frame;
                    fprintf(testLog, "F%d w%llx v%llx fallback %d stop %d\n", lastCheck, game_check_work, game_check_video, game_fallbacks(), stop);
                    fflush(testLog);
                }
                logPart(AT_SOUND); audioPush(); logPart(AT_INPUT);
                if (stop) { redraw = true; logFail("THE GAME STOPPED: code %X at %06X, interpreted %d", stop, game_pc(), game_fallbacks()); logMemory("then"); }
                if (game_night() && !leaving) { logLine("good night: to the title screen"); leaving = 1; }
                if (game_over()) {   // game 1 leads into game 2, and game 2 back to the title screen
                    logLine("game %d has ended", game + 1);
                    if (testLog) { fprintf(testLog, "END of game %d at frame %d\n", game + 1, game_frame()); fflush(testLog); }
                    keepSave(&saveFailed);
                    quiet = 0; redraw = true; scriptAfter = 0; scriptLen = 0;
                    if (game == 0 && roms[1].state == ROM_OK) { startGame(1, true); last = svcGetSystemTick(); owed = 1; }
                    else {
                        playing = false; since = OPENED; songAt = -1; findSaves(); choice = 1; scriptTitle = 1;
                        message = game == 0 ? "The story goes on in Shin Megami Tensei II." : "";
                    }
                    break;
                }
            }
            owed -= run;
            if (owed < -1) owed = -1;
            skipped += run - 1;
            shown++; countPictures++;
            if (playing) {
                // Save shortly after the game finishes writing.
                if (*view.saveDirty) { *view.saveDirty = 0; quiet = 60; }
                else if (quiet > 0 && --quiet == 0) keepSave(&saveFailed);
                bool save = scriptSave && game_frame() >= scriptSave, load = scriptLoad && game_frame() >= scriptLoad;
                if (testing && (down & KEY_TOUCH) && (hit(saveButton, touch) || hit(loadButton, touch))) { note = "Not during a test"; noteLeft = 120; down &= ~KEY_TOUCH; redraw = true; }
                if (save || ((down & KEY_TOUCH) && hit(saveButton, touch))) {
                    logPart(AT_SAVE); note = quickSave() ? "Saved" : "Could not save"; noteLeft = 120; redraw = true; scriptSave = 0; if (*note == 'S') logLine("quick save: %s", note); else logFail("quick save: FAILED (errno %d)", errno); logNow(); logPart(AT_INPUT);
                    if (testLog) fprintf(testLog, "quicksave at %d: %s\n", game_frame(), note);
                    last = svcGetSystemTick(); owed = 1;
                }
                if (load) {
                    int was = game_frame(); scriptLoad = 0; scriptPos = 0; note = quickLoad() ? "Loaded" : "Could not load"; noteLeft = 120; redraw = true;
                    fprintf(testLog, "quickload at %d: %s, now at %d\n", was, note, game_frame());
                    last = svcGetSystemTick(); owed = 1;
                }
                if ((down & KEY_TOUCH) && hit(loadButton, touch)) { if (quickExists()) asking = ASK_LOAD; else { note = "Nothing saved"; noteLeft = 120; } redraw = true; }
                if (down & KEY_TOUCH) waiting = -1;
                if ((down & KEY_TOUCH) && hit(optionButton, touch)) { page = page != 1 && page < 3; sub = 0; redraw = true; }
                if ((down & KEY_TOUCH) && hit(demonButton, touch)) { page = page == 2 ? 0 : 2; details = false; if (page) { pairStart(); collect(); } redraw = true; }
                else if (page == 2 && (down & KEY_TOUCH) && touch.py < 192) {
                    touchDemons(touch); redraw = true;
                }
                if (page == 2 && stop == 0) {   // work out more pairs in the time that is left, and show them now and then
                    static bool more; static int since2;
                    if (pairStart()) { collect(); redraw = true; }
                    if (pairWork(svcGetSystemTick() + (u64)(CPU_TICKS_PER_MSEC * (dp.tab == MAKE && dp.demon >= 0 ? 10 : 3)))) more = true;
                    if (more && ++since2 >= 30) { since2 = 0; more = false; if (dp.tab == MAKE && dp.demon >= 0) { collect(); redraw = true; } }
                }
                if ((down & KEY_TOUCH) && hit(titleButton, touch)) { asking = ASK_TITLE; redraw = true; }
                for (int i = 0; page == 3 && (down & KEY_TOUCH) && i <= ACTIONS + 1; i++) if (hit(rowBox(i), touch)) {
                    if (i < ACTIONS) waiting = i; else if (i == ACTIONS) { for (int k = 0; k < ACTIONS; k++) keyOf[k] = k; writeOptions(); } else page = 1;
                    redraw = true; down = 0;
                }
#ifdef TOOLS
                { const char *late = debugTick(); if (late) { note = late; noteLeft = 120; redraw = true; } }
                if (page == 4 && (down & KEY_TOUCH) && touch.py < 192) {
                    bool shut = touchDebug(touch); if (debugNote) { note = debugNote; noteLeft = 90; }
                    if (shut) page = 0; else if (dbg.at < 0) { page = 1; sub = 0; }
                    down &= ~KEY_TOUCH; redraw = true;
                }
                if (page == 5 && (down & KEY_TOUCH) && touch.py < 192) {
                    if (!testing && quiet > 0) { quiet = 0; keepSave(&saveFailed); }   // a save the game has just made is written before a jump
                    bool shut = touchTests(touch); if (testNote) { note = testNote; noteLeft = 120; }
                    if (shut) { page = 0; quiet = 0; *view.saveDirty = 0; mute = hidKeysHeld(); last = svcGetSystemTick(); owed = 1; soundRuns = false; } else if (tst.at == -2) { tst.at = -1; page = 1; sub = 0; }
                    down &= ~KEY_TOUCH; redraw = true;
                }
#endif
                if (page == 1 && (down & KEY_TOUCH)) for (int n = 0; n < subCount(); n++) if (hit(subBox(n), touch)) {
                    int i = subRows[sub][n];
                    if (i >= TO_SUB) sub = i - TO_SUB; else if (i == TO_BACK) sub = 0; else if (i == TO_SET) { setPick(sub - 1, (picked[sub - 1] + 1) % (setCustom[sub - 1] + 1)); useOptions(); writeOptions(); } else if (i == TO_BUTTONS) page = 3; else if (i == TO_SPEED) { details = true; page = 0; } 
#ifdef TOOLS
                    else if (i == TO_DEBUG) { page = 4; debugOpen(D_MAIN); } else if (i == TO_TESTS) { page = 5; tst.at = -1; }
#endif
                    else { option[i] = (option[i] + 1) % choices(i); if (sub > 0 && sub <= SETS) picked[sub - 1] = setCustom[sub - 1]; useOptions(); writeOptions(); }
                    down = 0; redraw = true; break;
                }
                if (!page && !details && !foeKinds && !hall.open && !sk.open && option[MEMORIES] && (down & KEY_TOUCH) && touch.py < 192) { touchMemories(touch); redraw = true; down &= ~KEY_TOUCH; }
                if (details && (down & KEY_TOUCH) && touch.py < 192) { details = false; redraw = true; }
                if (tick % 8 == 0 && memLook() && option[MEMORIES]) redraw = true;
                { int late = game_late_news(); if (late) { note = late == 1 ? "Bag full: item kept" : "Kept item received"; noteLeft = 180; redraw = true; logLine("bag: %s", late == 1 ? "full, an item waits" : "a waiting item went in"); } }
                if (noteLeft > 0 && --noteLeft == 0) redraw = true;
                visNotice();
                if (game_hall() && !hall.open) { hallOpen(); page = 0; details = false; waiting = -1; mute = hidKeysHeld(); redraw = true; }
                else if (game_skill_ask() && !sk.open) { skillsOpen(); page = 0; details = false; waiting = -1; mute = hidKeysHeld(); redraw = true; }
                else if (sk.open) { skillsKeys(down, virt(hidKeysDownRepeat()) | down); if (!sk.open) { mute = hidKeysHeld(); redraw = true; } }
                else if (hall.open) { hallKeys(down, virt(hidKeysDownRepeat()) | down); if (!hall.open) { mute = hidKeysHeld(); redraw = true; } }
                { GameFoe now[4]; memset(now, 0, sizeof now); int n = game_foes(now); if (n != foeKinds || memcmp(now, foes, sizeof now) != 0) { memcpy(foes, now, sizeof now); foeKinds = n; redraw = true; } }
            }
        }
        if (sceneAgain) { sceneAgain = false; sceneForget(); sharpForget(); }
        static int wasScene, wasFoes, wasPage;
        if (playing) { static int sceneAt; int now = game_frame(), went = now - sceneAt; sceneAt = now; logPart(AT_SCENE); sceneMove(went < 0 || went > 30 ? 30 : went); logPart(AT_INPUT); } else sc.on = false;
        if (playing && sc.on != wasScene) { wasScene = sc.on; logLine("3D dungeon %s", sc.on ? "on" : "off"); }
        if (playing && foeKinds != wasFoes) { wasFoes = foeKinds; logLine("kinds of enemies: %d", foeKinds); }
        { int now = !playing ? 0 : hall.open ? 1 : sk.open ? 2 : page + 3; if (now != wasPage) logLine("lower screen: %s", (const char *const[]){ "title", "compendium or garage", "skill choice", "play", "options", "demons", "buttons", "debug", "what to test" }[now]); wasPage = now; }
        float slider = scriptSlider ? scriptSlider / 100.0f : stereo ? osGet3DSliderState() : 0.0f;
        { static bool was; if ((slider > 0) != was) { was = slider > 0; logLine("3D slider %s", was ? "on" : "off"); } }
        logPart(AT_WAIT);
        bool report = tick++ % 30 == 0;
        if (details && playing && report) redraw = true;
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        for (int i = 0; i < filmCount; i++) if (playing || vi.open || scriptIdle) {
            static int turn; int at = playing && !scriptIdle ? game_frame() : ++turn; static FILE *f; static u16 half[240 * 400]; if (at < films[i][0] || at > films[i][1]) continue;
            if (!f) f = fopen(DIR_ "film.raw", "wb");
            if (testLog && playing) { fprintf(testLog, "B %d:", at); for (int y = 0; y < 224; y++) if (y == 0 || view.bright[y] != view.bright[y - 1]) fprintf(testLog, " %d=%d", y, view.bright[y]); fprintf(testLog, " at20: %04x %04x %04x used %x\n", sharpAt(20, 117), sharpAt(20, 119), sharpAt(20, 125), *view.planeUsed); }
            const u8 *from = gfxGetFramebuffer(GFX_TOP, GFX_LEFT, NULL, NULL); for (int x = 0; x < 400; x++) for (int y = 0; y < 240; y++) { const u8 *p = from + (x * 240 + y) * 3; half[x * 240 + y] = (p[0] >> 3) | (p[1] >> 3) << 5 | (p[2] >> 3) << 10; }
            if (f) { u32 n = at; fwrite(&n, 4, 1, f); fwrite(half, 1, sizeof half, f); }
            break;
        }
        C2D_TextBufClear(textBuf); logPart(AT_DRAW);
        if (scare) {
            for (int e = 0; e < (slider > 0.0f ? 2 : 1); e++) drawScare(eyes[e], slider * (e == 0 ? -1.0f : 1.0f), scare, 10, FLOOD);
            drawScare(lower, 0, scare, 8, FULL);
            redraw = false;
        } else if (playing) {
            if (sk.open) { for (int e = 0; e < (slider > 0.0f ? 2 : 1); e++) drawSkills(eyes[e]); }
            else if (hall.open) { for (int e = 0; e < (slider > 0.0f ? 2 : 1); e++) drawHall(eyes[e]); }
            else {
            logPart(AT_LOOK); bool stay = sharpLook(); if (scriptFlips || scriptKinds) flipLook(); if (scriptPairs) pairLook(); if (scriptChain) chainLook(); if (!stay) uploadPlanes();
            bool corridor = sc.on; if (sharpSkip) sc.on = false;
            logPart(AT_SCENE); sceneBuild();
            logPart(AT_DRAW); drawGame(eyes[0], slider, 0);
            if (slider > 0.0f) drawGame(eyes[1], slider, 1);
            sc.on = corridor;
            if (foundLeft > 0) for (int e = 0; e < (slider > 0.0f ? 2 : 1); e++) drawFound(eyes[e]);
            }
        } else if (vi.open) { for (int e = 0; e < (slider > 0.0f ? 2 : 1); e++) drawVision(eyes[e], slider * (e == 0 ? -1.0f : 1.0f)); }
        else for (int e = 0; e < (slider > 0.0f ? 2 : 1); e++) { if (art) drawArtTitle(eyes[e], slider, e, since); else drawTitle(eyes[e], slider, e, choice, tick); if (!art || since >= READY - 40) drawBuild(eyes[e]); }
        u32 dark = C2D_Color32(0, 0, 0, shade * 255 / SHUT);
        if (shade) for (int e = 0; e < (slider > 0.0f ? 2 : 1); e++) { C2D_SceneBegin(eyes[e]); C2D_ViewReset(); C2D_DrawRectSolid(0, 0, 0.99f, 400, 240, dark); }
        if (redraw) {   // the lower screen keeps its picture, so it costs nothing while nothing changes
            redraw = false; logPart(AT_LOWER);
            u32 grey = C2D_Color32(170, 176, 198, 255), red = C2D_Color32(240, 130, 110, 255);
            C2D_TargetClear(lower, playing && skinReady ? skinBack() : C2D_Color32(0, 0, 0, 255));
            C2D_SceneBegin(lower);
            skin = playing && skinReady;
            if (!playing && art && since < READY - 40) text("Any button: skip", 160, 215, 0.48f, C2D_Color32(90, 86, 92, 255), 0.5f);
            else if (vi.open) drawVisionKeys();
            else if (!playing) drawChooser(choice, message);
            else if (asking) {
                text(asking == ASK_LOAD ? "Load the quick save?" : "Return to the title screen?", 160, 50, 0.66f, C2D_Color32(240, 240, 248, 255), 0.5f);
                text(asking == ASK_LOAD ? "What you did after it is lost." : "Anything since your last save is lost.", 160, 82, 0.5f, grey, 0.5f);
                char yes[24], no[24]; snprintf(yes, sizeof yes, "%s  %s", keyName(DO_A), asking == ASK_LOAD ? "Load" : "Return"); snprintf(no, sizeof no, "%s  Keep playing", keyName(DO_B));
                button(yesButton, yes, true);
                button(noButton, no, false);
            } else {
                char line[96];
                const Box panel = { 0, 0, 320, 192 };
                bool trouble = stop || saveFailed;
                bool battle = foeKinds > 0 && !page && !details;
                if ((page == 1 || page >= 3) && !trouble) { } else if (page == 2 && !trouble) drawDemons();
                else if (battle && !trouble) drawFoes(); else if (trouble || details || hall.open || sk.open || !option[MEMORIES] || !game_begun()) frame(panel, false);
                if (stop) { text("The game stopped.", 160, 28, 0.5f, red, 0.5f); snprintf(line, sizeof line, "Code %X at %06X", stop, game_pc()); text(line, 160, 44, 0.5f, red, 0.5f); }
                if (saveFailed) { text("Could not write", 160, 68, 0.5f, red, 0.5f); text("the save file.", 160, 84, 0.5f, red, 0.5f); }
                if (trouble) { }   // the messages need the space
                else if (page == 2) { }
                else if (page == 3) drawButtons(); 
#ifdef TOOLS
                else if (page == 4) drawDebug(); else if (page == 5) drawTests();
#endif
                else if (page) drawOptions();
                else if (battle) { } else if (hall.open || sk.open) drawHallKeys();
                else if (!details) { if (option[MEMORIES]) drawMemories(); else if (!audioOn) say("No sound: dspfirm.cdc missing", 160, 92, red, 0.5f, false); }
                else {
                    const float x = 16;
                    snprintf(line, sizeof line, "%s", known ? names[model] : "Unknown model"); text(line, x, 28, 0.5f, grey, 0);
                    snprintf(line, sizeof line, "Game %.1f / %.1f ms", shown ? work / shown : 0.0, plains ? plain / plains : 0.0); text(line, x, 54, 0.5f, grey, 0);
                    snprintf(line, sizeof line, "Draw %.1f + %.1f ms", C3D_GetProcessingTime(), C3D_GetDrawingTime()); text(line, x, 80, 0.5f, grey, 0);
                    snprintf(line, sizeof line, "Skipped %d of %d", skipped, skipped + shown); text(line, x, 106, 0.5f, grey, 0);
                    snprintf(line, sizeof line, "Interpreted %d", game_fallbacks()); text(line, x, 130, 0.5f, grey, 0);
                    text("Touch to close", 160, 158, 0.45f, C2D_Color32(226, 226, 24, 255), 0.5f);
                }
                if (noteLeft > 0) { const Box b = { 80, 82, 160, 28 }; sayZ = 0.97f; C2D_DrawRectSolid(b.x, b.y, 0.94f, b.w, b.h, C2D_Color32(0, 0, 0, 255)); bar(b.x, b.y, b.w, b.h, 0.95f); say(note, 160, b.y + (game ? 8 : 10), C2D_Color32(240, 240, 240, 255), 0.5f, true); sayZ = 0.9f; }
                button(saveButton, "Save", false); button(loadButton, "Load", false); button(demonButton, "Demons", page == 2); button(optionButton, "Options", page == 1 || page >= 3); button(titleButton, "Title", false);
            }
            if (shade) C2D_DrawRectSolid(0, 0, 0.99f, 320, 240, dark);
        }
        logPart(AT_SEND); C3D_FrameEnd(0);
        if (!report) continue;
        if (testLog && playing) { fprintf(testLog, "T frame %d picture %.1f plain %.1f draw %.1f gpu %.1f skipped %d of %d\n", game_frame(), shown ? work / shown : 0.0, plains ? plain / plains : 0.0, C3D_GetProcessingTime(), C3D_GetDrawingTime(), skipped, skipped + shown); fflush(testLog); }
        work = 0; plain = 0; plains = 0; shown = 0; skipped = 0;
    }
    if (playing) keepSave(&saveFailed);
    visStop(); logClose();
    if (audioOn) ndspExit();
    C2D_Fini();
    C3D_Fini();
    cfguExit();
    gfxExit();
    return 0;
}
