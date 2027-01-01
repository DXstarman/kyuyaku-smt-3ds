// The Visionary Items of the games' GBA versions: short scenes about the people of the story, watched from the title screen once their
// items were found in the game (core/memory.inc). Pictures, words and staging come from vision.bin and the songs from vision.snd,
// for game 2 from vision2.bin and vision2.snd, all made by tools/vision/make.sh from the owner's ROMs. Included by game_app.c.
typedef struct { s32 at; s16 pages, number; char name[36]; } VisScene;
typedef struct { s32 at; s16 w, h; s32 kind; } VisPic;
enum { VIS_WHO = 5, VIS_BLACK = 255 };
typedef struct { u8 room, song, flash, fade; struct { u8 pic, dim, up, x0, x1; } who[VIS_WHO]; u8 kind, rest[2]; char words[224]; } VisPage;   // 256 bytes; dimmed ones come first; room 255 is black; flash 1 white, 2 purple; fade: dark, then this page. kind (game 2): 1 a damaged page, 2 seen only once the item is repaired
enum { VIS_SCENES = 48, VIS_PICS = 200, VIS_PAGES = 80, VIS_NAMES = 7, VIS_MEN = 6, VIS_ROWS = 14, VIS_FADE = 24, VIS_MIX = 12, VIS_FOOT = 5 + 147 };
static VisScene visBookScenes[2][VIS_SCENES]; static VisPic visBookPics[2][VIS_PICS]; static VisPage visPages[VIS_PAGES];
static int visBook, visWas, visBookCount[2], visBookPicCount[2];   // which game's are looked at, the game to go back to
#define visScenes visBookScenes[visBook]
#define visPics visBookPics[visBook]
#define visPicCount visBookPicCount[visBook]
static u64 visFound, visGone; static int visWhole; static char visNames[VIS_NAMES][9];   // gone: the story has passed them; whole: the repaired ones (memSide[30]). The hero, Yuka, Yoshio, the Chaos Hero; game 2: Hawk, Hiroko, Beth, Gimmel, Daleth, Zayin, the hero (as the games keep them)
static const char *visFile(int book, bool song) { return book ? song ? DIR_ "vision2.snd" : DIR_ "vision2.bin" : song ? DIR_ "vision.snd" : DIR_ "vision.bin"; }

static struct { int coins; bool ask, yes; } vs;   // the shop in the list: the Play Coins there are, the question
static struct { int open, at, top, page, letters, time, out, flash, shut, from, mix, waited, swap; bool waiting, hush; char text[4][64]; int lines, all; } vi;   // open: 0 no, 1 the list, 2 a scene. out: frames of the fade at the end, shut: of one in the middle from, mix: the page before and how far this one has taken its place, waiting: in the dark, until the pictures are there, hush: the song fades too, swap: another song begins in the same place once this one has faded
// Pictures and songs are read from the card by a thread of its own, which gets its turn while the main one waits for the screen. So nothing
// ever stands still for the card: a scene's pictures are fetched from the first page on, and the next song while this one plays.
enum { VIS_SLOTS = 24, VIS_PIECE = 64 };   // a piece of a song: two seconds
typedef struct { int pic; volatile int state; C3D_Tex tex; } VisSlot;   // state: 0 free, 1 wanted, 2 read, 3 can be drawn, 4 cannot be read
typedef struct { int is; volatile int state; volatile bool busy; s32 at, blocks, back; u8 *mem[2]; s32 from[2]; volatile bool good[2]; volatile s32 want[2]; } VisSong;   // two pieces, one plays while the other is read; is: 255 silence, -1 none; state as above, 2 it can play
static VisSlot visSlot[VIS_SLOTS]; static VisSong visSongs[2]; static int visNow, visHalf, visAt;   // the song that plays, its piece, the block in the song
static Thread visThread; static LightEvent visWake; static LightLock visLock; static volatile bool visQuit;

