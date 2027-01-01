// The dungeon in real 3D. The game keeps running underneath and says where the player is; this draws the squares around from the
// map in the player's ROM, with textures made from the graphics the game has loaded (core/scene.inc).
// The camera stands 0.75 squares behind the middle of the player's square. A wall is drawn only if both the camera and the
// player are on its front side, so nothing gets between them. No depth buffer: the squares are drawn from the furthest to the nearest.
extern const u8 scene_shbin[]; extern const u32 scene_shbin_size;   // scene.v.pica, see build_app.sh
enum { SC_WIDE = 512, SC_TALL = 128, SC_FAR = 7, SC_MOST = 16000 };
#define SC_EYE 1.25f              /* from the camera to the wall ahead */
#define SC_FLOOR (23 / 128.0f)
typedef struct { float x, y, z, u, v, dark, one, two; } ScVertex;   // one, two: how much of the drawings for one and two squares away (game 2)
static const signed char sideX[4] = { 0, 1, 0, -1 }, sideY[4] = { -1, 0, 1, 0 };
static struct {
    bool ready, on; int fresh; DVLB_s *code; shaderProgram_s program; int uniform;
    C3D_Tex tex, away[2], mistTex; bool mist; u16 *mistPaint; int boards, top, rows, overDoor, opens, beams; float roof, fade; u16 *paint; ScVertex *vertex; int count, start;
    float shade[5]; bool glow, bent, lamps, planks; float slide; int doorX, doorY, doorSide; int white; u32 door; C3D_Tex bendTex; C3D_RenderTarget *bend;   // how much of the fog there is at each square; the fog is white; the rows are shifted
    int graphics, colours, steps, wasX, wasY, bump;
    float x, y, angle, aimX, aimY, aimAngle;   // the camera's square and direction (quarter turns), and where they are going
} sc;
static void sceneInit(void) {
    sc.vertex = linearAlloc(SC_MOST * sizeof(ScVertex)); sc.paint = linearAlloc(SC_WIDE * SC_TALL * 2 * 3);
    sc.mistPaint = linearAlloc(256 * 128 * 2); if (!sc.mistPaint) return;
    memset(sc.mistPaint, 0, 256 * 128 * 2);
    if (!sc.vertex || !sc.paint || !C3D_TexInit(&sc.tex, SC_WIDE, SC_TALL, GPU_RGBA5551)) return;
    if (!C3D_TexInit(&sc.away[0], SC_WIDE, SC_TALL, GPU_RGBA5551) || !C3D_TexInit(&sc.away[1], SC_WIDE, SC_TALL, GPU_RGBA5551) || !C3D_TexInit(&sc.mistTex, 256, 128, GPU_RGBA5551)) return;
    C3D_Tex *all[4] = { &sc.tex, &sc.away[0], &sc.away[1], &sc.mistTex };
    for (int i = 0; i < 4; i++) { C3D_TexSetFilter(all[i], GPU_NEAREST, i < 3 ? GPU_LINEAR : GPU_NEAREST); C3D_TexSetWrap(all[i], GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE); }
    sc.code = DVLB_ParseFile((u32 *)scene_shbin, scene_shbin_size);
    if (!sc.code) return;
    shaderProgramInit(&sc.program); shaderProgramSetVsh(&sc.program, &sc.code->DVLE[0]);
    sc.uniform = shaderInstanceGetUniformLocation(sc.program.vertexShader, "projection"); sc.graphics = sc.colours = -1;
    sc.ready = true;
    if (C3D_TexInitVRAM(&sc.bendTex, 512, 256, GPU_RGB8)) { C3D_TexSetFilter(&sc.bendTex, GPU_NEAREST, GPU_NEAREST); sc.bend = C3D_RenderTargetCreateFromTex(&sc.bendTex, GPU_TEXFACE_2D, 0, -1); }
}
// The fog at the far side of each square, from the brightness of the game's own walls at those distances, half a square further on
// because a whole square ahead has the darker tiles. After four squares there is nothing but fog.
static void sceneFog(void) {
    int l[4]; float k[4] = { 0, 0.17f, 0.35f, 0.52f };
    game_scene_light(l); sc.glow = !sc.planks && l[0] > 300 && l[2] > l[0];
    float most = l[3] * 1.08f + 1; int white = (int)(most * 255 / 9300); sc.white = !sc.glow ? 0 : white > 255 ? 255 : white;
    if (l[0] > 300) for (int i = 1; i < 4; i++) { float v = sc.glow ? (l[i] - l[0]) / (most - l[0]) : 1 - (float)l[i] / l[0]; if (v >= k[i - 1] && v <= 1) k[i] = v; else k[i] = k[i - 1]; }
    for (int i = 0; i < 4; i++) sc.shade[i] = k[i];
    sc.fade = l[1] > 0 && l[2] < l[1] ? 1 - (float)l[2] / l[1] : 0;
}
static void sceneDoors(void) {   // in the areas full of light: marks the dark inside of doorways (no alpha) and takes the ceiling's colour for it
    if (!sc.glow) return;
    u32 c = sc.paint[80 * SC_WIDE + 64]; sc.door = (c >> 11 & 31) * 255 / 31 | (c >> 6 & 31) * 255 / 31 << 8 | (c >> 1 & 31) * 255 / 31 << 16;
    for (int y = 0; y < 66; y++) for (int x = 0; x < 128; x++) { u16 *p = &sc.paint[y * SC_WIDE + 384 + x]; if ((*p >> 11 & 31) + (*p >> 6 & 31) + (*p >> 1 & 31) < 18) *p &= ~1; }
}
static float fogAt(float s, bool far) {   // s: squares beyond the wall right ahead
    if (s <= 0) return 0;
    const float *k = sc.shade; float at[7] = { 0, (k[1] + k[2]) / 2, (k[2] + k[3]) / 2, 1, 1, 1, 1 };
    if (far) { at[1] = k[1]; at[2] = k[2]; at[3] = k[3]; at[4] = k[3] + (1 - k[3]) * 0.35f; at[5] = k[3] + (1 - k[3]) * 0.7f; }
    int i = (int)s; return i >= 6 ? 1 : at[i] + (at[i + 1] - at[i]) * (s - i);
}
static void sceneForget(void) { sc.graphics = sc.colours = -1; sc.on = false; }   // the game was replaced by a saved one
static float towards(float a, float b, float by) { return a < b ? (a + by < b ? a + by : b) : (a - by > b ? a - by : b); }
// Follows the game by this many of its frames. The original takes 24 frames for a step and about as long for a turn.
static void sceneMove(int frames) {
    GameScene s; bool was = sc.on;
    sc.on = sc.ready && game_scene(&s);
    if (!sc.on) return;
    sc.lamps = s.lamps; sc.planks = s.planks;  sc.boards = s.boards; sc.mist = s.mist; sc.beams = s.beams;
    sc.top = s.top; sc.rows = s.end - s.top + 1; sc.roof = s.tall / 128.0f;
    sc.bent = false; if (sc.bend) for (int y = 7; y < 119; y++) if (game_scene_bend()[y] != 248) sc.bent = true;
    if (sc.graphics != s.graphics) { sc.graphics = s.graphics; game_scene_numbers();  game_scene(&s); sc.overDoor = s.door - s.top; sc.opens = s.opens; sc.colours = -1; }
    if (sc.colours != s.colours) {
        int some = sc.colours == -1 || !s.planks ? -1 : game_scene_touch(sc.paint); sc.colours = s.colours;
        if (some >= 0) sc.fresh |= some; else { for (int i = 0; i < (s.planks ? 3 : 1); i++) game_scene_texture(sc.paint + i * SC_WIDE * SC_TALL, i); sc.fresh = 7; sceneFog(); sceneDoors(); }
    }
    float turn = s.dir - sc.aimAngle; while (turn > 2) turn -= 4; while (turn < -2) turn += 4;
    if (turn == -2) turn = 2;
    sc.aimAngle += turn;
    static int cut; bool jump = s.cut != cut; cut = s.cut;   // into a room together with who is in it
    if (!was || jump || abs(s.x - sc.wasX) + abs(s.y - sc.wasY) > 1) { sc.x = s.x; sc.y = s.y; sc.angle = sc.aimAngle; sc.bump = 0; }   // just arrived
    if (s.steps != sc.steps) { sc.steps = s.steps; sc.bump = 1; }
    if (s.x != sc.wasX || s.y != sc.wasY) {
        sc.bump = 0; sc.slide = 0;
        for (int k = 0; k < 4; k++) if (sc.planks && was && s.x == sc.wasX + sideX[k] && s.y == sc.wasY + sideY[k] && game_scene_wall(sc.wasX, sc.wasY, k) == 3) { sc.slide = 0.01f; sc.doorX = sc.wasX; sc.doorY = sc.wasY; sc.doorSide = k; }
    }
    sc.wasX = s.x; sc.wasY = s.y; sc.aimX = s.x; sc.aimY = s.y;
    if (s.near) { sc.aimX += 0.4f * sideX[s.dir]; sc.aimY += 0.4f * sideY[s.dir]; sc.bump = 0; }   // in a doorway: what is behind it comes next
    float pace = sc.planks ? 21.0f : 24.0f, walk = frames / (fabsf(sc.x - sc.aimX) + fabsf(sc.y - sc.aimY) > 1.01f ? pace * 0.75f : pace);   // a little faster when behind; game 2 walks faster and turns slower
    sc.x = towards(sc.x, sc.aimX, walk); sc.y = towards(sc.y, sc.aimY, walk);
    if (sc.slide && ((sc.slide += frames) > 90 || (!s.busy && sc.x == sc.aimX && sc.y == sc.aimY))) sc.slide = 0;
    sc.angle = towards(sc.angle, sc.aimAngle, frames / (sc.planks ? 27.0f : 24.0f));
    if (sc.bump && (sc.bump += frames) > 24) sc.bump = 0;                // nothing for 6 frames, as a step has moved on by then
    if (sc.angle > 8) { sc.angle -= 8; sc.aimAngle -= 8; } if (sc.angle < -8) { sc.angle += 8; sc.aimAngle += 8; }
}
static bool scFar;   // the draw distance is increased
static float scSin, scCos, scX, scY;   // the camera: scX, scY its place on the map
static void scPut(float x, float z, float y, float u, float v) {   // x east, z south, y down from the eye
    if (sc.count >= SC_MOST) return;
    ScVertex *p = &sc.vertex[sc.count++];
    float dx = x - scX, dz = z - scY;
    p->x = dx * scCos + dz * scSin; p->z = dx * scSin - dz * scCos; p->y = y; p->u = u; p->v = v;
    float s = p->z - SC_EYE;
    if (!sc.planks) { p->dark = fogAt(s, scFar); p->one = p->two = 0; return; }
    // game 2: blends into the drawings for one and for two squares away, and only then into the dark
    p->one = s < 0 ? 0 : s > 1 ? 1 : s; p->two = s < 1 ? 0 : s > 2 ? 1 : s - 1;
    p->dark = s <= 2 ? 0 : s < 3 ? (s - 2) * sc.fade : scFar ? sc.fade + (1 - sc.fade) * (s > 6 ? 1 : (s - 3) / 3) : s > 4 ? 1 : sc.fade + (1 - sc.fade) * (s - 3);
}
static float scU(int kind, float x) { return (kind * 128 + x) / SC_WIDE; }
static float scV(float y) { return 1 - y / SC_TALL; }
// Game 2: a floor or ceiling square whose colour depends only on how far away it is, from the strips at the bottom of the texture
static void scPlain(float x, float z, float y, int row) {
    static const signed char at[6][2] = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 0 }, { 1, 1 }, { 0, 1 } };
    for (int i = 0; i < 6; i++) { if (sc.count >= SC_MOST) return; scPut(x + at[i][0], z + at[i][1], y, 0, scV(row + 3)); ScVertex *p = &sc.vertex[sc.count - 1]; p->u = (p->z + 1) / 8; p->dark = p->one = p->two = 0; }
}
// Part of a wall: columns a to b (0-128) and rows t to w of it show columns u to u2 and rows v to v2 of the texture; black: nothing
typedef struct { float x, y, rx, ry; int kind; } ScWall;
static void scPatch(const ScWall *q, float a, float b, float t, float w, float u, float u2, float v, float v2, bool black) {
    if (b - a < 0.05f || w - t < 0.05f) return;
    float ax = q->x + q->rx * a / 64, ay = q->y + q->ry * a / 64, bx = q->x + q->rx * b / 64, by = q->y + q->ry * b / 64, top = (sc.top + t - 65) / 128, end = (sc.top + w - 65) / 128;
    float u0 = scU(q->kind, u + 0.25f), u1 = scU(q->kind, u2 - 0.25f), v0 = scV(v + 0.25f), v1 = scV(v2 - 0.25f); int from = sc.count;
    scPut(ax, ay, top, u0, v0); scPut(bx, by, top, u1, v0); scPut(bx, by, end, u1, v1);
    scPut(ax, ay, top, u0, v0); scPut(bx, by, end, u1, v1); scPut(ax, ay, end, u0, v1);
    if (black) for (int i = from; i < sc.count; i++) sc.vertex[i].dark = 1;
}
static float upTo(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
// Game 2: a doorway while the player walks through. Each style opens in its own way; the frame stays.
static void scDoorway(const ScWall *q) {
    const float over = sc.overDoor, all = sc.rows, foot = 88 - sc.top, high = foot - over; float t = sc.slide, g = upTo(t / 12) * 32;
    scPatch(q, 32, 96, over, foot, 32, 96, over, foot, true);
    scPatch(q, 0, 32, 0, all, 0, 32, 0, all, false); scPatch(q, 96, 128, 0, all, 96, 128, 0, all, false); scPatch(q, 32, 96, 0, over, 32, 96, 0, over, false);
    if (sc.opens == 1) {          // the wooden buildings: the halves go aside and back
        float low = foot - high * 0.55f * g / 32; scPatch(q, 32, 64 - g, over, low, 32 + g, 64, over, foot, false); scPatch(q, 64 + g, 96, over, low, 64, 96 - g, over, foot, false);
    } else if (sc.opens == 2) {   // fences: they move in front of them
        g = upTo(t / 16) * 28; scPatch(q, 32 - g, 64 - g, over, foot, 32, 64, over, foot, false); scPatch(q, 64 + g, 96 + g, over, foot, 64, 96, over, foot, false);
    } else if (sc.opens == 3) {   // folds to the left
        scPatch(q, 32, 96 - g * 2, over, foot, 32, 96, over, foot, false);
    } else if (sc.opens == 4) {   // up, the right half first
        float r = upTo(t / 9) * high, l = upTo((t - 5) / 10) * high;
        scPatch(q, 32, 64, over, foot - l, 32, 64, over + l, foot, false); scPatch(q, 64, 96, over, foot - r, 64, 96, over + r, foot, false);
    } else if (sc.opens == 5) {   // up
        float r = g / 32 * high; scPatch(q, 32, 96, over, foot - r, 32, 96, over + r, foot, false);
    } else {                      // into the wall on both sides
        scPatch(q, 32, 64 - g, over, foot, 32 + g, 64, over, foot, false); scPatch(q, 64 + g, 96, over, foot, 64, 96 - g, over, foot, false);
    }
}
static void scSquare(int cx, int cy, float heroX, float heroY, bool planes, bool walls) {
    const float mx = cx + 0.5f, my = cy + 0.5f;
    int kinds[4]; for (int s = 0; s < 4; s++) if ((kinds[s] = game_scene_wall(cx, cy, s)) < 0) return;
    if (planes) for (int part = 0; part < 2; part++) {   // the ceiling and the floor: plain, then along each wall what the game has there, up to the middle
        float y = part ? SC_FLOOR : -sc.roof, top = part ? !sc.planks && sc.roof > 0.4f ? 104 : 92 : 68, v0 = scV(top + 0.5f), v1 = scV(top + 23.5f);
        if (sc.planks && (sc.boards == 0 || (sc.boards == 2 && part))) { scPlain(cx, cy, y, part ? 116 : 122); continue; }
        if (sc.planks) {   // boards that lie the same way in the whole building, from both edges to the middle; caves have only a ceiling of this kind, the place of flesh both
            const int look = 0;
            for (int s = 0; s < 4; s++) {
                float x0 = mx + (s & 1 ? 0 : -0.5f), x1 = x0 + 0.5f, e = my + (s & 2 ? 0.5f : -0.5f), u0 = scU(look, s & 1 ? 64 : 0.5f), u1 = scU(look, s & 1 ? 127.5f : 64);
                scPut(x0, e, y, u0, v0); scPut(x1, e, y, u1, v0); scPut(x1, my, y, u1, v1);
                scPut(x0, e, y, u0, v0); scPut(x1, my, y, u1, v1); scPut(x0, my, y, u0, v1);
                if (sc.boards > 1) for (int i = 1; i <= 6; i++) {   // rock and flesh darken sooner than walls: from 0.75 squares before the eye
                    ScVertex *p = &sc.vertex[sc.count - i]; p->one = p->z < 0.75f ? 0 : p->z > 1.25f ? 1 : (p->z - 0.75f) * 2; p->two = p->z < 1.25f ? 0 : p->z > 2.25f ? 1 : p->z - 1.25f; p->dark = p->z < 2.25f ? 0 : p->z > (scFar ? 7.25f : 4.25f) ? 1 : (p->z - 2.25f) / (scFar ? 5 : 2);
                }
            }
            continue;
        }
        // In quarters, so that the light changes evenly.
        for (int s = 0; s < 4; s++) {
            float fx = sideX[s] * 0.5f, fy = sideY[s] * 0.5f, rx = -fy, ry = fx;
            scPut(mx + fx - rx, my + fy - ry, y, scU(0, 0.5f), v0); scPut(mx + fx + rx, my + fy + ry, y, scU(0, 127.5f), v0); scPut(mx, my, y, scU(0, 64), v1);
        }
        for (int s = 0; s < 4; s++) {
            int kind = kinds[s]; if (kind < 1 || (!part && sc.roof > 0.4f)) continue;
            float fx = sideX[s] * 0.5f, fy = sideY[s] * 0.5f, rx = -fy, ry = fx;
            // At an end with another wall it narrows, otherwise it goes straight on.
            float h = sc.lamps ? 0.5f : 0.2f, l = kinds[(s + 3) & 3] > 0 ? 1 - h * 2 : 1, r = kinds[(s + 1) & 3] > 0 ? 1 - h * 2 : 1;   // how far in it reaches; without lamps the trim is on the wall
            float ix = mx + fx * (1 - h * 2), iy = my + fy * (1 - h * 2);
            float ax = mx + fx - rx, ay = my + fy - ry, bx = mx + fx + rx, by = my + fy + ry, cx1 = ix + rx * r, cy1 = iy + ry * r, dx1 = ix - rx * l, dy1 = iy - ry * l;
            float ua = scU(kind, 0.5f), ub = scU(kind, 127.5f), uc = scU(kind, 64 + 63.5f * r), ud = scU(kind, 64 - 63.5f * l);
            scPut(ax, ay, y, ua, v0); scPut(bx, by, y, ub, v0); scPut(cx1, cy1, y, uc, v1);
            if (l + r > 0) { scPut(ax, ay, y, ua, v0); scPut(cx1, cy1, y, uc, v1); scPut(dx1, dy1, y, ud, v1); }
        }
    }
    if (walls) for (int s = 0; s < 4; s++) {
        int kind = game_scene_wall(cx, cy, s); if (kind < 1 && !sc.beams) continue;
        float fx = sideX[s] * 0.5f, fy = sideY[s] * 0.5f, rx = -fy, ry = fx, wx = mx + fx, wy = my + fy;
        bool open = sc.slide && kind == 3 && cx == sc.doorX && cy == sc.doorY && s == sc.doorSide;   // stays until the game has the next view ready
        if ((wx - scX) * fx + (wy - scY) * fy <= 0.0f || (!open && (wx - heroX) * fx + (wy - heroY) * fy <= 0.0f)) continue;
        if (kind < 1) { ScWall q = { wx - rx, wy - ry, rx, ry, 1 }; float t = 22 - sc.top; scPatch(&q, 0, 128, t, t + sc.beams, 0, 128, t, t + sc.beams, false); continue; }   // a beam: the upper edge of a wall
        if (open) { ScWall q = { wx - rx, wy - ry, rx, ry, kind }; scDoorway(&q); continue; }
        float x0 = wx - rx, y0 = wy - ry, x1 = wx + rx, y1 = wy + ry, u0 = scU(kind, 0.25f), u1 = scU(kind, 127.75f), v0 = scV(0.25f), v1 = scV(sc.rows - 0.25f), high = (sc.top - 65) / 128.0f, low = high + sc.rows / 128.0f;
        scPut(x0, y0, high, u0, v0); scPut(x1, y1, high, u1, v0); scPut(x1, y1, low, u1, v1);
        scPut(x0, y0, high, u0, v0); scPut(x1, y1, low, u1, v1); scPut(x0, y0, low, u0, v1);
    }
}
static void sceneUpload(u16 *from, C3D_Tex *to, int wide, int tall) {
    C3D_SyncDisplayTransfer((u32 *)from, GX_BUFFER_DIM(wide, tall), (u32 *)to->data, GX_BUFFER_DIM(wide, tall),
        GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(1) | GX_TRANSFER_RAW_COPY(0) | GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGB5A1) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB5A1) | GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO));
}
// Works out the squares in sight. Once per picture; both eyes use the same.
static void sceneBuild(void) {
    if (!sc.on) return;
    scFar = option[DISTANCE];
    if (sc.mist && sc.on) {
        memcpy(sc.mistPaint, game_scene_mist(), 256 * 112 * 2); GSPGPU_FlushDataCache(sc.mistPaint, 256 * 128 * 2);
        sceneUpload(sc.mistPaint, &sc.mistTex, 256, 128);
    }
    if (sc.fresh) {
        GSPGPU_FlushDataCache(sc.paint, SC_WIDE * SC_TALL * 2 * 3);   // fresh: a bit for each texture
        if (sc.fresh & 1) sceneUpload(sc.paint, &sc.tex, SC_WIDE, SC_TALL);
        if (sc.planks) for (int i = 0; i < 2; i++) if (sc.fresh >> (i + 1) & 1) sceneUpload(sc.paint + (i + 1) * SC_WIDE * SC_TALL, &sc.away[i], SC_WIDE, SC_TALL);
        sc.fresh = 0;
    }
    float a = sc.angle * (float)M_PI / 2, lurch = sc.bump > 6 ? 0.22f * sinf((sc.bump - 6) * (float)M_PI / 18) : 0;
    scSin = sinf(a); scCos = cosf(a);
    float heroX = sc.x + 0.5f + scSin * lurch, heroY = sc.y + 0.5f - scCos * lurch;
    scX = heroX - scSin * (SC_EYE - 0.5f); scY = heroY + scCos * (SC_EYE - 0.5f);
    // from the player's square through every opening
    enum { N = SC_FAR * 2 + 1 };
    static u8 seen[N][N]; static struct { s16 x, y; float far; } list[N * N]; int n = 0, ox = sc.wasX - SC_FAR, oy = sc.wasY - SC_FAR;
    memset(seen, 0, sizeof seen);
    int first[3][2] = { { sc.wasX, sc.wasY }, { (int)floorf(sc.x), (int)floorf(sc.y) }, { (int)ceilf(sc.x), (int)ceilf(sc.y) } };
    for (int i = 0; i < 3; i++) { int x = first[i][0] - ox, y = first[i][1] - oy; if (x >= 0 && y >= 0 && x < N && y < N && !seen[y][x]) { seen[y][x] = 1; list[n].x = first[i][0]; list[n++].y = first[i][1]; } }
    for (int i = 0; i < n; i++) for (int s = 0; s < 4; s++) {
        int x = list[i].x + sideX[s], y = list[i].y + sideY[s], gx = x - ox, gy = y - oy;
        if (game_scene_wall(list[i].x, list[i].y, s) != 0 || gx < 0 || gy < 0 || gx >= N || gy >= N || seen[gy][gx]) continue;
        float dx = x + 0.5f - scX, dy = y + 0.5f - scY, ahead = dx * scSin - dy * scCos, aside = fabsf(dx * scCos + dy * scSin);
        if (ahead < -0.8f || (!scFar && ahead > SC_EYE + 3.6f) || aside > ahead * 0.8f + 1.7f) continue;                              // out of sight, or black
        seen[gy][gx] = 1; list[n].x = x; list[n++].y = y;
    }
    for (int i = 0; i < n; i++) { float dx = list[i].x + 0.5f - scX, dy = list[i].y + 0.5f - scY; list[i].far = dx * dx + dy * dy; }
    sc.count = sc.start = sc.start ? 0 : SC_MOST / 2;   // two halves in turn, as the GPU may still read the last one
    int first0 = sc.count;
    if (sc.glow) for (int i = 0; i < 6; i++) {   // light at the end instead of darkness
        ScVertex *p = &sc.vertex[sc.count++]; p->x = i == 0 || i == 3 || i == 5 ? -30 : 30; p->y = i < 2 || i == 3 ? -30 : 30; p->z = 11; p->u = p->v = 0; p->dark = 1; p->one = p->two = 0;
    }
    // Game 2: first every floor and ceiling, as the feet of walls reach over the floor beside them
    if (sc.planks) for (int i = 0; i < n; i++) if (sc.count - first0 < SC_MOST / 2 - 96) scSquare(list[i].x, list[i].y, heroX, heroY, true, false);
    for (int left = n; left > 0; left--) {
        int m = 0; for (int i = 1; i < left; i++) if (list[i].far > list[m].far) m = i;
        if (sc.count - first0 < SC_MOST / 2 - 96) scSquare(list[m].x, list[m].y, heroX, heroY, !sc.planks, true);
        list[m] = list[left - 1];
    }
    if (sc.glow) for (int i = first0; i + 2 < sc.count; i += 3) {   // what is lost in the light has no doorways either
        ScVertex *p = &sc.vertex[i]; if (p[0].dark > 0.995f && p[1].dark > 0.995f && p[2].dark > 0.995f) for (int k = 0; k < 3; k++) p[k].u = p[k].v = 0;
    }
    sc.count -= first0; GSPGPU_FlushDataCache(sc.vertex + first0, sc.count * sizeof(ScVertex));
}
// Into the big picture (512x512, two pixels for one), rows 7-118 of the game's.
// low: into the texture for the bent view, 512x256, and otherwise into the big picture.
static void scenePaint(float slider, int eye, int light, bool low) {
    if (!sc.on || !sc.count) return;
    C2D_Flush();
    const float n = 0.25f, f = 12.0f, px = 2 * SC_EYE;   // px: half the picture is 128 wide, a square at distance 1 is 128 * SC_EYE
    const float side = slider * 0.022f * (eye == 0 ? -1.0f : 1.0f), screen = 0.85f;   // at this distance things are level with the screen
    C3D_Mtx m; memset(&m, 0, sizeof m);
    const float sx = px / 2, a = n / (f - n);
    m.r[0].x = sx; m.r[0].z = sx * side / screen; m.r[0].w = -sx * side;                     // moves the eye and turns the picture back
    m.r[1].y = -sx; m.r[1].z = 1 - 72 / 128.0f;
    if (low) { m.r[1].y *= 2; m.r[1].z = m.r[1].z * 2 - 1; }   // the upper half of the big picture
    m.r[2].z = a; m.r[2].w = -f * a; m.r[3].z = 1;
    C3D_BindProgram(&sc.program);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, sc.uniform, &m);
    C3D_AttrInfo *at = C3D_GetAttrInfo(); AttrInfo_Init(at); AttrInfo_AddLoader(at, 0, GPU_FLOAT, 3); AttrInfo_AddLoader(at, 1, GPU_FLOAT, 2); AttrInfo_AddLoader(at, 2, GPU_FLOAT, 3);
    C3D_BufInfo *bu = C3D_GetBufInfo(); BufInfo_Init(bu); BufInfo_Add(bu, sc.vertex + sc.start, sizeof(ScVertex), 3, 0x210);
    C3D_TexBind(0, &sc.tex);
    int st = 0; C3D_TexEnv *e; u32 l = light * 255 / 15;
    if (sc.glow) {   // what each thing fades to: white, but the dark of a doorway to the colour of the ceiling
        e = C3D_GetTexEnv(st++); C3D_TexEnvInit(e); C3D_TexEnvSrc(e, C3D_Both, GPU_CONSTANT, 0, 0); C3D_TexEnvFunc(e, C3D_Both, GPU_REPLACE); C3D_TexEnvColor(e, 0xFF000000 | sc.door);
        e = C3D_GetTexEnv(st++); C3D_TexEnvInit(e); C3D_TexEnvSrc(e, C3D_RGB, GPU_CONSTANT, GPU_PREVIOUS, GPU_TEXTURE0); C3D_TexEnvOpRgb(e, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_ALPHA); C3D_TexEnvFunc(e, C3D_RGB, GPU_INTERPOLATE); C3D_TexEnvColor(e, 0xFF000000 | sc.white * 0x10101);
    }
    if (sc.planks) {   // game 2: near, then the drawings for one and two squares away, then black
        static const GPU_TEVOP_RGB part[3] = { GPU_TEVOP_RGB_SRC_G, GPU_TEVOP_RGB_SRC_B, GPU_TEVOP_RGB_SRC_R };
        C3D_TexBind(1, &sc.away[0]); C3D_TexBind(2, &sc.away[1]);
        for (int i = 0; i < 3; i++) {
            e = C3D_GetTexEnv(st++); C3D_TexEnvInit(e);
            C3D_TexEnvSrc(e, C3D_RGB, i == 0 ? GPU_TEXTURE1 : i == 1 ? GPU_TEXTURE2 : GPU_CONSTANT, i == 0 ? GPU_TEXTURE0 : GPU_PREVIOUS, GPU_PRIMARY_COLOR); C3D_TexEnvOpRgb(e, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_COLOR, part[i]); C3D_TexEnvFunc(e, C3D_RGB, GPU_INTERPOLATE);
            if (i < 2) { C3D_TexEnvSrc(e, C3D_Alpha, i == 0 ? GPU_TEXTURE1 : GPU_TEXTURE2, i == 0 ? GPU_TEXTURE0 : GPU_PREVIOUS, GPU_PRIMARY_COLOR); C3D_TexEnvOpAlpha(e, GPU_TEVOP_A_SRC_ALPHA, GPU_TEVOP_A_SRC_ALPHA, i == 0 ? GPU_TEVOP_A_SRC_G : GPU_TEVOP_A_SRC_B); C3D_TexEnvFunc(e, C3D_Alpha, GPU_INTERPOLATE); }
            else { C3D_TexEnvSrc(e, C3D_Alpha, GPU_PREVIOUS, 0, 0); C3D_TexEnvFunc(e, C3D_Alpha, GPU_REPLACE); }
            C3D_TexEnvColor(e, 0xFF000000);
        }
    } else {
    e = C3D_GetTexEnv(st++); C3D_TexEnvInit(e);
    C3D_TexEnvSrc(e, C3D_RGB, sc.glow ? GPU_PREVIOUS : GPU_CONSTANT, GPU_TEXTURE0, GPU_PRIMARY_COLOR); C3D_TexEnvOpRgb(e, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_R); C3D_TexEnvFunc(e, C3D_RGB, GPU_INTERPOLATE);
    C3D_TexEnvSrc(e, C3D_Alpha, GPU_CONSTANT, 0, 0); C3D_TexEnvFunc(e, C3D_Alpha, GPU_REPLACE);
    C3D_TexEnvColor(e, 0xFF000000 | sc.white * 0x10101);
    }
    e = C3D_GetTexEnv(st++); C3D_TexEnvInit(e); C3D_TexEnvSrc(e, C3D_Both, GPU_PREVIOUS, GPU_CONSTANT, 0); C3D_TexEnvFunc(e, C3D_Both, GPU_MODULATE); C3D_TexEnvColor(e, 0xFF000000 | l << 16 | l << 8 | l);
    for (int i = st; i < 6; i++) C3D_TexEnvInit(C3D_GetTexEnv(i));
    C3D_CullFace(GPU_CULL_NONE);
    int tall = low ? 256 : 512; C3D_SetScissor(GPU_SCISSOR_NORMAL, 0, tall - 119 * 2, 512, tall - 7 * 2);
    if (sc.planks) C3D_AlphaTest(true, GPU_GREATER, 80);   // around lamps and the feet of pillars there is nothing
    C3D_DrawArrays(GPU_TRIANGLES, 0, sc.count);
    C3D_AlphaTest(false, GPU_ALWAYS, 0);
    // Pictures 1 and 2 stay in place: nothing after this reads them. C3D_TexBind(n, NULL) crashes a real 3DS (the emulator lets it pass).
    C3D_SetScissor(GPU_SCISSOR_DISABLE, 0, 0, 0, 0);
    C2D_Prepare();
}
// The dream at the start bends its corridors by moving each row of the screen; the 3D view is bent the same way.
static void sceneDraw(C3D_RenderTarget *to, float slider, int eye, int light) {
    if (!sc.on || !sc.count) return;
    if (!sc.bent || !sc.bend) {
        scenePaint(slider, eye, light, false);
        if (sc.mist) {   // half and half over everything, as the original does
            Tex3DS_SubTexture sub = { 256, 112, 0.0f, 1.0f, 1.0f, 1.0f - 112 / 128.0f }; C2D_Image img = { &sc.mistTex, &sub }; C2D_ImageTint tint;
            C2D_PlainImageTint(&tint, C2D_Color32(0, 0, 0, 128), 1.0f - light / 15.0f); C2D_DrawImageAt(img, 0, 14, 0.05f, &tint, 2, 2);
        }
        return;
    }
    C2D_TargetClear(sc.bend, 0); C2D_SceneBegin(sc.bend); scenePaint(slider, eye, light, true); C2D_Flush();
    C2D_SceneBegin(to);
    const int *bend = game_scene_bend();
    for (int y = 7; y < 119; y++) {
        int from = (signed char)(bend[y] - 248) + y; from = from < 7 ? 7 : from > 118 ? 118 : from;
        Tex3DS_SubTexture sub = { 512, 2, 0.0f, 1.0f - from / 128.0f, 1.0f, 1.0f - (from + 1) / 128.0f };
        C2D_Image img = { &sc.bendTex, &sub }; C2D_DrawImageAt(img, 0, y * 2, 0.05f, NULL, 1, 1);
    }
}
