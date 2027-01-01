// Which skills a fused demon keeps, asked after Yes at a fusion master (core/skill.inc). It fills the upper screen in the style
// of the running game, which waits behind it. Included by game_app.c after hall.inc.
enum { SKILL_ROWS = 13 };
static void skillsOpen(void) {
    memset(&sk, 0, sizeof sk); sk.open = true; sk.count = game_skills(sk.list);
    for (int i = 0; i < sk.count; i++) sk.on[i] = sk.list[i].on;
}
static int skillsOn(void) { int n = 0; for (int i = 0; i < sk.count; i++) n += sk.on[i]; return n; }
static void skillsKeys(u32 down, u32 again) {   // after the skills come Done and Cancel, side by side
    if (sk.left > 0 && --sk.left == 0) sk.note = NULL;
    if (again & KEY_UP) sk.at = sk.at > sk.count ? sk.count - 1 : sk.at ? sk.at - 1 : down & KEY_UP ? sk.count : 0;
    if (again & KEY_DOWN) sk.at = sk.at < sk.count ? sk.at + 1 : down & KEY_DOWN ? 0 : sk.at;
    if (sk.at >= sk.count && (down & (KEY_LEFT | KEY_RIGHT))) sk.at = sk.at == sk.count ? sk.count + 1 : sk.count;
    if (down & KEY_X) sk.at = sk.count;
    if ((down & KEY_B) || ((down & KEY_A) && sk.at > sk.count)) { game_skill_cancel(); sk.open = false; return; }
    if (sk.at < sk.count) { if (sk.at < sk.top) sk.top = sk.at; if (sk.at >= sk.top + SKILL_ROWS) sk.top = sk.at - SKILL_ROWS + 1; }
    if (!(down & KEY_A)) return;
    if (sk.at == sk.count) {
        if (skillsOn() == 0) { sk.note = "It must keep at least one."; sk.left = 150; return; }
        game_skill_done(sk.on); sk.open = false;
    } else if (!sk.on[sk.at] && skillsOn() >= game_skill_most()) { sk.note = "No room. Drop one first."; sk.left = 150; }
    else { sk.on[sk.at] = !sk.on[sk.at]; sk.note = NULL; }
}
static void drawSkills(C3D_RenderTarget *target) {
    const u32 white = full(0x739C), grey = C2D_Color32(140, 146, 150, 255), dim = C2D_Color32(112, 116, 120, 255), warm = game ? C2D_Color32(230, 40, 40, 255) : C2D_Color32(120, 190, 255, 255);
    const Box head = { 8, 6, 264, 24 }, counter = { 280, 6, 112, 24 }, list = { 8, 34, 264, 200 }, side = { 280, 34, 112, 200 };
    char s[48], n[24]; int id = game_skill_demon(0), y;
    C2D_TargetClear(target, skinBack()); C2D_SceneBegin(target);
    blackWindow(head); blackWindow(counter); blackWindow(list); blackWindow(side);
    say(sk.note ? sk.note : "Which skills shall it keep?", 20, game ? 12 : 14, white, 0, true);
    snprintf(s, sizeof s, "%d of %d", skillsOn(), game_skill_most()); say(s, 336, 14, white, 0.5f, false);
    say("SKILL", 34, 42, grey, 0, false); say("MP", 194, 42, grey, 1, false); say("FROM", 264, 42, grey, 1, false);
    for (int i = 0; i < SKILL_ROWS && sk.top + i < sk.count; i++) {
        int k = sk.top + i; const GameSkill *g = &sk.list[k]; u32 c = sk.on[k] ? white : dim; y = 55 + i * 12;
        if (k == sk.at) { bar(14, y - 2, 252, 12, 0.5f); if (!sk.on[k]) c = C2D_Color32(170, 176, 184, 255); }
        C2D_DrawRectSolid(20, y, 0.6f, 8, 8, c); C2D_DrawRectSolid(21, y + 1, 0.61f, 6, 6, C2D_Color32(0, 0, 0, 255));
        if (sk.on[k]) C2D_DrawRectSolid(22, y + 2, 0.62f, 4, 4, warm);
        snprintf(n, 18, "%s", g->name); say(n, 34, y, c, 0, false);
        if (g->cost) { snprintf(s, sizeof s, "%d", g->cost); say(s, 194, y, c, 1, false); }
        if (g->from) { game_demon_name(game_skill_demon(g->from), n, sizeof n); n[8] = 0; } else strcpy(n, "own");
        say(n, 264, y, c, 1, false);
    }
    if (sk.at >= sk.count) bar(sk.at == sk.count ? 50 : 150, 215, 80, 13, 0.5f);
    say("Done", 90, 218, white, 0.5f, false); say("Cancel", 190, 218, white, 0.5f, false);
    if (sk.top > 0) C2D_DrawTriangle(140, 34, white, 136, 39, white, 144, 39, white, 0.9f);
    if (sk.top + SKILL_ROWS < sk.count) C2D_DrawTriangle(140, 214, white, 136, 209, white, 144, 209, white, 0.9f);
    C2D_DrawRectSolid(295, 43, 0.4f, 82, 94, grey);
    if (!face(id, 296, 44, 0.5f)) C2D_DrawRectSolid(296, 44, 0.45f, 80, 92, C2D_Color32(0, 0, 0, 255));
    game_class_name(game_demon_class(id), n, sizeof n); n[12] = 0; say(n, 336, 146, grey, 0.5f, false);
    game_demon_name(id, n, sizeof n); n[12] = 0; say(n, 336, game ? 156 : 158, white, 0.5f, true);
    snprintf(s, sizeof s, "Level %d", game_demon_level(id)); say(s, 336, 174, grey, 0.5f, false);
}