static void visPick(int book) { visBook = book; visCount = visBookCount[book]; }
static void visLoadBook(int book) {
    const char *name = book ? "vision2.bin" : "vision.bin"; char magic[8]; s32 n[2]; FILE *f = fopen(visFile(book, false), "rb"); visPick(book);
    if (!f) { logLine("%s: none", name); return; }
    if (fread(magic, 1, 8, f) == 8 && !memcmp(magic, "KSMTVIS1", 8) && fread(n, 4, 2, f) == 2 && n[0] > 0 && n[0] <= VIS_SCENES && n[1] > 0 && n[1] <= VIS_PICS
        && fread(visScenes, sizeof *visScenes, n[0], f) == (size_t)n[0] && fread(visPics, sizeof *visPics, n[1], f) == (size_t)n[1]) { visCount = n[0]; visPicCount = n[1]; }
    for (int i = 0; i < visCount; i++) { visScenes[i].name[35] = 0; if (visScenes[i].pages < 1 || visScenes[i].pages > VIS_PAGES) visCount = 0; }
    fclose(f);
    visBookCount[book] = visCount; if (visCount) logLine("%s: ok, %d scenes", name, visCount); else logFail("%s: damaged", name);
}
static void visLoad(void) { boughtRead(); visLoadBook(1); visLoadBook(0); }   // at the start of the app: what there is
// Which were found, in either save of the game, and what the people are called there
static void visLook(void) {
    static const char *const usual[2][VIS_NAMES] = { { "Futsuo", "Yuka", "Yoshio", "Waruo", "", "", "" }, { "Hawk", "Hiroko", "Beth", "Gimmel", "Daleth", "Zayin", "Aleph" } };
    int count = visBook ? 7 : 4; for (int i = 0; i < VIS_NAMES; i++) strcpy(visNames[i], usual[visBook][i]);
    visFound = bought[visBook]; visGone = 0; visWhole = 0; int was = game; game = visBook; FILE *f = fopen(savePath("mem"), "rb"); game = was;
    if (!f) return;
    for (int s = 0; s < 2; s++) {
        u8 bits[8], names[56];
        if (fseek(f, s * 16640 + 28, SEEK_SET) || fread(bits, 1, 8, f) != 8 || fseek(f, s * 16640 + 16420, SEEK_SET) || fread(names, 1, count * 8, f) != (size_t)count * 8) break;
        u64 all = 0; for (int i = 0; i < 6; i++) all |= (u64)bits[i] << 8 * i;
        visFound |= all; visWhole |= bits[6]; { u8 gone[6]; if (fseek(f, s * 16640 + 16500, SEEK_SET) == 0 && fread(gone, 1, 6, f) == 6) for (int i = 0; i < 6; i++) visGone |= (u64)gone[i] << 8 * i; }
        if (!all) continue;
        for (int i = 0; i < count; i++) {   // letters, then spaces; anything else: not named yet
            const u8 *from = names + i * 8; char to[9]; int len = 0, k; bool good = from[0] > 0 && from[0] <= 62;
            for (k = 0; k < 8 && from[k] != 0xFF; k++) { int v = from[k]; to[k] = v == 0xCF || v == 0 ? ' ' : v <= 10 ? '0' + v - 1 : v <= 36 ? 'A' + v - 11 : v <= 62 ? 'a' + v - 37 : v == 0x99 ? '\'' : v == 0x9B || v == 0x98 ? '.' : '-'; if (to[k] != ' ') len = k + 1; }
            to[len] = 0; if (good) strcpy(visNames[i], to);
        }
    }
    fclose(f);
}
static bool visHave(void) { return ((visBookCount[0] && roms[0].state == ROM_OK) || (visBookCount[1] && roms[1].state == ROM_OK)); }
static bool visBookOn(int book) { return visBookCount[book] && roms[book].state == ROM_OK; }

static bool visAny(void) { return visBookCount[0] || visBookCount[1]; }

