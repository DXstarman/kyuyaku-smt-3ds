// The title screen. Its pictures come from sdmc:/3ds/twinrun/title.bin, which tools/title/make.sh makes from the owner's ROMs.
// First game 1's animated logo, then ten lines of text on black, then the insignia spins lying flat under two closing lines, tips upright, a beam goes through
// it, and the title appears over it.
enum { SEAL_BLUE, SEAL_COLOUR, LOGO, SUBTITLE, ONE, TWO, ONE_ON, TWO_ON, ORB, COPYRIGHT, PARTS };
enum { SPIN = 240, BEAM = 352 + SPIN, TITLE = 430 + SPIN, DONE = 560 + SPIN, MOVES = 512 };   // frames since the insignia appeared
enum { EACH = 105, CRAWL = 1230, LINES = 12 };                       // the text comes before that
enum { FADE = 736, SPUN = 303, HELD = SPUN + 80, BOOT = HELD + 38, CELS = 160, OPENED = BOOT + CRAWL, READY = OPENED + DONE };   // and the logo first of all. tools/title has the same times
static C3D_Tex artTex, wordTex, bootTex;
static struct { s16 frame, x, y, w, at, done; } cels[CELS];   // the logo: five finished letters, then each picture of the turning one
static int celCount;
static u16 lineWide[LINES];
static struct { u16 x, y, w, h; } parts[PARTS];
static struct { s16 angle, top, bottom, light; } moves[MOVES];
static int moveCount;
static bool art;

