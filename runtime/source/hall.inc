// The compendium, opened from a fusion master's own menu (core/hall.inc). It fills the whole upper screen, 400x240, in the
// style of the running game, while the game waits behind it. Included by game_app.c after demon_pages.inc.
static int byRace(const void *p, const void *q) {
    int a = *(const u16 *)p, b = *(const u16 *)q, d = game_demon_class(a) - game_demon_class(b);
    return d ? d : game_demon_level(b) - game_demon_level(a);
}
static void hallList(void) {
    hall.count = 0;
    if (option[COMPENDIUM]) for (int i = 0; i < 255; i++) if (game_registered(i)) hall.ids[hall.count++] = i;
    if (option[COMPENDIUM]) for (int i = 0x147; i < 0x162; i++) if (game_extra(i) && game_registered(i)) hall.ids[hall.count++] = i;   // SMT if...
    qsort(hall.ids, hall.count, sizeof *hall.ids, byRace);
    if (hall.at >= hall.count) hall.at = hall.count ? hall.count - 1 : 0;
}
static void garageKeys(u32 down, u32 again);
static void garageOpen(void);
static void tradeKeys(u32 down, u32 again); static void tradeOpen(void);
static void hallMove(u32 down, u32 again) {
    if (again & KEY_UP) hall.at = hall.at ? hall.at - 1 : down & KEY_UP ? hall.count - 1 : 0;
    if (again & KEY_DOWN) hall.at = hall.at + 1 < hall.count ? hall.at + 1 : down & KEY_DOWN ? 0 : hall.at;
    if (again & (KEY_LEFT | KEY_L)) hall.at = hall.at > ROWS ? hall.at - ROWS : 0;
    if (again & (KEY_RIGHT | KEY_R)) hall.at = hall.at + ROWS < hall.count ? hall.at + ROWS : hall.count - 1;
    if (hall.at < hall.top) hall.top = hall.at;
    if (hall.at >= hall.top + ROWS) hall.top = hall.at - ROWS + 1;
}
static void specialKeys(u32 down, u32 again); static void specialOpen(void);
static void hallKeys(u32 down, u32 again) {
    if (hall.special) { specialKeys(down, again); return; }
    if (hall.trade) { tradeKeys(down, again); return; }
    if (hall.garage) { garageKeys(down, again); return; }
    static const char *const said[6] = { "Welcome back!", "Not here.", "Already with you.", "Your level is too low.", "Not enough money.", "No room for more demons." };
    if (hall.left > 0 && --hall.left == 0) hall.note = NULL;
    if (hall.ask) {
        if (down & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT)) hall.yes = !hall.yes;
        if (down & (KEY_A | KEY_B)) {
            if ((down & KEY_A) && hall.yes) { hall.note = said[game_buy(hall.ids[hall.at])]; hall.left = 150; }
            hall.ask = false;
        }
        return;
    }
    if (down & KEY_B) { game_hall_close(); hall.open = false; return; }
    if (hall.count == 0) return;
    hallMove(down, again);
    if (down & KEY_A) {
        int id = hall.ids[hall.at], why = game_owned(id) ? 2 : game_demon_level(id) > game_hero_level() ? 3 : game_money() < game_demon_price(id) ? 4 : 0;
        if (why) { hall.note = said[why]; hall.left = 150; } else { hall.ask = true; hall.yes = true; hall.note = NULL; }
    }
}
static void hallOpen(void) { memset(&hall, 0, sizeof hall); hall.open = true; if (game_hall() == 4) specialOpen(); else if (game_hall() == 3) tradeOpen(); else if (game_hall() == 2) garageOpen(); else hallList(); }
static void coins(char *to, int size, int n) {
    char s[16]; if (n >= 1000000) snprintf(s, sizeof s, "%d,%03d,%03d", n / 1000000, n / 1000 % 1000, n % 1000); else if (n >= 1000) snprintf(s, sizeof s, "%d,%03d", n / 1000, n % 1000); else snprintf(s, sizeof s, "%d", n);
    snprintf(to, size, "%s%s", game ? "" : "\x01", s);
}
// Portrait, name and what is out of the ordinary in how a demon takes attacks, in the box on the right.
static void demonSide(int id) {
    static const char *const kinds[9] = { "Sword", "Gun", "Fire", "Ice", "Elec", "Force", "", "Expel", "Death" };
    static const u8 at[2][9] = { { 0, 1, 2, 3, 4, 5, 6, 8, 9 }, { 0, 1, 2, 3, 4, 5, 6, 7, 8 } };
    const u32 white = full(0x739C), grey = C2D_Color32(140, 146, 150, 255), dim = C2D_Color32(92, 96, 100, 255), warm = game ? C2D_Color32(230, 40, 40, 255) : C2D_Color32(120, 190, 255, 255);
    char n[24], s[16]; int lines = 0;
    C2D_DrawRectSolid(295, 43, 0.4f, 82, 94, grey);
    if (!face(id, 296, 44, 0.5f)) C2D_DrawRectSolid(296, 44, 0.45f, 80, 92, C2D_Color32(0, 0, 0, 255));
    game_demon_name(id, n, sizeof n); n[game_extra(id) ? 14 : 12] = 0;
    char *dash = strlen(n) > 13 ? strchr(n, '-') : NULL;   // Kushinada-hime is wider than the box
    if (dash) { say(dash + 1, 336, 149, white, 0.5f, false); dash[1] = 0; say(n, 336, 139, white, 0.5f, false); }
    else say(n, 336, game ? 141 : 144, white, 0.5f, strlen(n) < 13);
    for (int k = 0; k < 9; k++) lines += k != 6 && game_demon_takes(id, at[game][k]) != 100;
    int step = lines > 7 ? 8 : 9, y = lines > 7 ? 160 : 162;   // all eight have to stay clear of the box's edge
    for (int k = 0; k < 9; k++) {
        int v = game_demon_takes(id, at[game][k]);
        if (k == 6 || v == 100) continue;
        say(kinds[k], 290, y, grey, 0, false);
        if (v < 0) strcpy(s, v == -1 ? "Repel" : "Drain"); else if (v == 0) strcpy(s, "None"); else snprintf(s, sizeof s, "%d%%", v);
        say(s, 382, y, v > 100 ? warm : white, 1, false); y += step;
    }
    if (!lines) say("No quirks", 336, y, dim, 0.5f, false);
}
static void asksAt(int x, int w, const char *one, const char *two, bool yes) {   // a question over a list
    const u32 white = full(0x739C), black = C2D_Color32(0, 0, 0, 255); const Box q = { x, 92, w, 64 };
    C2D_DrawRectSolid(q.x, q.y, 0.91f, q.w, q.h, black); C2D_DrawRectSolid(q.x + 1, q.y + 1, 0.92f, q.w - 2, q.h - 2, white); C2D_DrawRectSolid(q.x + 2, q.y + 2, 0.93f, q.w - 4, q.h - 4, black);
    sayZ = 0.97f; say(one, x + 12, 102, white, 0, true); say(two, x + 12, 118, white, 0, true);
    bar(yes ? x + 28 : x + 108, 134, 72, 14, 0.94f); say("Yes", x + 64, 137, white, 0.5f, false); say("No", x + 144, 137, white, 0.5f, false);
    sayZ = 0.9f;
}
static void hallAsks(const char *one, const char *two) { asksAt(32, 216, one, two, hall.yes); }
#include "garage.inc"
#include "playcoin.inc"
#include "special.inc"
static void drawHall(C3D_RenderTarget *target) {
    if (hall.special) { drawSpecial(target); return; }
    if (hall.trade) { drawTrade(target); return; }
    if (hall.garage) { drawGarage(target); return; }
    const u32 white = full(0x739C), grey = C2D_Color32(140, 146, 150, 255), dim = C2D_Color32(92, 96, 100, 255), warm = game ? C2D_Color32(230, 40, 40, 255) : C2D_Color32(120, 190, 255, 255);
    const Box head = { 8, 6, 264, 24 }, purseBox = { 280, 6, 112, 24 }, list = { 8, 34, 264, 200 }, side = { 280, 34, 112, 200 };
    char s[48], n[24], m[24];
    int hero = game_hero_level(), money = game_money();
    C2D_TargetClear(target, skinBack()); C2D_SceneBegin(target);
    blackWindow(head); blackWindow(purseBox); blackWindow(list); blackWindow(side);
    say(hall.note ? hall.note : hall.count ? "Whom shall I call back?" : "No demon is written here yet.", 20, game ? 12 : 14, white, 0, true);
    coins(m, sizeof m, money); say(m, 384, 14, white, 1, false);
    say("CLASS", 20, 42, grey, 0, false); say("NAME", 80, 42, grey, 0, false); say("LV", 193, 42, grey, 1, false); say("PRICE", 265, 42, grey, 1, false);
    for (int i = 0; i < ROWS && hall.top + i < hall.count; i++) {
        int id = hall.ids[hall.top + i], y = 55 + i * 12; bool with = game_owned(id), here = hall.top + i == hall.at;
        bool can = !with && game_demon_level(id) <= hero && game_demon_price(id) <= money; u32 c = with ? warm : can ? white : dim;
        if (here) { bar(14, y - 2, 252, 12, 0.5f); if (c == dim) c = C2D_Color32(170, 176, 184, 255); }
        game_class_name(game_demon_class(id), n, sizeof n); n[7] = 0; say(n, 20, y, c, 0, false);
        game_demon_name(id, n, sizeof n); n[12] = 0; say(n, 80, y, c, 0, false);
        snprintf(s, sizeof s, "%d", game_demon_level(id)); say(s, 193, y, c, 1, false);
        if (with) strcpy(m, "In Stock"); else coins(m, sizeof m, game_demon_price(id));
        say(m, 265, y, c, 1, false);
    }
    if (hall.count) {
        demonSide(hall.ids[hall.at]);
        if (hall.count > ROWS) {
            if (hall.top > 0) C2D_DrawTriangle(268, 49, white, 264, 54, white, 272, 54, white, 0.9f);
            if (hall.top + ROWS < hall.count) C2D_DrawTriangle(268, 230, white, 264, 225, white, 272, 225, white, 0.9f);
        }
    }
    if (hall.ask) {
        int id = hall.ids[hall.at];
        game_demon_name(id, n, sizeof n); coins(m, sizeof m, game_demon_price(id));
        char two[48]; snprintf(s, sizeof s, "Call %s", n); snprintf(two, sizeof two, "for %s?", m); hallAsks(s, two);
    }
}