// ---- The thread ----
static bool visPicture(FILE *f, C3D_Tex *tex, int n) {
    const VisPic *p = &visPics[n]; int size = p->kind ? 4 : 2, tw = tex->width; static u8 row[512 * 4];
    memset(tex->data, 0, tex->size);
    if (!f || fseek(f, p->at, SEEK_SET)) return false;
    for (int y = 0; y < p->h; y++) {
        if (fread(row, size, p->w, f) != (size_t)p->w) return false;
        for (int x = 0; x < p->w; x++) {
            int z = 0; for (int i = 0; i < 3; i++) z |= (x >> i & 1) << (2 * i) | (y >> i & 1) << (2 * i + 1);
            z += (y >> 3) * tw * 8 + (x >> 3) * 64;
            if (size == 4) ((u32 *)tex->data)[z] = ((u32 *)row)[x]; else ((u16 *)tex->data)[z] = ((u16 *)row)[x];
        }
    }
    return true;
}
static bool visRead(FILE *f, VisSong *s, int half, s32 block) {   // the piece from here on
    int n = s->blocks - block < VIS_PIECE ? s->blocks - block : VIS_PIECE; s->from[half] = block;
    return f && fseek(f, s->at + block * 520, SEEK_SET) == 0 && fread(s->mem[half], 520, n, f) == (size_t)n;
}
static bool visSongStart(FILE *f, VisSong *s) {
    s32 v[3], count; char magic[8];
    if (!f || fseek(f, 0, SEEK_SET) || fread(magic, 1, 8, f) != 8 || memcmp(magic, "KSMTVSN1", 8) || fread(&count, 4, 1, f) != 1 || s->is >= count || fseek(f, 12 + 12 * s->is, SEEK_SET) || fread(v, 4, 3, f) != 3) return false;
    if (v[1] < 1 || v[1] >= 16384 || v[2] < 0 || v[2] >= v[1]) return false;
    s->at = v[0]; s->blocks = v[1]; s->back = v[2]; return visRead(f, s, 0, 0);
}
static void visWork(void *unused) {
    FILE *pics = fopen(visFile(visBook, false), "rb"), *tunes = fopen(visFile(visBook, true), "rb");
    while (!visQuit) {
        VisSong *s = NULL; VisSlot *slot = NULL; int half = -1;
        LightLock_Lock(&visLock);   // songs first, or there would be a gap
        for (int i = 0; i < 2 && !s; i++) { VisSong *t = &visSongs[i]; if (t->state == 1) s = t; else if (t->state == 2) for (int h = 0; h < 2; h++) if (t->want[h] >= 0) { s = t; half = h; } }
        if (s) s->busy = true;
        LightLock_Unlock(&visLock);
        if (s && half < 0) { bool ok = visSongStart(tunes, s); s->good[0] = ok; __dsb(); s->state = ok ? 2 : 4; s->busy = false; continue; }
        if (s) { bool ok = visRead(tunes, s, half, s->want[half]); s->good[half] = ok; __dsb(); if (!ok) s->state = 4; s->want[half] = -1; s->busy = false; continue; }
        for (int i = 0; i < VIS_SLOTS && !slot; i++) if (visSlot[i].state == 1) slot = &visSlot[i];
        if (slot) { bool ok = visPicture(pics, &slot->tex, slot->pic); __dsb(); slot->state = ok ? 2 : 4; continue; }
        LightEvent_WaitTimeout(&visWake, 100000000);
    }
    if (pics) fclose(pics);
    if (tunes) fclose(tunes);
}
static void visStop(void) {   // the thread ends and all memory goes back
    if (visThread) { visQuit = true; LightEvent_Signal(&visWake); threadJoin(visThread, U64_MAX); threadFree(visThread); visThread = NULL; }
    for (int i = 0; i < VIS_SLOTS; i++) { if (visSlot[i].state) C3D_TexDelete(&visSlot[i].tex); visSlot[i].state = 0; }
    for (int i = 0; i < 2; i++) { free(visSongs[i].mem[0]); memset(&visSongs[i], 0, sizeof visSongs[i]); visSongs[i].is = -1; }
}
static bool visStart(void) {
    visStop(); visQuit = false; visNow = 0; LightLock_Init(&visLock); LightEvent_Init(&visWake, RESET_ONESHOT);
    for (int i = 0; i < 2; i++) { VisSong *s = &visSongs[i]; s->want[0] = s->want[1] = -1; s->mem[0] = malloc(2 * VIS_PIECE * 520); if (!s->mem[0]) return false; s->mem[1] = s->mem[0] + VIS_PIECE * 520; }
    s32 priority = 0x30; svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
    visThread = threadCreate(visWork, NULL, 16384, priority + 1, -2, false); return visThread != NULL;
}
static VisSlot *visFind(int pic) { for (int i = 0; i < VIS_SLOTS; i++) if (visSlot[i].state && visSlot[i].pic == pic) return &visSlot[i]; return NULL; }
static void visWant(int n) {
    if (n < 0 || n >= visPicCount || visFind(n)) return;
    const VisPic *p = &visPics[n]; int i = 0; while (i < VIS_SLOTS && visSlot[i].state) i++;
    if (i == VIS_SLOTS || p->w < 1 || p->h < 1 || p->w > 512 || p->h > 256 || !C3D_TexInit(&visSlot[i].tex, p->w > 256 ? 512 : 256, 256, p->kind ? GPU_RGBA8 : GPU_RGBA5551)) { logFail("visionary scenes: no room for picture %d", n); return; }
    C3D_TexSetFilter(&visSlot[i].tex, GPU_NEAREST, GPU_NEAREST); visSlot[i].pic = n; __dsb(); visSlot[i].state = 1; LightEvent_Signal(&visWake);
}
static bool visThere(int n) {   // it can be drawn, or never will be
    VisSlot *s = visFind(n); if (!s) return true;
    if (s->state == 2) { C3D_TexFlush(&s->tex); s->state = 3; }
    if (s->state == 4 && s->pic >= 0) { static int told = -1; if (told != n) { told = n; logFail("visionary scenes: picture %d cannot be read", n); } }
    return s->state >= 3;
}
static void visDraw(int n, float x, float y, float z, const C2D_ImageTint *tint) {
    VisSlot *slot = visFind(n); if (!slot || slot->state != 3) return;
    C3D_Tex *tex = &slot->tex; const VisPic *p = &visPics[n]; Tex3DS_SubTexture sub = { p->w, p->h, 0, 1, (float)p->w / tex->width, 1 - (float)p->h / tex->height };
    C2D_Image img = { tex, &sub }; C2D_DrawImageAt(img, (int)(x + 1000.5f) - 1000, y, z, tint, 1, 1);
}

