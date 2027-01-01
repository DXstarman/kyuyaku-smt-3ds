// The "Demons" pages of the lower screen, included by game_app.c: what the player's demons make and how to make a demon.
// Everything is asked from the running game (game.h); nothing about the games is written down here.
enum { FUSE, MAKE };
static struct { int tab, top, race, demon; } dp = { FUSE, 0, -1, -1 };   // what is shown

// What every pair makes, worked out a little in every frame while the pages are open. 0 = not known yet, 1 = nothing, else demon + 2
// The games' own demons are 0-254, those of SMT if... follow them. The school zombies (15E on) are a secret: only those the player has count.
enum { KINDS = 255 + 0x162 - 0x147 };
static u16 pairs[KINDS][KINDS];
static int rowOf(int id) { return id < 255 ? id : id - 0x147 + 255; }
static int kindOf(int row) { return row < 255 ? row : row - 255 + 0x147; }
static bool there(int row) { int id = kindOf(row); return row < 255 || (id < 0x15E && game_extra(id)) || game_owned(id); }
static unsigned pairKey; static int pairGame = -1, pairLeft, pairAt;
static int mine[12], mineCount;
static bool have(int id) { for (int i = 0; i < mineCount; i++) if (mine[i] == id) return true; return false; }
enum { GUESS = 2048 };   // the same pair the other way round, not asked yet. It differs for very few
static int pairAtRow(int a, int b) {
    if (pairs[a][b] == 0) pairLeft--;
    if (pairs[a][b] == 0 || (pairs[a][b] & GUESS)) pairs[a][b] = there(a) && there(b) ? game_fuse(kindOf(a), kindOf(b)) + 2 : 1;
    return pairs[a][b];
}
static int pairOf(int a, int b) { return pairAtRow(rowOf(a), rowOf(b)); }
static int ownAt;
static bool pairStart(void) {   // true when something changed
    int now[12], n = game_party(now); unsigned key = game_fuse_key();
    for (int i = 0; i < n; i++) if (now[i] > 254) key += (unsigned)now[i] * 40503u;
    bool changed = n != mineCount || memcmp(now, mine, n * sizeof *now) != 0;
    if (changed) { memcpy(mine, now, sizeof now); mineCount = n; ownAt = 0; }
    if (key != pairKey || pairGame != game) { memset(pairs, 0, sizeof pairs); pairKey = key; pairGame = game; pairLeft = KINDS * KINDS; pairAt = ownAt = 0; changed = true; }
    return changed;
}
static bool pairWork(u64 until) {   // the player's own demons first, both ways round, then all others
    bool any = false;
    for (; ownAt < mineCount * KINDS * 2 && svcGetSystemTick() < until; ownAt++) {
        int a = rowOf(mine[ownAt / (KINDS * 2)]), b = ownAt % (KINDS * 2) / 2;
        if (ownAt & 1) { int t = a; a = b; b = t; }
        if (pairs[a][b] == 0 || (pairs[a][b] & GUESS)) { pairAtRow(a, b); any = true; }
    }
    if (ownAt < mineCount * KINDS * 2) return any;
    for (; pairLeft > 0 && pairAt < KINDS * KINDS; pairAt++) {
        int a = pairAt / KINDS, b = pairAt % KINDS;
        if (pairs[a][b]) continue;
        if (svcGetSystemTick() >= until) break;
        int m = pairAtRow(a, b); any = true;
        if (pairs[b][a] == 0) { pairs[b][a] = m | GUESS; pairLeft--; }
    }
    return any;
}

