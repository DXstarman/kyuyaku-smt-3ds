// "Special items" in both games' ITEM menus (core/wild.inc): what Wild Wasteland let the player find or buy. They do nothing. Drawn like
// the compendium; included by hall.inc. The bits are those of "gives" in tools/wild/lines.txt.
static const struct { const char *name, *lines[7]; } specials[2][8] = {
    { { "Kuzunoha flyer", { "A flyer of the Kuzunoha", "Detective Agency.", "", "\"We take the strange", "cases.\"" } },
      { "Sword hilt", { "A weird, futuristic", "looking hilt without", "a blade.", "", "It does nothing. But", "did it just say", "something?" } } },
    { { "Rusted-out visor", { "Centuries old, and long", "since switched off.", "", "It was made by the", "Kirijo Group." } },
      { "Torn blueprint", { "A discarded blueprint", "of the Kirijo Group.", "", "\"Project Anti-Shadow\"" } },
      { "Picture book", { "A worn-out children's", "book. It shows a boy", "with a Cerberus and a", "girl with a Griffon." } },
      { "Devil Riser", { "A toy gun. It lay next", "to the picture book.", "", "It makes no sound any", "more." } },
      { "Corroded novel", { "A world of tribes, a", "floating tournament for", "the throne...", "", "...and a labyrinth", "inside a giant tree." } } } };
static void specialOpen(void) { hall.garage = hall.special = true; for (int i = 0; i < 8; i++) if ((game_special() >> i & 1) && specials[game][i].name) hall.ids[hall.count++] = i; }
static void specialKeys(u32 down, u32 again) {
    if (down & KEY_B) { game_hall_close(); hall.open = false; return; }
    if (hall.count) hallMove(down, again);
}
static void drawSpecial(C3D_RenderTarget *target) {
    const u32 white = full(0x739C), grey = C2D_Color32(140, 146, 150, 255);
    const Box head = { 8, 6, 384, 24 }, list = { 8, 34, 184, 200 }, side = { 200, 34, 192, 200 };
    C2D_TargetClear(target, skinBack()); C2D_SceneBegin(target);
    blackWindow(head); blackWindow(list); blackWindow(side);
    say("Special items", 20, game ? 12 : 14, white, 0, true);
    for (int i = 0; i < hall.count; i++) { int y = 48 + i * 16; if (i == hall.at) bar(14, y - 3, 172, 14, 0.5f); say(specials[game][hall.ids[i]].name, 24, y, white, 0, false); }
    if (hall.count) {
        say(specials[game][hall.ids[hall.at]].name, 212, 48, white, 0, true);
        for (int k = 0; k < 7; k++) { const char *s = specials[game][hall.ids[hall.at]].lines[k]; if (s && *s) say(s, 212, 72 + k * 14, grey, 0, false); }
    }
}
