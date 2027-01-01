// The running game's own lettering, window pieces and colours, read from its ROM, for the lower screen and the compendium.
// Included by game_app.c. Both games keep 256 tiles of 8x8 with 4 colours for their windows: letters first, in the order of
// their text codes, then pieces of frames. Game 2 also has bolder letters of 8x12 for speech.
static C3D_Tex skinTex, faceTex;
static bool skinReady, skinMade, faceMade;
static float sayZ = 0.9f;
static u16 skinPx[256 * 256];
// Colours as the games set them (15 bits, red lowest): frames, then game 1's white windows
static const u16 skinPal[2][2][4] = { { { 0, 0x0000, 0x1D07, 0x39EC }, { 0, 0x0000, 0x318C, 0x739C } }, { { 0, 0x14A4, 0x39AB, 0x0000 }, { 0, 0x0017, 0x0000, 0x739C } } };
static u16 rgba(int c) { return (c & 31) << 11 | (c >> 5 & 31) << 6 | (c >> 10 & 31) << 1 | 1; }
static u32 full(int c) { return C2D_Color32((c & 31) * 255 / 31, (c >> 5 & 31) * 255 / 31, (c >> 10 & 31) * 255 / 31, 255); }
static bool fillTex(C3D_Tex *tex, bool *made, const u16 *px, int w, int h) {
    if (!*made && !C3D_TexInit(tex, w, h, GPU_RGBA5551)) return false;
    *made = true;
    u16 *to = tex->data;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        int z = 0;
        for (int i = 0; i < 3; i++) z |= (x >> i & 1) << (2 * i) | (y >> i & 1) << (2 * i + 1);
        to[(y >> 3) * w * 8 + (x >> 3) * 64 + z] = px[y * w + x];
    }
    C3D_TexFlush(tex); C3D_TexSetFilter(tex, GPU_NEAREST, GPU_NEAREST);
    return true;
}
// The texture: letters to be coloured at 0,0; frames at 128,0; game 1's white windows at 128,128; bold letters at 0,128
static void loadSkin(void) {
    const u8 *rom = roms[game].data, *tiles = rom + (game ? 0x203000 : 0x80000);
    static const u8 extra[2][8] = { { 0x00, 0x62, 0x64, 0x08, 0x10, 0x26, 0x46, 0x00 }, { 0x00, 0x10, 0x10, 0x7C, 0x10, 0x10, 0x00, 0x00 } };   // % and +, which are missing
    memset(skinPx, 0, sizeof skinPx);
    for (int t = 0; t < 256; t++) for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) {
        int v = (tiles[t * 16 + y * 2] >> (7 - x) & 1) | (tiles[t * 16 + y * 2 + 1] >> (7 - x) & 1) << 1, at = (t / 16 * 8 + y) * 256 + t % 16 * 8 + x;
        if (t >= 254) v = extra[t - 254][y] >> (7 - x) & 1 ? 3 : 0;
        if (v == 3) skinPx[at] = 0xFFFF;
        if (v) { skinPx[at + 128] = rgba(skinPal[game][0][v]); skinPx[at + 128 * 256 + 128] = rgba(skinPal[game][1][v]); }
    }
    if (game) for (int c = 0; c < 96; c++) for (int y = 0; y < 12; y++) for (int x = 0; x < 8; x++)
        if (rom[0x7955F + c * 24 + y * 2 + 1] >> (7 - x) & 1) skinPx[(128 + c / 16 * 16 + y) * 256 + c % 16 * 8 + x] = 0xFFFF;
    skinReady = fillTex(&skinTex, &skinMade, skinPx, 256, 256);
}
static int codeOf(char c) {
    if (c >= '0' && c <= '9') return c - '0' + 1;
    if (c >= 'A' && c <= 'Z') return c - 'A' + 11;
    if (c >= 'a' && c <= 'z') return c - 'a' + 37;
    switch (c) {
    case ',': return 0x3F; case '%': return 254; case '+': return 255;
    case '.': return game ? 0x40 : 0x9B; case '!': return game ? 0x41 : 0x94; case '?': return game ? 0x42 : 0x95; case ':': return game ? 0x43 : 0x9A;
    case '\'': return game ? 0x45 : 0x99; case '-': return game ? 0x49 : 0x5A; case '/': return game ? 0x4D : 0x98; case '>': return game ? 0x47 : 0x97;
    case '(': return game ? 0x4E : 0x42; case ')': return game ? 0x4F : 0x43; }
    return -1;
}
static void piece(int x, int y, int w, int h, float px, float py, float z, float sx, float sy, const C2D_ImageTint *tint) {
    Tex3DS_SubTexture s = { w, h, x / 256.0f, 1 - y / 256.0f, (x + w) / 256.0f, 1 - (y + h) / 256.0f };
    C2D_Image img = { &skinTex, &s };
    C2D_DrawImageAt(img, px, py, z, tint, sx, sy);
}
enum { YEN = 1 };   // in a string: the yen sign, which only game 1 uses
// Letters are always whole pixels. bold: game 2's speech letters
static void say(const char *s, float x, float y, u32 colour, float across, bool bold) {
    C2D_ImageTint tint; C2D_PlainImageTint(&tint, colour, 1);
    bold = bold && game;
    x = (int)(x - strlen(s) * 8 * across + 0.5f); y = (int)(y + 0.5f);
    for (; *s; s++, x += 8) {
        int c = *s == YEN ? 0x5B : *s == 127 ? (game ? 0x4A : 0x5B) : codeOf(*s);   // 127: the money sign in a kept conversation
        if (*s == '<') { C2D_DrawTriangle(x + 1, y + 4, colour, x + 6, y, colour, x + 6, y + 8, colour, sayZ); continue; }
        if (*s == '>') { C2D_DrawTriangle(x + 7, y + (bold ? 6 : 4), colour, x + 2, y + (bold ? 2 : 0), colour, x + 2, y + (bold ? 10 : 8), colour, sayZ); continue; }
        if (c < 0) continue;
        if (bold && c < 96) piece(c % 16 * 8, 128 + c / 16 * 16, 8, 12, x, y, sayZ, 1, 1, &tint);
        else piece(c % 16 * 8, c / 16 * 8, 8, 8, x, y + (bold ? 3 : 0), sayZ, 1, 1, &tint);
    }
}
// A window: corner, side and top pieces round a filling. Pieces are turned over for the other sides.
static void edge(int sheet, int t, bool flipX, bool flipY, float x, float y, float w, float h) {
    int px = 128 + t % 16 * 8, py = (sheet ? 128 : 0) + t / 16 * 8;
    piece(px, py, 8, 8, x, y, 0.3f, flipX ? -w / 8 : w / 8, flipY ? -h / 8 : h / 8, NULL);
}
static void window(int sheet, const u8 *t, bool mirror, Box b, u32 fill) {   // t: top left, top, top right, left, right, bottom left, bottom, bottom right
    float r = b.x + b.w - 8, d = b.y + b.h - 8, w = b.w - 16, h = b.h - 16;
    C2D_DrawRectSolid(b.x + 4, b.y + 4, 0.2f, b.w - 8, b.h - 8, fill);
    edge(sheet, t[0], false, false, b.x, b.y, 8, 8); edge(sheet, t[1], false, false, b.x + 8, b.y, w, 8); edge(sheet, t[2], mirror, false, r, b.y, 8, 8);
    edge(sheet, t[3], false, false, b.x, b.y + 8, 8, h); edge(sheet, t[4], mirror, false, r, b.y + 8, 8, h);
    edge(sheet, t[5], false, mirror, b.x, d, 8, 8); edge(sheet, t[6], false, mirror, b.x + 8, d, w, 8); edge(sheet, t[7], mirror, mirror, r, d, 8, 8);
}
static const u8 whiteWindow[8] = { 0xD8, 0xD9, 0xD8, 0xDA, 0xDA, 0xD8, 0xD9, 0xD8 }, card[8] = { 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE };
static u32 skinBack(void) { return full(skinPal[game][0][game ? 1 : 2]); }
static void bar(float x, float y, float w, float h, float z) {   // what is chosen: game 1's blue bar, game 2's red outline
    if (game) {
        const u32 red = C2D_Color32(214, 0, 16, 255);
        C2D_DrawRectSolid(x, y, z, w, 1, red); C2D_DrawRectSolid(x, y + h - 1, z, w, 1, red); C2D_DrawRectSolid(x, y, z, 1, h, red); C2D_DrawRectSolid(x + w - 1, y, z, 1, h, red);
    } else {
        const u32 deep = C2D_Color32(0, 0, 40, 255), light = C2D_Color32(24, 112, 224, 255);
        C2D_DrawRectangle(x, y, z, w, h / 2, deep, deep, light, light); C2D_DrawRectangle(x, y + h / 2, z, w, h / 2, light, light, deep, deep);
    }
}
static void blackWindow(Box b) {   // for lists and text: a white line round black, in both games
    if (!game) { window(1, whiteWindow, true, b, C2D_Color32(0, 0, 0, 255)); return; }
    C2D_DrawRectSolid(b.x, b.y, 0.2f, b.w, b.h, C2D_Color32(0, 0, 0, 255)); C2D_DrawRectSolid(b.x + 1, b.y + 1, 0.21f, b.w - 2, b.h - 2, full(0x739C));
    C2D_DrawRectSolid(b.x + 2, b.y + 2, 0.22f, b.w - 4, b.h - 4, C2D_Color32(0, 0, 0, 255));
}
static void skinFrame(Box b, bool lit) {
    if (!game) { blackWindow(b); if (lit) bar(b.x + 4, b.y + 4, b.w - 8, b.h - 8, 0.25f); return; }
    if (b.h < 24) { C2D_DrawRectSolid(b.x, b.y, 0.2f, b.w, b.h, C2D_Color32(0, 0, 0, 255)); C2D_DrawRectSolid(b.x + 1, b.y + 1, 0.21f, b.w - 2, b.h - 2, full(0x39AB)); C2D_DrawRectSolid(b.x + 2, b.y + 2, 0.22f, b.w - 3, b.h - 3, skinBack()); }
    else window(0, card, false, b, skinBack());
    if (lit) bar(b.x + 2, b.y + 2, b.w - 4, b.h - 4, 0.4f);
}
// The portraits: sdmc:/3ds/twinrun/demons.bin, made by tools/demons/make.sh. For each demon 32 colours and 80x92 bytes
enum { FACE_W = 80, FACE_H = 92, FACE = 64 + FACE_W * FACE_H };
static bool face(int id, float x, float y, float z) {   // false without the file
    static int shown = -1; static bool good; static u16 px[128 * 128];
    int at = game * 255 + id, want = game * 1024 + id;   // want: also different for the demons of SMT if... and the GBA versions
    if (want != shown && id > 255) { shown = want; good = game_extra_face(id, px) && fillTex(&faceTex, &faceMade, px, 128, 128); }
    else if (want != shown) {
        static u8 raw[FACE]; FILE *f = fopen(DIR_ "demons.bin", "rb");
        shown = want; good = f && fseek(f, at * (long)FACE, SEEK_SET) == 0 && fread(raw, 1, FACE, f) == FACE;
        if (f) fclose(f);
        if (good) for (int i = 0; i < FACE_W * FACE_H; i++) { int c = raw[64 + i] & 31; px[i / FACE_W * 128 + i % FACE_W] = raw[c * 2] | raw[c * 2 + 1] << 8; }
        if (good) good = fillTex(&faceTex, &faceMade, px, 128, 128);
    }
    if (!good) return false;
    Tex3DS_SubTexture s = { FACE_W, FACE_H, 0, 1, FACE_W / 128.0f, 1 - FACE_H / 128.0f };
    C2D_Image img = { &faceTex, &s };
    C2D_DrawImageAt(img, x, y, z, NULL, 1, 1);
    return true;
}
