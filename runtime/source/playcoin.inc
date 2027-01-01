// The console's Play Coins. They lie in a small file of the console's own memory (shared extra data F000000B, gamecoin.dat, 20 bytes):
// 0 the mark 4F00, 4 the coins (2 bytes, 300 at most), then today's steps and the date. Only the two bytes of the coins are ever written,
// only to a smaller number, and only when everything in the file looks as it should. Included by game_app.c before hall.inc.
enum { COIN_MOST = 300, ITEM_PRICE = 10 };
static int coinsOpen(Handle *file, FS_Archive *archive, u32 flags, u8 *all) {   // the coins, or -1: the file is not there or not as expected, and nothing is open
    static const u32 where[3] = { MEDIATYPE_NAND, 0xF000000B, 0x00048000 }; const FS_Path path = { PATH_BINARY, sizeof where, where };
    u32 got = 0; u64 size = 0; int n = -1; Result r = FSUSER_OpenArchive(archive, ARCHIVE_SHARED_EXTDATA, path);
    if (R_FAILED(r)) { logLine("play coins: no access (%08lx)", (unsigned long)r); return -1; }
    r = FSUSER_OpenFile(file, *archive, fsMakePath(PATH_ASCII, "/gamecoin.dat"), flags, 0);
    if (R_FAILED(r)) { logLine("play coins: the file does not open (%08lx)", (unsigned long)r); FSUSER_CloseArchive(*archive); return -1; }
    r = FSFILE_GetSize(*file, &size); if (R_SUCCEEDED(r)) r = FSFILE_Read(*file, &got, 0, all, 20);
    if (R_SUCCEEDED(r) && size == 20 && got == 20 && all[0] == 0 && all[1] == 0x4F && all[18] >= 1 && all[18] <= 12 && all[19] >= 1 && all[19] <= 31) n = all[4] | all[5] << 8;
    if (n > COIN_MOST) n = -1;
    if (n < 0) { logLine("play coins: the file is not as expected (%08lx, %d bytes)", (unsigned long)r, (int)size); FSFILE_Close(*file); FSUSER_CloseArchive(*archive); }
    return n;
}
static int coinsHave(void) {
    Handle file; FS_Archive archive; u8 all[20]; int n = coinsOpen(&file, &archive, FS_OPEN_READ, all);
    if (n >= 0) { FSFILE_Close(file); FSUSER_CloseArchive(archive); }
    return n;
}
static bool coinsSpend(int price) {
    if (testing) { logLine("play coins: none are spent during a test"); return false; }
    Handle file; FS_Archive archive; u8 all[20], now[20]; u32 got = 0; int n = coinsOpen(&file, &archive, FS_OPEN_READ | FS_OPEN_WRITE, all);
    if (n < 0) return false;
    bool ok = price > 0 && n >= price;
    if (ok) {
        u8 left[2] = { (u8)(n - price), (u8)((n - price) >> 8) };
        Result r = FSFILE_Write(file, &got, 4, left, 2, FS_WRITE_FLUSH); ok = R_SUCCEEDED(r) && got == 2;
        memcpy(all + 4, left, 2); got = 0;
        if (ok) ok = R_SUCCEEDED(FSFILE_Read(file, &got, 0, now, 20)) && got == 20 && !memcmp(all, now, 20);
        if (!ok) logFail("play coins: spending failed (%08lx)", (unsigned long)r);
    }
    FSFILE_Close(file); FSUSER_CloseArchive(archive);
    if (ok) logLine("play coins: %d spent, %d left", price, n - price);
    return ok;
}
static void boughtRead(void) {
    char mark[8]; u64 v[3]; bought[0] = bought[1] = 0;
    for (int i = 0; i < 2; i++) {   // the second is there only if writing was cut short
        FILE *f = fopen(i ? DIR_ "bought.tmp" : DIR_ "bought.bin", "rb"); if (!f) continue;
        bool ok = fread(mark, 1, 8, f) == 8 && !memcmp(mark, "KSMTBUY1", 8) && fread(v, 8, 3, f) == 3 && v[2] == ~(v[0] ^ v[1]); fclose(f);
        if (ok) { bought[0] = v[0]; bought[1] = v[1]; return; }
        logFail("bought.%s: damaged", i ? "tmp" : "bin");
    }
}
static bool boughtWrite(void) {
    u64 v[3] = { bought[0], bought[1], ~(bought[0] ^ bought[1]) }; FILE *f = fopen(DIR_ "bought.tmp", "wb"); if (!f) return false;
    bool ok = fwrite("KSMTBUY1", 1, 8, f) == 8 && fwrite(v, 8, 3, f) == 3; if (fclose(f)) ok = false;
    if (!ok) { remove(DIR_ "bought.tmp"); return false; }
    remove(DIR_ "bought.bin"); return rename(DIR_ "bought.tmp", DIR_ "bought.bin") == 0;
}
// ---- At the cashier of SMT II's casinos (core/hall.inc): a page like the Repair Garage's ----
static const int tradeCoins[6] = { 1, 5, 10, 30, 50, 100 };
static int tradeRate(void) { return game_casino_kind() ? 10 : 100; }   // worth 1,000 makka either way
static void hallMove(u32 down, u32 again); static void hallAsks(const char *one, const char *two);
static void tradeOpen(void) { hall.garage = hall.trade = true; hall.count = 6; hall.have = coinsHave(); if (hall.have < 0) { hall.note = "Play Coins can't be read."; hall.left = 1 << 30; } }
static void tradeSay(const char *s) { hall.note = s; hall.left = 240; }
static void tradeKeys(u32 down, u32 again) {
    if (hall.left > 0 && --hall.left == 0) hall.note = NULL;
    int n = tradeCoins[hall.at], to = n * tradeRate();
    if (hall.ask) {
        if (down & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT)) hall.yes = !hall.yes;
        if (down & (KEY_A | KEY_B)) {
            if ((down & KEY_A) && hall.yes) {
                if (!coinsSpend(n)) tradeSay("The Play Coins can't be spent.");
                else { game_casino_add(to); logLine("casino: %d play coins for %d coins", n, to); tradeSay("Thank you! Good luck!"); }
                hall.have = coinsHave();
            }
            hall.ask = false;
        }
        return;
    }
    if (down & KEY_B) { game_hall_close(); hall.open = false; return; }
    hallMove(down, again);
    if (!(down & KEY_A) || hall.have < 0) return;
    n = tradeCoins[hall.at];
    if (hall.have < n) tradeSay("Not enough Play Coins."); else if (game_casino_coins() + n * tradeRate() > 999999) tradeSay("You can't carry that many.");
    else { hall.ask = true; hall.yes = true; hall.note = NULL; }
}
static void drawTrade(C3D_RenderTarget *target) {
    const u32 white = full(0x739C), grey = C2D_Color32(140, 146, 150, 255), dim = C2D_Color32(92, 96, 100, 255);
    const Box head = { 8, 6, 384, 24 }, list = { 8, 34, 264, 200 }, side = { 280, 34, 112, 200 }; char s[48], m[24];
    C2D_TargetClear(target, skinBack()); C2D_SceneBegin(target);
    blackWindow(head); blackWindow(list); blackWindow(side);
    say(hall.note ? hall.note : "How many Play Coins?", 20, 12, white, 0, true);
    say("PLAY COINS", 20, 42, grey, 0, false); say("CASINO COINS", 265, 42, grey, 1, false);
    for (int i = 0; i < hall.count; i++) {
        int n = tradeCoins[i], y = 57 + i * 16; u32 c = hall.have >= n && game_casino_coins() + n * tradeRate() <= 999999 ? white : dim;
        if (i == hall.at) { bar(14, y - 3, 252, 14, 0.5f); if (c == dim) c = C2D_Color32(170, 176, 184, 255); }
        snprintf(s, sizeof s, "%d", n); say(s, 60, y, c, 1, false); coins(m, sizeof m, n * tradeRate()); say(m, 265, y, c, 1, false);
    }
    say("These are your 3DS's own", 20, 182, grey, 0, false); say("Play Coins, gone once spent.", 20, 195, grey, 0, false); say("Save your game afterwards.", 20, 208, grey, 0, false);
    say("PLAY COINS", 336, 70, grey, 0.5f, false); if (hall.have < 0) strcpy(s, "?"); else snprintf(s, sizeof s, "%d", hall.have); say(s, 336, 84, white, 0.5f, true);
    say("CASINO COINS", 336, 130, grey, 0.5f, false); coins(m, sizeof m, game_casino_coins()); say(m, 336, 144, white, 0.5f, true);
    if (hall.ask) { char two[48]; int n = tradeCoins[hall.at]; snprintf(s, sizeof s, "Spend %d Play Coin%s", n, n == 1 ? "" : "s"); coins(m, sizeof m, n * tradeRate()); snprintf(two, sizeof two, "for %s coins?", m); hallAsks(s, two); }
}