// The GPU wants 8x8 tiles in Z order.
static bool texture(C3D_Tex *tex, const u16 *px, int w, int h) {
    if (!C3D_TexInit(tex, w, h, GPU_RGBA5551)) return false;
    u16 *to = tex->data;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        int z = 0;
        for (int i = 0; i < 3; i++) z |= (x >> i & 1) << (2 * i) | (y >> i & 1) << (2 * i + 1);
        to[(y >> 3) * w * 8 + (x >> 3) * 64 + z] = px[y * w + x];
    }
    C3D_TexFlush(tex);
    C3D_TexSetFilter(tex, GPU_NEAREST, GPU_NEAREST);
    return true;
}
static void loadArt(void) {
    char magic[8];
    u16 n[2], c = 0;
    FILE *f = fopen(DIR_ "title.bin", "rb");
    if (!f) return;
    enum { PIXELS = 2 * 512 * 256 + 256 * 256 };
    u16 *px = malloc(PIXELS * 2);
    bool ok = px && fread(magic, 1, 8, f) == 8 && !memcmp(magic, "KSMTART3", 8) && fread(parts, 8, PARTS, f) == PARTS
        && fread(n, 2, 2, f) == 2 && n[0] > 100 && n[0] <= MOVES && fread(moves, 8, n[0], f) == n[0] && fread(lineWide, 2, LINES, f) == LINES && fread(&c, 2, 1, f) == 1 && c > 5 && c <= CELS && fread(cels, 12, c, f) == c && fread(px, 2, PIXELS, f) == PIXELS;
    fclose(f);
    if (ok && texture(&artTex, px, 512, 256) && texture(&wordTex, px + 512 * 256, 256, 256) && texture(&bootTex, px + 512 * 256 + 256 * 256, 512, 256)) {
        moveCount = n[0];
        celCount = c;
        art = true;
    }
    free(px);
}
static float ramp(int from, int to, int t) { return t <= from ? 0.0f : t >= to ? 1.0f : (float)(t - from) / (to - from); }
static Tex3DS_SubTexture cut(int p, int rows) {
    float x = parts[p].x, y = parts[p].y;
    Tex3DS_SubTexture s = { parts[p].w, rows, x / 512, 1 - y / 256, (x + parts[p].w) / 512, 1 - (y + rows) / 256 };
    return s;
}
static void part(int p, float x, float y, float z, float alpha, int rows, float size) {
    if (alpha <= 0 || rows <= 0) return;
    Tex3DS_SubTexture sub = cut(p, rows);
    C2D_Image img = { &artTex, &sub };
    C2D_ImageTint tint;
    C2D_AlphaImageTint(&tint, alpha);
    C2D_DrawImageAt(img, x, y, z, &tint, size, size);
}
static void seal(int p, float angle, float z, float light, float alpha) {
    if (alpha <= 0) return;
    Tex3DS_SubTexture sub = cut(p, parts[p].h);
    C2D_Image img = { &artTex, &sub };
    C2D_ImageTint tint;
    C2D_PlainImageTint(&tint, C2D_Color32f(0, 0, 0, alpha), 1 - light);
    C2D_DrawImageAtRotated(img, 0, 0, z, angle, &tint, 1, 1);
}
static void words(int i, float x, float y, float alpha, int rows) {   // one line of the text, centred on x
    if (alpha <= 0 || rows <= 0) return;
    Tex3DS_SubTexture sub = { lineWide[i], rows, 0, 1 - i / 16.0f, lineWide[i] / 256.0f, 1 - (i * 16 + rows) / 256.0f };
    C2D_Image img = { &wordTex, &sub };
    C2D_ImageTint tint;
    C2D_AlphaImageTint(&tint, alpha);
    C2D_DrawImageAt(img, x - lineWide[i] / 2, y, 0.4f, &tint, 1, 1);
}
// The letters turn twice as fast as in the game (606 frames there), and the finished word stays for 80 frames.
static void drawLogo(int t) {
    t = t < SPUN ? 2 * t + 1 : t < HELD ? FADE - 1 : FADE + t - HELD;
    int now = 0;
    float light = t < FADE ? 1 : (FADE + 28 - t) / 2 / 15.0f;
    for (int i = 5; i < celCount && cels[i].frame <= t; i++) now = i;
    if (!now || light <= 0) return;
    C2D_ImageTint tint;
    C2D_PlainImageTint(&tint, C2D_Color32(0, 0, 0, 255), 1 - light);
    for (int k = 0; k <= cels[now].done; k++) {
        int i = k < cels[now].done ? k : now;
        float x = cels[i].x, y = cels[i].y;
        if (!cels[i].w) continue;
        Tex3DS_SubTexture sub = { cels[i].w, 46, x / 512, 1 - y / 256, (x + cels[i].w) / 512, 1 - (y + 46) / 256 };
        C2D_Image img = { &bootTex, &sub };
        C2D_DrawImageAt(img, 72 + cels[i].at, 88, 0.4f, &tint, 1, 1);
    }
}
// t counts frames since the title screen opened. Depth as in the plain title: side * positive = behind the screen.
static void drawArtTitle(C3D_RenderTarget *target, float slider, int eye, int t) {
    static const u8 shade[13][3] = { { 98, 197, 230 }, { 0, 98, 197 }, { 0, 98, 197 }, { 0, 65, 197 }, { 0, 65, 197 }, { 0, 32, 131 }, { 0, 32, 131 }, { 0, 32, 98 }, { 0, 32, 98 }, { 0, 0, 32 }, { 0, 0, 32 }, { 0, 0, 32 }, { 0, 0, 32 } };
    float side = slider * (eye == 0 ? -1.0f : 1.0f), dim;
    C2D_TargetClear(target, C2D_Color32(0, 0, 0, 255));
    C2D_SceneBegin(target);
    if (t < BOOT) { drawLogo(t); return; }
    t -= BOOT;
    if (t < CRAWL) {
        for (int i = 0; i < 10; i++) words(i, 200, 38 + 16 * i, ramp(30 + EACH * i, 70 + EACH * i, t) * (1 - ramp(CRAWL - 50, CRAWL - 10, t)), 16);
        return;
    }
    t -= CRAWL;
    dim = 1 - 0.52f * ramp(TITLE, TITLE + 40, t);
    if (t >= BEAM) {
        int tip = 330 - (t - BEAM) * 36;
        for (int k = -12; k <= 12; k++) {
            const u8 *c = shade[abs(k)];
            float x = 302 + k + 6 * side, len = 302 + k - tip;
            if (len > 240) len = 240;
            if (len <= 0) continue;
            u32 col = mix(c[0], c[1], c[2], dim);
            C2D_DrawTriangle(x, 0, col, x + 1, 0, col, x - len, len, col, 0.1f);
            C2D_DrawTriangle(x + 1, 0, col, x + 1 - len, len, col, x - len, len, col, 0.1f);
        }
    }
    int m = t < SPIN ? (t < 30 ? t : 30) : t - SPIN < moveCount ? t - SPIN : moveCount - 1;   // it turns once more than in the game, so the lines can be read
    float high = (moves[m].bottom - moves[m].top) / 16.0f, lit = t < 30 ? moves[m].light / 255.0f : 1;
    float angle = -(t < SPIN ? moves[0].angle + (moves[100].angle - moves[0].angle) * t / 100.0f : moves[m].angle) / 4096.0f;
    float flat = 1 - high / 141.0f, turned = ramp(BEAM + 2, BEAM + 9, t);
    C3D_Mtx before;
    C2D_ViewSave(&before);
    C2D_ViewTranslate(200 + 3 * side, 8 + (moves[m].top + moves[m].bottom) / 32.0f);
    if (flat > 0.02f) C2D_ViewShear(-0.12f * side * flat, 0);   // lying down, its far edge is further away
    C2D_ViewScale(256.0f / 259.0f, high / 127.7f);
    if (turned < 1) seal(SEAL_BLUE, angle, 0.2f, lit * dim, 1);
    seal(SEAL_COLOUR, angle, 0.25f, dim, turned);
    C2D_ViewRestore(&before);
    for (int i = 0; i < 2; i++) words(10 + i, 200 - 1.5f * side, 62 + 18 * i, 1 - ramp(400, 450, t), (int)(16 * ramp(50 + 80 * i, 80 + 80 * i, t)));
    if (t < TITLE) return;
    float near = -1.5f * side, in = ramp(TITLE + 100, TITLE + 120, t);
    part(LOGO, 200 - parts[LOGO].w / 2 + near, 76, 0.4f, ramp(TITLE + 20, TITLE + 70, t), parts[LOGO].h, 1);
    float half = 158 * ramp(TITLE + 70, TITLE + 100, t);
    if (half > 0) {
        C2D_DrawRectSolid(200 - half + near, 128, 0.41f, 2 * half, 3, C2D_Color32(0, 0, 0, 255));
        C2D_DrawRectSolid(200 - half + near, 129, 0.42f, 2 * half, 1, C2D_Color32(230, 230, 230, 255));
    }
    part(SUBTITLE, 200 - parts[SUBTITLE].w / 2 + near, 131, 0.43f, 1, (int)(parts[SUBTITLE].h * in), 1);
    part(COPYRIGHT, 200 - parts[COPYRIGHT].w / 2, 200, 0.5f, in, parts[COPYRIGHT].h, 1);
}

