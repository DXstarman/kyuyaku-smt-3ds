// The Repair Garage of SMT II's appraisers, as in the GBA version (rules in core/extra.inc). Drawn like the compendium; included by hall.inc.
enum { SHOP_MENU, SHOP_EASTER, SHOP_HALLOWEEN, SHOP_REDUCE, SHOP_HELP, SHOP_MEND };
enum { MEND_FEE = 10000 };
static const u8 mendNeeds[7] = { 24, 31, 16, 2, 23, 22, 28 };   // the item of SMT I that belongs to each damaged one (visBroken), as numbered there
static u8 oldMet[64];   // the demons met in SMT I, in either of its saves. Nothing else is looked at.
static u64 oldItems;   // and the Visionary Items found there
static void readOld(void) {
    u8 all[256]; int was = game; memset(oldMet, 0, sizeof oldMet);
    game = 0; FILE *f = fopen(savePath("book"), "rb"); game = was;
    if (f) { if (fread(all, 1, sizeof all, f) == sizeof all) for (int i = 0; i < 64; i++) oldMet[i] = all[i] | all[128 + i]; fclose(f); }
    oldItems = 0; game = 0; f = fopen(savePath("mem"), "rb"); game = was;
    for (int s = 0; f && s < 2; s++) if (fseek(f, s * 16640 + 28, SEEK_SET) == 0 && fread(all, 1, 6, f) == 6) for (int i = 0; i < 6; i++) oldItems |= (u64)all[i] << 8 * i;
    if (f) fclose(f);
    oldItems |= bought[0];
}
static const char *itemName(int book, int number);   // vision.inc
static void shopList(void) {
    hall.count = 0;
    if (hall.page == SHOP_MENU) { if (option[GBA] && gbaFile) for (int i = SHOP_EASTER; i <= SHOP_HELP; i++) hall.ids[hall.count++] = i; if (option[VISION]) hall.ids[hall.count++] = SHOP_MEND; }
    else if (hall.page == SHOP_MEND) { for (int k = 0; game_vision_broken(k) >= 0; k++) if (game_vision_state(game_vision_broken(k)) == 1) hall.ids[hall.count++] = k; }
    else if (hall.page != SHOP_HELP) for (int i = 256; i < 0x147; i++) if (game_extra(i)) {
        int old = game_garage_old(i); bool in = hall.page == SHOP_REDUCE ? game_owned(i) : !game_garage_way(i) && (hall.page == SHOP_EASTER ? !old : old && (oldMet[old >> 3] >> (old & 7) & 1));
        if (in) hall.ids[hall.count++] = i;
    }
    if (hall.at >= hall.count) hall.at = hall.count ? hall.count - 1 : 0;
    hall.top = 0; if (hall.at >= ROWS) hall.top = hall.at - ROWS + 1;
}
static void shopSay(const char *s) { hall.note = s; hall.left = 240; }
static void garageOpen(void) { hall.garage = true; readOld(); shopList(); if (game_garage_gift()) shopSay("Take this memory chip: a gift."); }
static void garageKeys(u32 down, u32 again) {
    static const char *const said[10] = { "Extraction complete!", "Not now.", "Not enough memory chips.", "Your level is too low.", "Not enough makka.", "No room for more demons.", "Three is all a COMP can hold.", "Its alignment opposes yours.", "It failed... A Slime came out!", "Return it to the COMP first." };
    if (hall.left > 0 && --hall.left == 0) hall.note = NULL;
    int id = hall.count && hall.page != SHOP_MENU && hall.page != SHOP_MEND ? hall.ids[hall.at] : 0;
    if (hall.ask) {
        if (down & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT)) hall.yes = !hall.yes;
        if (down & (KEY_A | KEY_B)) {
            if ((down & KEY_A) && hall.yes) {
                if (hall.page == SHOP_REDUCE) { int r = game_garage_reduce(id); shopSay(r == 0 ? "Reduced to memory chips!" : r == 8 ? "It failed. The chips are lost." : said[r]); }
                else if (hall.page == SHOP_MEND) { int r = game_garage_mend(hall.ids[hall.at]); shopSay(r == 0 ? "Repaired! Watch it again." : said[r]); if (!r) logLine("visionary item %d repaired", game_vision_broken(hall.ids[hall.at]) + 1); }
                else shopSay(said[game_garage_make(id)]);
                shopList();
            }
            hall.ask = false;
        }
        return;
    }
    if (down & KEY_B) {
        if (hall.page == SHOP_MENU) { game_hall_close(); hall.open = false; return; }
        int from = hall.page; hall.page = SHOP_MENU; hall.note = NULL; shopList(); hall.at = 0; for (int i = 0; i < hall.count; i++) if (hall.ids[i] == from) hall.at = i; return;
    }
    if (hall.page == SHOP_HELP) { if (down & (KEY_A | KEY_LEFT | KEY_RIGHT | KEY_L | KEY_R)) hall.at ^= 1; return; }
    if (hall.count == 0) return;
    hallMove(down, again);
    if (!(down & KEY_A)) return;
    if (hall.page == SHOP_MENU) { hall.page = hall.ids[hall.at]; hall.at = 0; hall.note = NULL; shopList(); return; }
    if (hall.page == SHOP_MEND) {
        if (!(oldItems >> (mendNeeds[hall.ids[hall.at]] - 1) & 1)) shopSay("A part from SMT I is missing."); else if (game_money() < MEND_FEE) shopSay(said[4]); else { hall.ask = true; hall.yes = true; hall.note = NULL; }
        return;
    }
    int why = hall.page == SHOP_REDUCE ? (game_money() < game_garage_fee(id) ? 4 : 0) : game_garage_may(id);
    if (why) shopSay(said[why]); else { hall.ask = true; hall.yes = true; hall.note = NULL; }
}
static void drawGarage(C3D_RenderTarget *target) {
    static const char *const lines[5] = { "Easter System", "Halloween System", "Reduce", "Help", "Visionary Repair" };
    static const char *const asks[6] = { "Welcome to the Repair Garage.", "Extract whom? Chips: %d", "From your past? Chips: %d", "Reduce whom? Chips: %d", "How it works", "Repair which item?" };
    static const char *const none[4] = { "", "None is left to extract.", "", "You have none of them with you." };
    static const char *const about[5] = { "Extracts demons from memory\nchips. Costs chips and makka.", "The same, for demons you have\nmet in Shin Megami Tensei.", "Turns such a demon back into\nmemory chips, for makka.", "Everything about the chips\nand these demons.", "Mends damaged Visionary Items\nwith what you found in SMT I." };
    static const char *const help[2][13] = {
        { "EASTER SYSTEM", "Memory chips hold demons.", "For the chips and makka shown", "I will extract one for you.", "", "HALLOWEEN SYSTEM", "The same, for demons you have", "met in Shin Megami Tensei.", "", "REDUCE", "Turns one back into its chips", "for the makka it cost. It must", "be in the COMP, not in front." },
        { "GOOD TO KNOW", "It can fail, though rarely.", "Chips and makka are then lost.", "", "These demons can't be fused.", "A COMP holds three of them.", "Two can be out at once.", "", "MEMORY CHIPS", "Beaten enemies leave one now", "and then. The count is shown", "on this page.", "" } };
    const u32 white = full(0x739C), grey = C2D_Color32(140, 146, 150, 255), dim = C2D_Color32(92, 96, 100, 255);
    const Box head = { 8, 6, 264, 24 }, purseBox = { 280, 6, 112, 24 }, list = { 8, 34, 264, 200 }, side = { 280, 34, 112, 200 };
    char s[48], n[24], m[24];
    int hero = game_hero_level(), money = game_money(), have = game_chips();
    C2D_TargetClear(target, skinBack()); C2D_SceneBegin(target);
    blackWindow(head); blackWindow(purseBox); blackWindow(list); blackWindow(side);
    snprintf(s, sizeof s, asks[hall.page], have); say(hall.note ? hall.note : s, 20, 12, white, 0, true);
    coins(m, sizeof m, money); say(m, 384, 14, white, 1, false);
    if (hall.page == SHOP_MENU) {
        int about1 = hall.count ? hall.ids[hall.at] - 1 : 0;
        for (int i = 0; i < hall.count; i++) { if (i == hall.at) bar(14, 44 + i * 20, 252, 16, 0.5f); say(lines[hall.ids[i] - 1], 24, 47 + i * 20, white, 0, true); }
        snprintf(s, sizeof s, "%.*s", (int)(strchr(about[about1], '\n') - about[about1]), about[about1]); say(s, 24, 150, grey, 0, false); say(strchr(about[about1], '\n') + 1, 24, 162, grey, 0, false);
    } else if (hall.page == SHOP_MEND) {
        say("ITEM", 20, 42, grey, 0, false); say("PRICE", 265, 42, grey, 1, false);
        if (!hall.count) { say("You have found no item", 140, 118, grey, 0.5f, false); say("that is damaged.", 140, 131, grey, 0.5f, false); }
        coins(m, sizeof m, MEND_FEE);
        for (int i = 0; i < hall.count; i++) {
            int k = hall.ids[i], y = 55 + i * 12; bool has = oldItems >> (mendNeeds[k] - 1) & 1; u32 c = has && money >= MEND_FEE ? white : i == hall.at ? C2D_Color32(170, 176, 184, 255) : dim;
            if (i == hall.at) bar(14, y - 2, 252, 12, 0.5f);
            say(itemName(1, game_vision_broken(k) + 1), 20, y, c, 0, false); say(m, 265, y, c, 1, false);
        }
        if (hall.count) { int need = mendNeeds[hall.ids[hall.at]]; bool has = oldItems >> (need - 1) & 1; say("It takes an item of SMT I:", 20, 170, grey, 0, false); say(itemName(0, need), 20, 184, white, 0, false); say(has ? "You have found it." : "You have not found it yet.", 20, 198, has ? white : grey, 0, false); }
    } else if (hall.page == SHOP_HELP) {
        for (int i = 0; i < 13; i++) { const char *t = help[hall.at][i]; bool title = t[0] && t[1] >= 'A' && t[1] <= 'Z'; say(t, 20, 45 + i * 13, title ? white : grey, 0, false); }
        snprintf(s, sizeof s, "%d/2", hall.at + 1); say(s, 262, 218, dim, 1, false);
    } else {
        say("NAME", 20, 42, grey, 0, false); say("LV", 156, 42, grey, 1, false); say("CHIPS", 210, 42, grey, 1, false); say("PRICE", 265, 42, grey, 1, false);
        if (!hall.count && hall.page == SHOP_HALLOWEEN) { say("No demon you met in the past", 140, 118, grey, 0.5f, false); say("can be extracted yet.", 140, 131, grey, 0.5f, false); }
        else if (!hall.count) say(none[hall.page], 140, 124, grey, 0.5f, false);
        for (int i = 0; i < ROWS && hall.top + i < hall.count; i++) {
            int id = hall.ids[hall.top + i], y = 55 + i * 12, lv = game_demon_level(id), fee = game_garage_fee(id), need = game_garage_chips(id); bool back = hall.page == SHOP_REDUCE;
            u32 c = money >= fee && (back || (have >= need && hero >= lv)) ? white : dim;
            if (hall.top + i == hall.at) { bar(14, y - 2, 252, 12, 0.5f); if (c == dim) c = C2D_Color32(170, 176, 184, 255); }
            game_demon_name(id, n, sizeof n); say(n, 20, y, c, 0, false);
            snprintf(s, sizeof s, "%d", lv); say(s, 156, y, c, 1, false); snprintf(s, sizeof s, "%d", need); say(s, 210, y, c, 1, false);
            coins(m, sizeof m, fee); say(m, 265, y, c, 1, false);
        }
        if (hall.count > ROWS) {
            if (hall.top > 0) C2D_DrawTriangle(268, 49, white, 264, 54, white, 272, 54, white, 0.9f);
            if (hall.top + ROWS < hall.count) C2D_DrawTriangle(268, 230, white, 264, 225, white, 272, 225, white, 0.9f);
        }
    }
    if (hall.page != SHOP_MENU && hall.page != SHOP_HELP && hall.page != SHOP_MEND && hall.count) demonSide(hall.ids[hall.at]);
    else if (option[GBA] && gbaFile) { say("MEMORY CHIPS", 336, 100, grey, 0.5f, false); snprintf(s, sizeof s, "%d", have); say(s, 336, 114, white, 0.5f, true); }
    if (hall.ask && hall.page == SHOP_MEND) hallAsks("Repair it", "for 10,000 makka?");
    else if (hall.ask) {
        int id = hall.ids[hall.at], need = game_garage_chips(id); char two[48];
        game_demon_name(id, n, sizeof n); coins(m, sizeof m, game_garage_fee(id));
        snprintf(s, sizeof s, "%s %s", hall.page == SHOP_REDUCE ? "Reduce" : "Extract", n);
        if (hall.page == SHOP_REDUCE) snprintf(two, sizeof two, "for %s?", m); else snprintf(two, sizeof two, "for %d chips and %s?", need, m);
        hallAsks(s, two);
    }
}