// The lines of the page that is open
typedef struct { u16 a, b, makes; } Pair;
static Pair lines[512]; static int lineCount;
static int byLevel(const void *p, const void *q) {
    const Pair *a = p, *b = q; int x = (a->makes & 1023) - 2, y = (b->makes & 1023) - 2;
    int d = game_demon_level(y) - game_demon_level(x);
    return d ? d : x != y ? x - y : a->a != b->a ? a->a - b->a : a->b - b->b;
}
static int byOwned(const void *p, const void *q) {
    const Pair *a = p, *b = q; int d = have(b->a) + have(b->b) - have(a->a) - have(a->b);
    if (d) return d;
    d = game_demon_level(a->a) + game_demon_level(a->b) - game_demon_level(b->a) - game_demon_level(b->b);
    return d ? d : a->a != b->a ? a->a - b->a : a->b - b->b;
}
static void addPair(int a, int b, int makes) { if (lineCount < 512) lines[lineCount++] = (Pair){ a, b, makes }; }
static int raceCount(void) { int r = 0; while (r < 60 && game_class_first(r) < 255) r++; return r; }
static void collect(void) {
    lineCount = 0;
    if (dp.tab == FUSE) {
        for (int i = 0; i < mineCount; i++) for (int j = i + 1; j < mineCount; j++) {
            int x = pairOf(mine[i], mine[j]), y = pairOf(mine[j], mine[i]);
            if (x > 1) addPair(mine[i], mine[j], x);
            if (y > 1 && y != x) addPair(mine[j], mine[i], y);
        }
        qsort(lines, lineCount, sizeof *lines, byLevel);
    } else if (dp.tab == MAKE && dp.demon >= 0) {
        // Those of the player's own demons first, so that the list is never cut off before them
        for (int pass = 0; pass < 3; pass++) for (int a = 0; a < KINDS; a++) for (int b = 0; b < KINDS; b++) {
            int m = pairs[a][b] & ~GUESS; if ((m & 1023) != dp.demon + 2 || have(kindOf(a)) + have(kindOf(b)) != 2 - pass) continue;
            if (b < a && (pairs[b][a] & ~GUESS) == m) continue;   // the same the other way round
            addPair(kindOf(a), kindOf(b), m);
        }
        qsort(lines, lineCount, sizeof *lines, byOwned);
    } else if (dp.tab == MAKE && dp.race >= 0) {
        for (int i = game_class_first(dp.race); i < 255 && game_demon_class(i) == dp.race; i++) { char s[24]; game_demon_name(i, s, sizeof s); if (s[0] && s[0] != ' ') addPair(i, 0, 0); }
        for (int i = 0x147; i < 0x15E; i++) if (game_extra(i) && game_demon_class(i) == dp.race) { addPair(i, 0, 0); for (int k = lineCount - 1; k > 0 && game_demon_level(lines[k - 1].a) < game_demon_level(i); k--) { Pair p = lines[k]; lines[k] = lines[k - 1]; lines[k - 1] = p; } }   // those of SMT if..., by level
    } else if (dp.tab == MAKE) {
        for (int i = 0; i < raceCount(); i++) if (i + 1 >= 60 || game_class_first(i + 1) > game_class_first(i)) addPair(i, 0, 0);
    }
}

static const Box tabs[2] = { { 0, 0, 160, 26 }, { 160, 0, 160, 26 } };
static const Box upArrow = { 284, 46, 36, 72 }, downArrow = { 284, 119, 36, 72 }, headRow = { 0, 27, 320, 18 };
static int perPage(void) { return dp.tab == MAKE && dp.demon < 0 ? 15 : dp.tab == FUSE ? 3 : 5; }
static Box lineBox(int i) {
    if (perPage() == 15) return (Box){ 1 + 94 * (i % 3), 46 + 29 * (i / 3), 93, 28 };
    if (perPage() == 3) return (Box){ 1, 46 + 49 * i, 281, 47 };
    return (Box){ 1, 46 + 29 * i, 281, 28 };
}
static const char *const tabNames[2] = { "Fuse", "Make" };