// ---- "Turn it off now": the old legend about game 1's boot screen. Once in ODDS starts, or with L and R held while the app loads. ----
enum { ODDS = 64, FLOOD = 90, FULL = 190, CUT = 360, SCARE = 420 };
static void drawScare(C3D_RenderTarget *target, float side, int t, int across, int from) {   // from: when this screen starts to fill
    C2D_TargetClear(target, C2D_Color32(0, 0, 0, 255));
    C2D_SceneBegin(target);
    if (t >= CUT) return;
    int all = 20 * across * 5, letters = from == FLOOD && t >= 60 ? 5 : from == FLOOD && t > 20 ? (t - 20) / 8 : 0;
    if (t >= from) { float k = ramp(from, from + FULL - FLOOD, t); letters = 5 + (int)((all - 5) * k * k); }
    for (int i = 0; i < letters; i += 5) {
        int n = letters - i < 5 ? letters - i : 5, row = i / 5 / across;
        Tex3DS_SubTexture sub = { n * 8, 8, 0, 1 - 200 / 256.0f, n * 8 / 256.0f, 1 - 208 / 256.0f };
        C2D_Image img = { &wordTex, &sub };
        C2D_DrawImageAt(img, i / 5 % across * 40 + (row * 7 % 5 - 1) * 1.5f * side, 2 + row * 12, 0.4f, NULL, 1, 1);   // each row at its own depth
    }
}