// ---- The song ----
static void visSongAsk(int n) {   // it will be needed: read its beginning
    VisSong *s = &visSongs[1 - visNow]; if (!audioOn || n == visSongs[visNow].is || n == s->is) return;
    LightLock_Lock(&visLock);
    if (!s->busy) { s->is = n; s->good[0] = s->good[1] = false; s->want[0] = s->want[1] = -1; s->state = n == 255 ? 2 : 1; }
    LightLock_Unlock(&visLock); LightEvent_Signal(&visWake);
}
static bool visSongThere(int n) { VisSong *s = &visSongs[1 - visNow]; if (!audioOn || n == visSongs[visNow].is) return true; visSongAsk(n); return n == s->is && s->state >= 2; }
static void visSongGo(int n) {
    if (!audioOn || n == visSongs[visNow].is) return;
    ndspChnWaveBufClear(0); visNow = 1 - visNow; visAt = visHalf = 0;
    if (visSongs[visNow].state == 4) logFail("visionary songs: song %d missing or damaged", n);
}
static void visQuiet(void) { if (audioOn) ndspChnWaveBufClear(0); soundRuns = false; songAt = -1; }
static void visPlay(void) {   // keeps about a fifth of a second waiting
    static s16 block[1024]; VisSong *s = &visSongs[visNow];
    if (!audioOn || s->is < 0 || s->is == 255 || s->state != 2) return;
    int fade = vi.out ? vi.out : vi.hush ? vi.shut : vi.swap, gain = fade > VIS_FADE ? 0 : 256 - 256 * fade / VIS_FADE;
    for (int k = soundQueued(), i = 0; i < AUDIO_BUFS && k < 6; i++) {
        ndspWaveBuf *w = &waves[i]; if (w->status != NDSP_WBUF_DONE) continue;
        s16 *out = (s16 *)w->data_vaddr;
        for (int b = 0; b < 2; b++) {
            if (visAt < s->from[visHalf] || visAt >= s->from[visHalf] + VIS_PIECE) {
                if (s->good[1 - visHalf] && s->want[1 - visHalf] < 0 && s->from[1 - visHalf] == visAt) visHalf = 1 - visHalf;
                else { if (b == 0) return; memset(out + 1024, 0, 2048); break; }   // the card is late
            }
            decodeFrom(s->mem[visHalf], visAt - s->from[visHalf], block); if (++visAt >= s->blocks) visAt = s->back;
            for (int j = 0; j < 1024; j++) out[b * 1024 + j] = block[j] * gain >> 8;
        }
        w->nsamples = 1024; DSP_FlushDataCache(out, 4096); ndspChnWaveBufAdd(0, w); k++;
    }
    int other = 1 - visHalf; s32 next = s->from[visHalf] + VIS_PIECE; if (next >= s->blocks) next = s->back;
    if (s->want[other] < 0 && (!s->good[other] || s->from[other] != next)) { s->good[other] = false; __dsb(); s->want[other] = next; LightEvent_Signal(&visWake); }
}