static void drawDemons(void) {
    const u32 white = C2D_Color32(240, 240, 240, 255), grey = C2D_Color32(158, 162, 166, 255), yellow = C2D_Color32(226, 226, 24, 255), green = C2D_Color32(120, 220, 130, 255);
    const int up = game ? 6 : 4;   // half a letter's height
    char s[64], n[24], m[24];
    for (int i = 0; i < 2; i++) { frame(tabs[i], dp.tab == i); say(tabNames[i], tabs[i].x + 80, 13 - up, dp.tab == i ? white : grey, 0.5f, true); }
    // The line under the tabs
    s[0] = 0;
    if (dp.tab == FUSE) { if (lineCount) snprintf(s, sizeof s, "What your demons make: %d", lineCount); }
    else if (dp.demon >= 0) { game_demon_name(dp.demon, n, sizeof n); snprintf(s, sizeof s, "< %s, level %d", n, game_demon_level(dp.demon)); }
    else if (dp.race >= 0) { game_class_name(dp.race, n, sizeof n); snprintf(s, sizeof s, "< %s", n); }
    else snprintf(s, sizeof s, "Which class do you want?");
    say(s, 8, 32, s[0] == '<' ? yellow : white, 0, false);
    int pages = (lineCount + perPage() - 1) / perPage(), at = dp.top / perPage() + 1;
    if (dp.demon >= 0 && dp.tab == MAKE && pairLeft > 0) { snprintf(s, sizeof s, "Search %d%%", (int)(100 - pairLeft * 100LL / (KINDS * KINDS))); say(s, 314, 32, white, 1, false); }
    else if (pages > 1) { snprintf(s, sizeof s, "%d/%d", at, pages); say(s, 314, 32, white, 1, false); }
    if (lineCount == 0) {
        const char *none = dp.tab == FUSE ? (mineCount < 2 ? "You need two demons." : "Your demons make nothing together.") : pairLeft > 0 ? "Looking for pairs." : "No two demons make this one.";
        say(none, 160, 110, white, 0.5f, false);
    }
    for (int i = 0; i < perPage() && dp.top + i < lineCount; i++) {
        Pair p = lines[dp.top + i]; Box b = lineBox(i); int makes = (p.makes & 1023) - 2;
        frame(b, false);
        if (dp.tab == FUSE) {
            game_demon_name(makes, n, sizeof n); game_class_name(game_demon_class(makes), m, sizeof m);
            snprintf(s, sizeof s, "%s %s", m, n); say(s, b.x + 10, b.y + 10, white, 0, true);
            if (p.makes & 1024) strcpy(s, "by chance"); else snprintf(s, sizeof s, "Lv %d", game_demon_level(makes));
            say(s, b.x + b.w - 10, b.y + (game ? 13 : 10), yellow, 1, false);
            game_demon_name(p.a, n, sizeof n); game_demon_name(p.b, m, sizeof m); snprintf(s, sizeof s, "%s + %s", n, m); say(s, b.x + 10, b.y + 29, grey, 0, false);
        } else if (perPage() == 15) {
            if (dp.race < 0) game_class_name(p.a, n, sizeof n); else game_demon_name(p.a, n, sizeof n);
            n[11] = 0; say(n, b.x + b.w / 2, b.y + 10, dp.race >= 0 && have(p.a) ? green : white, 0.5f, false);
        } else {
            game_demon_name(p.a, n, sizeof n); game_demon_name(p.b, m, sizeof m); n[12] = m[12] = 0;   // green: the player has it
            snprintf(s, sizeof s, "%s %d", n, game_demon_level(p.a)); say(s, b.x + 8, b.y + 10, have(p.a) ? green : white, 0, false);
            snprintf(s, sizeof s, "+ %s %d", m, game_demon_level(p.b)); say(s, b.x + 138, b.y + 10, have(p.b) ? green : white, 0, false);
        }
    }
    if (pages > 1) {
        frame(upArrow, at > 1); frame(downArrow, at < pages);
        C2D_DrawTriangle(302, 74, white, 293, 90, white, 311, 90, white, 0.9f); C2D_DrawTriangle(302, 163, white, 293, 147, white, 311, 147, white, 0.9f);
    }
}

// A touch while the pages are open
static void touchDemons(touchPosition t) {
    for (int i = 0; i < 2; i++) if (hit(tabs[i], t)) { dp.tab = i; dp.top = 0; dp.race = dp.demon = -1; collect(); return; }
    if (hit(upArrow, t) && dp.top > 0) { dp.top -= perPage(); return; }
    if (hit(downArrow, t) && dp.top + perPage() < lineCount) { dp.top += perPage(); return; }
    if (hit(headRow, t) && dp.tab == MAKE) { if (dp.demon >= 0) dp.demon = -1; else dp.race = -1; dp.top = 0; collect(); return; }
    for (int i = 0; i < perPage() && dp.top + i < lineCount; i++) if (hit(lineBox(i), t)) {
        int id = lines[dp.top + i].a;
        if (dp.tab == MAKE && dp.demon < 0) { if (dp.race < 0) dp.race = id; else dp.demon = id; dp.top = 0; collect(); }
        return;
    }
}