// ---- The opening's sound, from title.snd (tools/title/music.cs). It is fed frame by frame, so it cannot drift from the picture. ----
static u8 *song;
static int songBlocks, scareBlocks, songAt = -1;   // songAt: the next sample to send, or -1 to start from the picture's place
static u32 songSum;    // for tests: a checksum of what was sent, and how often the sound ran dry
static int songDry;
static void loadSong(void) {
    char magic[8];
    s32 n[2] = { 0, 0 };
    FILE *f = audioOn ? fopen(DIR_ "title.snd", "rb") : NULL;
    if (!f) return;
    if (fread(magic, 1, 8, f) == 8 && !memcmp(magic, "KSMTSND2", 8) && fread(n, 4, 2, f) == 2 && n[0] > 0 && n[1] > 0 && n[0] < 8192 && n[1] < 8192 && (song = malloc((n[0] + n[1]) * 520)) != NULL) {
        if (fread(song, 520, n[0] + n[1], f) == (size_t)(n[0] + n[1])) { songBlocks = n[0]; scareBlocks = n[1]; }
        else { free(song); song = NULL; }
    }
    fclose(f);
}
static void decodeFrom(const u8 *from, int block, s16 *out) {   // IMA ADPCM, 512 samples for each side
    static const s16 steps[89] = { 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767 };
    static const s8 turn[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
    for (int c = 0; c < 2; c++) {
        const u8 *in = from + block * 520 + c * 260;
        int value = (s16)(in[0] | in[1] << 8), index = in[2];
        for (int i = 0; i < 512; i++) {
            int q = in[4 + i / 2] >> (i & 1) * 4 & 15, step = steps[index], d = step >> 3;
            if (q & 4) d += step;
            if (q & 2) d += step >> 1;
            if (q & 1) d += step >> 2;
            value += q & 8 ? -d : d;
            if (value > 32767) value = 32767;
            if (value < -32768) value = -32768;
            index += turn[q & 7];
            if (index < 0) index = 0;
            if (index > 88) index = 88;
            out[i * 2 + c] = value;
        }
    }
}
static void decodeBlock(int block, s16 *out) { decodeFrom(song, block, out); }
// Called once for each picture. t is the picture's frame; the sound runs three frames ahead of it, so it never runs dry.
static void songFrame(int t, int first, int blocks) {   // first, blocks: which piece of the file
    static s16 block[1024];
    static int have = -1;
    if (!song || t < 0) return;
    bool fresh = songAt < 0;
    int from = fresh ? (int)(t * 533.2f) : songAt, to = (int)((t + 4) * 533.2f);
    if (to - from > AUDIO_MAX) to = from + AUDIO_MAX;
    if (to > blocks * 512) to = blocks * 512;
    if (to <= from) return;
    bool dry = !fresh;
    for (int i = 0; i < AUDIO_BUFS; i++) dry &= waves[i].status == NDSP_WBUF_DONE;
    songDry += dry;
    for (int i = 0; i < AUDIO_BUFS; i++) {
        ndspWaveBuf *w = &waves[i];
        if (w->status != NDSP_WBUF_DONE) continue;
        s16 *out = (s16 *)w->data_vaddr;
        for (int s = from; s < to; s++) {
            if (first + s / 512 != have) decodeBlock(have = first + s / 512, block);
            int gain = fresh && s - from < 512 ? s - from : 512;   // no click after a jump
            for (int c = 0; c < 2; c++) {
                songSum = (songSum ^ (u16)block[(s & 511) * 2 + c]) * 16777619u;
                out[(s - from) * 2 + c] = block[(s & 511) * 2 + c] * gain >> 9;
            }
        }
        w->nsamples = to - from;
        DSP_FlushDataCache(out, (to - from) * 4);
        ndspChnWaveBufAdd(0, w);
        songAt = to;
        return;
    }
}