// ---- A scene ----
static int visNext(int n);
static void visSet(int n) {   // the words of page n: game 1 has the speaker's name on a line of its own, game 2 before the words, as in the games
    const VisPage *p = &visPages[n]; char all[400]; int k = 0, named = 0;
    vi.page = n; vi.flash = p->flash ? 30 : 0; memset(vi.text, 0, sizeof vi.text);
    for (int i = 0; i < 223 && p->words[i] && k < 380; i++) {
        const char *codes = visBook ? "NKBGDZH" : "HYLC", *at = p->words[i] == '%' && p->words[i + 1] ? strchr(codes, p->words[i + 1]) : NULL, *who = at ? visNames[at - codes] : NULL;
        if (who) { strcpy(all + k, who); k += strlen(who); i++; }
        else if (p->words[i] == '\n' && !named) {
            if (k == 0) { named = -1; continue; }
            if (all[0] != '[') { all[k++] = ':'; if (visBook) all[k++] = ' '; else all[k++] = '\n'; } else all[k++] = '\n';
            named = k;
        } else all[k++] = p->words[i];
    }
    all[k] = 0;
    vi.lines = 0; vi.all = 0; const char *s = all;   // broken between the words
    while (*s && vi.lines < 4) {
        int len = 0, fit = 0; while (s[len] && s[len] != '\n' && len < 46) { len++; if (s[len] == ' ' || s[len] == '\n' || !s[len]) fit = len; }
        if (!fit) fit = len;
        memcpy(vi.text[vi.lines], s, fit); vi.text[vi.lines++][fit] = 0; vi.all += fit; s += fit; while (*s == ' ') s++; if (*s == '\n') s++;
    }
    vi.letters = named <= 0 ? 0 : visBook && all[0] != '[' ? named - 1 : (int)strlen(vi.text[0]);   // the name is there at once
}
static void visPageOpen(int n) { visSet(n); vi.from = -1; vi.mix = 0; vi.time = vi.shut = vi.waited = vi.swap = 0; vi.hush = false; vi.waiting = true; }   // out of the dark, as soon as everything is there
static bool visReady(int n) {
    const VisPage *p = &visPages[n]; bool all = p->room == VIS_BLACK || visThere(p->room);
    for (int i = 0; i < VIS_WHO; i++) if (p->who[i].pic) all &= visThere(p->who[i].pic);
    return visSongThere(p->song) && all;
}
static void visTurn(int n) {   // to the next page: another place or another song through the dark, in the same place the people change softly
    const VisPage *p = &visPages[n], *was = &visPages[vi.page]; bool same = p->room == was->room && !p->fade;
    if ((!same && !p->flash) || !visReady(n)) { vi.shut = 1; vi.hush = p->song != was->song; return; }
    int from = vi.page; visSet(n); vi.from = p->flash ? -1 : from; vi.mix = 0; if (p->song != was->song) { if (p->flash) visSongGo(p->song); else vi.swap = 1; }
}
static int scriptBook;   // tests: 2 game 2's scenes, 3 the same with everything repaired
static bool visMended;   // the scene that runs has been repaired, or never was damaged
static int visNext(int n) { while (++n < visScenes[vi.at].pages && visPages[n].kind == (visMended ? 1 : 2)) { } return n; }   // the page after n; the number of pages if there is none
static int visBreaks(int number) { for (int k = 0; visBook && game_vision_broken(k) >= 0; k++) if (game_vision_broken(k) == number - 1) return k; return -1; }   // it comes damaged: its place among those
static bool visScene(int n) {
    FILE *f = fopen(visFile(visBook, false), "rb");
    bool ok = f && fseek(f, visScenes[n].at, SEEK_SET) == 0 && fread(visPages, 256, visScenes[n].pages, f) == (size_t)visScenes[n].pages;
    if (f) fclose(f);
    if (!ok) { logFail("visionary scenes: scene %d cannot be read", n + 1); return false; }
    for (int i = 0; i < visScenes[n].pages; i++) visPages[i].words[223] = 0;
    logLine("visionary scene %d", n + 1);
    vi.at = n; int k = visBreaks(visScenes[n].number); visMended = scriptBook == 3 || k < 0 || (visWhole >> k & 1);
    if (audioOn) ndspChnWaveBufClear(0);
    if (!visStart()) { visStop(); logFail("visionary scenes: no memory for the thread"); return false; }
    int first = visNext(-1); visSongAsk(visPages[first].song);
    for (int k = first; k < visScenes[n].pages; k = visNext(k)) { const VisPage *p = &visPages[k]; if (p->room != VIS_BLACK) visWant(p->room); for (int i = 0; i < VIS_WHO; i++) if (p->who[i].pic) visWant(p->who[i].pic); }
    vi.open = 2; vi.out = 0; visPageOpen(first); return true;
}
static void visFree(void) { visStop(); }   // the memory goes back to the games
static bool visHas(int i) { return visFound >> (visScenes[i].number - 1) & 1; }
static bool visSold(int i) { return option[COINS] && !visHas(i) && (visGone >> (visScenes[i].number - 1) & 1); }   // missed: Play Coins buy it
static int visNoteLeft; static char visNote[48];
static void visSay(const char *s) { snprintf(visNote, sizeof visNote, "%s", s); visNoteLeft = 240; }
static void visBuy(int i) {   // first the item is written down, then the coins go; if they can't, it is taken back
    u64 bit = 1ull << (visScenes[i].number - 1); bought[visBook] |= bit;
    if (!boughtWrite()) { bought[visBook] &= ~bit; logFail("bought.bin: cannot be written"); visSay("The SD card can't be written."); return; }
    if (!coinsSpend(ITEM_PRICE)) { bought[visBook] &= ~bit; boughtWrite(); visSay("The Play Coins can't be spent."); return; }
    visFound |= bit; logLine("visionary item %d of game %d bought", visScenes[i].number, visBook + 1); visSay("It is yours! Press A to watch it.");
}
static void visShow(int book) { vs.ask = false; visNoteLeft = 0; visFree(); visPick(book); game = book; loadSkin(); visLook(); memset(&vi, 0, sizeof vi); vi.open = 1; int n = 0; for (int i = 0; i < visCount; i++) n += visHas(i); logLine("visionary items of game %d: %d of %d found", book + 1, n, visCount); }
static void visOpen(void) { visWas = game; visShow(scriptBook ? 1 : visBookOn(game) ? game : 1 - game); if (!option[VISION] && !visFound) visSay("To find them: Options, Features, in the game"); }
static void visKeys(u32 down, u32 again) {
    if (vi.open == 1) {
        if (visNoteLeft > 0) visNoteLeft--;
        if (vs.ask) {
            if (down & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT)) vs.yes = !vs.yes;
            if (down & (KEY_A | KEY_B)) { vs.ask = false; if ((down & KEY_A) && vs.yes) visBuy(vi.at); }
            return;
        }
        if (again & KEY_UP) vi.at = vi.at ? vi.at - 1 : visCount - 1;
        if (again & KEY_DOWN) vi.at = vi.at + 1 < visCount ? vi.at + 1 : 0;
        if (vi.at < vi.top) vi.top = vi.at;
        if (vi.at >= vi.top + VIS_ROWS) vi.top = vi.at - VIS_ROWS + 1;
        if (down & KEY_B) { visFree(); vi.open = 0; visPick(0); game = visWas; loadSkin(); }
        else if ((down & (KEY_LEFT | KEY_RIGHT | KEY_L | KEY_R)) && visBookOn(1 - visBook)) visShow(1 - visBook);
        else if ((down & KEY_A) && visHas(vi.at)) visScene(vi.at);
        else if ((down & KEY_A) && visSold(vi.at)) {
            vs.coins = coinsHave();
            if (vs.coins < 0) visSay("Play Coins can't be read."); else if (vs.coins < ITEM_PRICE) { char s[48]; snprintf(s, sizeof s, "You need %d Play Coins and have %d.", ITEM_PRICE, vs.coins); visSay(s); }
            else { vs.ask = vs.yes = true; visNoteLeft = 0; }
        }
        return;
    }
    visPlay();
    if (vi.waiting && !vi.out) {   // in the dark until the first pictures are there
        if (down & KEY_B) vi.out = VIS_FADE;
        if (!visReady(vi.page) && ++vi.waited < 900) return;
        if (vi.waited >= 900) logFail("visionary scenes: the card did not give page %d", vi.page + 1);
        if (vi.waited > 1) logLine("visionary page %d waited %d pictures", vi.page + 1, vi.waited);
        vi.waiting = false; visSongGo(visPages[vi.page].song);
    }
    vi.time++; if (vi.flash) vi.flash--;
    if (vi.mix < VIS_MIX) vi.mix++;
    if (vi.swap && !vi.out && ++vi.swap > VIS_FADE) { vi.swap = 0; visSongGo(visPages[vi.page].song); }
    if (!vi.swap) for (int k = visNext(vi.page); k < visScenes[vi.at].pages; k = visNext(k)) if (visPages[k].song != visSongs[visNow].is) { visSongAsk(visPages[k].song); break; }
    if (vi.out) { if (++vi.out > VIS_FADE + 4) { visQuiet(); vi.open = 1; } return; }
    if (vi.shut) { if (++vi.shut > VIS_FADE + 4) visPageOpen(visNext(vi.page)); return; }
    if (vi.time < VIS_FADE) return;
    if (down & KEY_B) { vi.out = 1; return; }
    if (vi.letters < vi.all) { vi.letters += 1; if ((down & KEY_A) && vi.letters < vi.all) vi.letters = vi.all; }
    else if (down & KEY_A) { int next = visNext(vi.page); if (next >= visScenes[vi.at].pages) vi.out = 1; else visTurn(next); }
}
static void visFigure(const VisPage *p, int i, float alpha, float dim, float side) {
    const VisPic *q = &visPics[p->who[i].pic]; int x = p->who[i].x0 | p->who[i].x1 << 8; C2D_ImageTint tint; C2D_PlainImageTint(&tint, C2D_Color32f(0, 0, 0, alpha), 0.5f * dim);
    visDraw(p->who[i].pic, x - q->w / 2 + (0.5f + dim) * side, VIS_FOOT - p->who[i].up - q->h, 0.2f + 0.02f * i, &tint);
}
static int visAlso(const VisPage *p, const VisPage *q, int i) { for (int k = 0; k < VIS_WHO; k++) if (q->who[k].pic == p->who[i].pic && q->who[k].x0 == p->who[i].x0 && q->who[k].x1 == p->who[i].x1 && q->who[k].up == p->who[i].up) return k; return -1; }
static void frameBit(int t, int sx, int sy, int w, int h, float x, float y, float dw, float dh, bool flip) { piece(128 + t % 16 * 8 + sx, t / 16 * 8 + sy, w, h, x, y, 0.5f, flip ? -dw / w : dw / w, dh / h, NULL); }
static void visFrame(void) {   // each game's own frame round the view, and under it its own window
    if (visBook == 0) {
        frameBit(0xFB, 4, 3, 1, 5, 8, 0, 384, 5, false); frameBit(0xFA, 0, 3, 8, 5, 0, 0, 8, 5, false); frameBit(0xFA, 0, 3, 8, 5, 392, 0, 8, 5, true);
        frameBit(0xFC, 0, 4, 8, 1, 0, 5, 8, 174, false); frameBit(0xFC, 0, 4, 8, 1, 392, 5, 8, 174, true);
        frameBit(0xFE, 4, 0, 1, 4, 8, 179, 384, 4, false); frameBit(0xFD, 0, 0, 8, 4, 0, 179, 8, 4, false); frameBit(0xFD, 0, 0, 8, 4, 392, 179, 8, 4, true);
        window(1, whiteWindow, true, (Box){ 0, 183, 400, 57 }, C2D_Color32(0, 0, 0, 255)); return;
    }
    const u32 plate = full(0x14A4), light = full(0x39AB), black = C2D_Color32(0, 0, 0, 255);
    C2D_DrawRectSolid(0, 0, 0.5f, 400, 5, plate); C2D_DrawRectSolid(0, 5, 0.5f, 7, 171, plate); C2D_DrawRectSolid(393, 5, 0.5f, 7, 171, plate); C2D_DrawRectSolid(0, 175, 0.5f, 400, 65, plate);
    C2D_DrawRectSolid(7, 4, 0.51f, 386, 1, black); C2D_DrawRectSolid(6, 4, 0.51f, 1, 171, light); C2D_DrawRectSolid(7, 5, 0.51f, 1, 170, black); C2D_DrawRectSolid(392, 5, 0.51f, 1, 170, black); C2D_DrawRectSolid(393, 4, 0.51f, 1, 171, light); C2D_DrawRectSolid(0, 175, 0.51f, 400, 1, light);
    C2D_DrawRectSolid(3, 178, 0.52f, 394, 61, black); C2D_DrawRectSolid(4, 179, 0.53f, 392, 59, full(0x739C)); C2D_DrawRectSolid(5, 180, 0.54f, 390, 57, black);
}
static void drawVision(C3D_RenderTarget *target, float side) {   // side * positive = behind the screen
    const u32 white = C2D_Color32(230, 230, 230, 255), grey = C2D_Color32(110, 114, 118, 255);
    C2D_TargetClear(target, C2D_Color32(0, 0, 0, 255)); C2D_SceneBegin(target);
    if (vi.open == 1) {
        blackWindow((Box){ 40, 8, 320, 26 }); if (visNoteLeft) say(visNote, 200, 17, white, 0.5f, false); else say(visBookCount[1] ? visBook ? "Visionary Items of SMT II" : "Visionary Items of SMT I" : "Visionary Items", 200, 17, white, 0.5f, false);
        if (!visNoteLeft && visBookOn(1 - visBook)) { C2D_DrawTriangle(50, 21, white, 56, 16, white, 56, 26, white, 0.9f); C2D_DrawTriangle(350, 21, white, 344, 16, white, 344, 26, white, 0.9f); }
        blackWindow((Box){ 40, 38, 320, 194 });
        for (int i = vi.top; i < visCount && i < vi.top + VIS_ROWS; i++) {
            int y = 46 + 13 * (i - vi.top); char s[8]; bool has = visHas(i);
            if (i == vi.at) bar(46, y - 2, 308, 12, 0.3f);
            snprintf(s, sizeof s, "%d", visScenes[i].number); say(s, 72, y, has ? white : grey, 1, false); bool sold = visSold(i); say(has || sold ? visScenes[i].name : "?????", 88, y, has ? white : grey, 0, false); if (sold) say("missed", 350, y, grey, 1, false);
            int k = has ? visBreaks(visScenes[i].number) : -1; if (k >= 0 && !(visWhole >> k & 1)) say("damaged", 350, y, grey, 1, false);
        }
        if (vs.ask) { char two[48]; snprintf(two, sizeof two, "for %d of your %d Play Coins?", ITEM_PRICE, vs.coins); asksAt(56, 288, visScenes[vi.at].name, two, vs.yes); }
        return;
    }
    const VisPage *p = &visPages[vi.page], *was = vi.from >= 0 && vi.mix < VIS_MIX ? &visPages[vi.from] : NULL; float t = (float)vi.mix / VIS_MIX;
    if (p->room != VIS_BLACK) visDraw(p->room, 4 * side, 5, 0.1f, NULL);
    for (int i = 0; was && i < VIS_WHO; i++) if (was->who[i].pic && visAlso(was, p, i) < 0) visFigure(was, i, 1 - t, was->who[i].dim ? 1 : 0, side);
    for (int i = 0; i < VIS_WHO; i++) if (p->who[i].pic) {
        int k = was ? visAlso(p, was, i) : i; float now = p->who[i].dim ? 1 : 0, old = was && k >= 0 ? was->who[k].dim ? 1 : 0 : now;
        visFigure(p, i, k < 0 ? t : 1, old + (now - old) * t, side);
    }
    if (vi.flash) C2D_DrawRectSolid(0, 5, 0.4f, 400, 178, p->flash == 2 ? C2D_Color32(120, 30, 150, vi.flash * 8) : C2D_Color32(255, 255, 255, vi.flash * 8));
    float dark = vi.waiting ? 1 : vi.out || vi.shut ? (float)(vi.out + vi.shut) / VIS_FADE : 1 - (float)vi.time / VIS_FADE;
    if (dark > 0) C2D_DrawRectSolid(0, 5, 0.41f, 400, 178, C2D_Color32f(0, 0, 0, dark > 1 ? 1 : dark));
    visFrame(); sayZ = 0.7f;
    int left = vi.waiting || vi.out || vi.shut || vi.time < VIS_FADE ? 0 : vi.letters;
    for (int i = 0; i < vi.lines && left > 0; i++) { char s[64]; strcpy(s, vi.text[i]); int n = strlen(s); if (left < n) s[left] = 0; left -= n; say(s, visBook ? 12 : 14, visBook ? 183 + 14 * i : 191 + 11 * i, white, 0, visBook == 1); }
    if (!vi.waiting && !vi.out && !vi.shut && vi.time >= VIS_FADE && vi.letters >= vi.all && vi.time / 16 % 2) C2D_DrawTriangle(383, 226, white, 391, 226, white, 387, 231, white, 0.7f);   // more to come
    sayZ = 0.9f;
}
static void drawVisionKeys(void) {
    const u32 grey = C2D_Color32(120, 116, 122, 255);
    text(vi.open == 1 && visSold(vi.at) ? "A: buy with Play Coins    B: back" : vi.open == 1 ? visBookOn(1 - visBook) ? "A: watch    B: back    Left/Right: other game" : "A: watch    B: back" : "A: next    B: stop", 160, 215, 0.48f, grey, 0.5f);
}
// ---- In the game: a short word on the upper screen when one is found ----
static int foundLeft, foundWhat;
static void visNotice(void) {   // once for every picture
    if (foundLeft > 0) { foundLeft--; return; }
    int n = game_vision_new(); if (!n) return;
    if (visBook != game) visPick(game);
    logLine("visionary item %d found", n); foundWhat = -1;
    if (option[VISION]) for (int i = 0; i < visCount; i++) if (visScenes[i].number == n) { foundWhat = i; foundLeft = 200; }
}
static void drawFound(C3D_RenderTarget *target) {
    char s[64]; int no = visScenes[foundWhat].number; snprintf(s, sizeof s, "You found %s%s.", (visBook ? no == 26 : no == 16 || no == 29 || no == 33) ? "" : "the ", visScenes[foundWhat].name);   // Pascal's, Yama's and Seimei's; Ren'ami's
    int w = strlen(s) * 8 + 24;
    C2D_SceneBegin(target); C2D_ViewReset(); C2D_DrawRectSolid(200 - w / 2, 8, 0.94f, w, 24, C2D_Color32(230, 230, 230, 255)); C2D_DrawRectSolid(201 - w / 2, 9, 0.95f, w - 2, 22, C2D_Color32(0, 0, 0, 255));
    sayZ = 0.97f; say(s, 200, 16, C2D_Color32(240, 240, 240, 255), 0.5f, false); sayZ = 0.9f;
}
static const char *itemName(int book, int number) { for (int i = 0; i < visBookCount[book]; i++) if (visBookScenes[book][i].number == number) return visBookScenes[book][i].name; return "a lost item"; }
