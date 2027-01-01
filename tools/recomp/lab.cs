    // Lab: drives the generated code from a command script, with save states and memory pokes. args: rom script leaders
    // Commands: sram f | run n | tap btn [hold gap] | poke addr bytes.. | peek addr n | dump f | shot name | keep name | back name
    //           store f | fetch f | mash seed frames | walk seed frames | hits addr.. | newhits | freeze addr bytes.. | thaw | until addr n
    static System.Collections.Generic.HashSet<int> fallback = new System.Collections.Generic.HashSet<int>();
    static bool[] seenPC = new bool[1 << 26]; static int newCount; static int labPad; static int[] watch = new int[0]; static int watchHit = -1;
    static System.Collections.Generic.List<int[]> frozen = new System.Collections.Generic.List<int[]>();
    static System.Collections.Generic.Dictionary<string, object[]> kept = new System.Collections.Generic.Dictionary<string, object[]>();
    static System.Collections.Generic.List<System.Reflection.FieldInfo> fields;
    static void Fields() {
        fields = new System.Collections.Generic.List<System.Reflection.FieldInfo>();
        var skip = new System.Collections.Generic.HashSet<string>(new string[]{ "wrapFlow", "wrapLess", "growLog", "exAt", "gaOut", "stray", "strayN", "strayWas", "lastText", "overAt", "overLog", "wrapAt", "wrapMore", "wrapN", "wrapPic", "gapEnd", "irqAt", "lineEarly", "ownPage", "subMark", "mixHit", "idxOn", "nightFor", "nightPad", "nightOver", "lineFew", "sceneFull", "sceneGen", "sceneApart", "plainTag", "plainSeen", "plainIs", "ringHas", "objFrom", "objTo", "subLate", "subHid", "subTidy", "lineBack", "lineHold", "lineOwe", "lateNews", "vramFine", "lineInk", "lineClean", "ringRow", "winKey", "mathFlat", "ringOff", "ringGen", "ringClock", "ringTag", "ringPal", "ringAt", "ringKey", "ringDep", "ringAny", "ringPix", "ringFull", "cellKey", "cellSeen", "cellObj", "cellObjAt", "cellObjSince", "cellObjSel", "cellNot", "cellBits", "cellSince", "cellFind", "goPicks", "stayIn", "clock", "hop", "hopH", "hopV", "hopW", "streetAt", "sought", "seekHad", "seekSkip", "askLog", "lostN", "reel", "reelStep", "reelN", "reelAt", "botFight", "goPicked", "pickWas", "pickTwo", "pickStep", "pickHeld", "codeNow", "codeAt", "codeGap", "codes", "codeOf", "streetKey", "goQuiet", "goAim", "goFlags", "sceneNumOld", "sceneViewOne", "cenDo", "npcDo", "oddWas", "oddLine", "oddRun", "sprRun", "sprAt", "sprWas", "sceneFlash", "sceneFlashLeft", "vOlder", "vOldest", "gauss", "sndDo", "sndCpu", "sndDsp", "npcTrace", "npcX", "npcY", "npcAt", "npcWas", "npcRealX", "npcRealY", "npcRealAt", "npcOn", "npcFlat", "npcLog", "cen", "txOn", "txId", "txDone", "txRow", "txPrev", "txTalk", "txLines", "numOld", "numBad", "numRuns", "sceneLine", "lightBad", "colDo", "colOld", "colHist", "colAny", "colUsed", "colInk", "colSeen", "colGfx", "colGfxOld", "colNow", "textId", "lowText", "lowAt", "lowName", "lowOp", "tileKept", "tileFrom", "splitDone", "underRow", "spcOwe", "dspOwe", "idleDirty", "idleOn", "idleCy", "idleA", "idleX", "idleY", "idleS", "idleP", "idleN", "mixL", "mixR", "mixEL", "mixER", "mixN", "mixP", "lineNew", "vramOk", "wasObj", "objOnly", "altState", "altHash", "altDep", "altObj", "altPal", "altPlanes", "altEpoch", "altGood", "altPix", "altMist", "m7At", "m7Pal", "m7Row", "m7U", "m7A", "m7Sel", "m7Pic", "wildWas", "wildSay", "wildStay", "wildSeen", "wildAsk", "wildShown", "wildPic", "wildArt", "barOpt", "sceneStay", "sceneCut", "sceneStayX", "sceneStayY", "optWild", "optVis", "optCoin", "visBuyA", "visBuyB", "palHash", "lineHash", "lineDraws", "palOnly", "recolClock", "palKeep", "idxGood", "lineIdx", "recol", "drawGen", "oamGen", "objSeen", "objSel", "vramEpoch", "vramNew", "lineTest", "lineTests", "lineBad", "objSig", "lineObj", "pageHit", "lineDep", "lineEpoch", "vramMask", "lineOld", "shotPlanes", "splitOpt", "splitOn", "splitRow", "dbgDo", "dbgPos", "dbgMap", "dbgDir", "dbgFoe", "dbgFree", "dbgOver", "dbgBack", "dbgMX", "dbgSet", "optGba", "optIf", "ifBox", "ifWas", "ifWas0", "ifWas1", "ifWas2", "ifIs0", "ifIs1", "ifIs2", "ifKin0", "ifKin1", "ifKin2", "ifMade", "ifFor", "ifMade1", "ifFor1", "ifMade2", "ifFor2", "ifStep", "ifJoin", "joinBig", "rom", "rom1", "mem", "memSlot", "memText", "memSide", "visNew", "visNewB", "visWait", "memUsed", "sceneSteps", "flatRow", "viewMode", "sceneOpt", "sceneOn", "sceneBusy", "sceneBuilt", "sceneOdd", "sceneRow", "sceneMap", "sceneNum", "sceneView", "sceneInk", "sceneMist", "sceneBend", "memOpen", "memId", "memPlace", "memLen", "memCmd", "memTalk", "memStamp", "labWatch", "labOld", "labBad", "rollText", "rollY", "rollFrom", "rollTo", "rollKind", "titleText", "storyOn", "handoff", "bridge", "hold", "fadeVol", "roll", "rollPos", "rollCount", "rollChars", "rollEnd", "hookAt", "quick", "keyWait", "boxY", "healStep", "healMsg", "healText", "optBook", "optSkill", "optEnc", "optExp", "optMoney", "optMag", "again", "topMenu", "rolled", "hallAsk", "hallFrom", "hallLines", "skillAsk", "skillNew", "skillCount", "skillPool", "skillFrom", "skillOn", "skillPick", "picId", "picAt", "labFrom", "fuseLo", "fuseHi", "fuseLog", "walkFrame", "fuseKeep", "kA", "kX", "kY", "kS", "kD", "kDB", "kPC", "kMX", "kE", "kN", "kZ", "kC", "kV", "kI", "kDe", "kT", "kMul", "kDiv", "kQ", "kP", "newDemon", "fuseSteps", "fuseRandom", "lastCmd", "inFight", "foeCount", "book", "bookSlot", "foeId", "foeMet", "wwLo", "wwHi", "wwOld", "marked", "boxH", "seenPC", "newCount", "labPad", "watch", "watchHit", "limit", "planes", "every", "byRef", "homeCount", "saveSlot", "talkId", "tripPos", "tripArea", "tripDir", "fightGroup", "fightSize", "callTo", "callA", "scriptAt", "pics", "checks", "linesDrawn", "palUsed", "palClock", "palStamp", "lineStamp", "linePal", "fxLine", "fxUsed", "fxSeen", "lastPC", "lastN", "quiet", "drawAll", "walk", "script", "spread", "cureList" });
        if (!twoGame) { skip.Add("idleVar"); skip.Add("memoC"); skip.Add("memoS"); skip.Add("memoR"); }   // newer than game 1's stored states
        foreach (var f in typeof(P).GetFields(System.Reflection.BindingFlags.Static | System.Reflection.BindingFlags.NonPublic)) {
            if (f.IsInitOnly || f.IsLiteral || skip.Contains(f.Name)) continue;
            Type t = f.FieldType; if (t == typeof(int) || t == typeof(long) || t == typeof(ulong) || t == typeof(byte[]) || t == typeof(int[]) || t == typeof(short[])) fields.Add(f);
        }
    }
    static object[] Snap() { spcCatch(); dspFlush(); var o = new object[fields.Count]; for (int i = 0; i < o.Length; i++) { object v = fields[i].GetValue(null); Array a = v as Array; o[i] = a != null ? a.Clone() : v; } return o; }
    static void Restore(object[] o) { ringGen = -1; spcOwe = 0; lineOwe = 0; subTidy = 0; objFrom = 0; objTo = 256; dspOwe = 0; if (o.Length > fields.Count || o.Length < fields.Count - 3) throw new Exception("stored state has " + o.Length + " fields, not " + fields.Count); for (int i = 0; i < o.Length; i++) { Array a = o[i] as Array; if (a != null) Buffer.BlockCopy(a, 0, (Array)fields[i].GetValue(null), 0, Buffer.ByteLength(a)); else fields[i].SetValue(null, o[i]); } picGen++; drawGen += 1000; oamGen++; }
    // Test entry points for game 1. A turn on the spot is redirected into the game's own step handler, with the position
    // replaced first, so tiles, shops, scripts and encounters run through the normal code path.
    static int seenId; static bool[] paintMark; static int same0; static int saveSlot = -1, talkId = -1, textId = -1, tripPos = -1, tripArea, tripDir, fightGroup = -1, fightSize, homeCount;
    static string Name(int id) { return Word(demonName(id)); }
    static string SkillName(int s) { return Word(skillName(s)); }
    static string Word(int p0) { var sb = new System.Text.StringBuilder(); for (int p = p0; rom[p] != 0xFF; p++) { int v = rom[p]; sb.Append(v == 0 ? ' ' : v <= 10 ? (char)(47 + v) : v <= 36 ? (char)(54 + v) : v <= 62 ? (char)(60 + v) : v == 0xCF || v == 0x51 ? ' ' : '-'); } return sb.ToString(); }
    static void Hook() {
        if (idleVar == 0x097C) { Hook2(); return; }
        if (hot != null) { int h0; hot.TryGetValue(PC, out h0); hot[PC] = h0 + 1; }
        if (askLog != 0 && !twoGame && PC == 0x038301) Console.WriteLine("  jump to {0:X2} from {1:X4} frame {2}", A & 255, wram[(S + 1) & 0x1FFF] | wram[(S + 2) & 0x1FFF] << 8, frameNo);
        if (askLog != 0 && !twoGame && PC == 0x01B263) Console.WriteLine("  fight begins frame {0}", frameNo); if (askLog != 0 && !twoGame && (PC == 0x00D323 || PC == 0x028FDA)) Console.WriteLine("  fight over frame {0}", frameNo);
        if (askLog != 0 && !twoGame && (PC == 0x00BD92 || PC == 0x00BD5A || PC == 0x00BD75)) Console.WriteLine("  {0} flag {1:X2} from {2:X6} frame {3}", PC == 0x00BD92 ? "tests" : PC == 0x00BD5A ? "sets" : "clears", A & 255, wram[(S + 1) & 0x1FFF] | wram[(S + 2) & 0x1FFF] << 8 | wram[(S + 3) & 0x1FFF] << 16, frameNo);
        if (PC == 0x00903C && topMenu != 0 && fighting() != 0 && botFight >= frameNo - 1) { wram[0xE9A] = 3; wram[0xE9B] = 0; wram[0xF2B] |= 0x80; }   // the bot takes AUTO
        if (PC == 0x00C902 && saveSlot >= 0) { wram[0x46C] = wram[0x70C]; wram[0x46D] = wram[0x70D]; wram[0x46B] = wram[0x710]; wram[0x46A] = wram[0x40D]; push8(0); push16(0xC901); A = saveSlot; saveSlot = -1; PC = 0x02D3F7; }
        if (PC == 0x00C902 && callTo >= 0) { push8(0); push16(0xC901); if (callTo == 0x03DF23) { push16(0xF9D3); DB = 3; MX = 0; } A = callA; PC = callTo; callTo = -1; bookHook(); return; }   // the cathedral returns near, so by way of an RTL
        if (PC == 0x01B263) { battles++; homeCount = 0; inBattle = true; }
        if (PC == 0x00C896) steps++;
        if (PC == 0x00C911) homeCount++;
        if (PC == 0x00C911) inBattle = false;
        if (PC == 0x00D24C && seenId < 0) seenId = w2(0xA12);
        if (PC == 0x0382C2 && textId >= 0) { wram[0xA22] = (u8)textId; wram[0xA24] = (u8)(textId >> 8 & 63); wram[0xA26] = (u8)(textId >> 14); textId = -1; }
        if (PC == 0x00D24C && talkId >= 0) { wram[0xA12] = (u8)talkId; wram[0xA13] = (u8)(talkId >> 8); talkId = -1; }
        if (PC == 0x00C902 && tripPos >= 0) {
            wram[0x70C] = (u8)tripPos; wram[0x70D] = (u8)(tripPos >> 8); if (tripArea >= 0) wram[0x710] = (u8)tripArea; if (tripDir >= 0) wram[0x40D] = wram[0x40E] = (u8)tripDir;
            wram[0x712] = 0x80; wram[0x719] = 0xFF; tripPos = -1; PC = 0x00C8DC;
        }
        if (fightGroup >= 0 && PC == 0x00D308) wram[0x712] = 0x80;
        if (fightGroup >= 0 && PC == 0x00D313) fC = 1;
        if (fightGroup >= 0 && PC == 0x00D319) { wram[0x455] = (u8)(fightSize & 15); wram[0x456] = (u8)(fightSize >> 4); wram[0x457] = (u8)fightGroup; fightGroup = -1; fC = 1; }
    }
    // Test entry points for game 2, used from a dungeon corridor. A step forward lands on the chosen square instead.
    static readonly int[] goX = { 0, 1, 0, -1 }, goY = { -1, 0, 1, 0 };
    static int[] lastPC = new int[262144]; static int lastN;
    static bool fuseLog; static int picId = -1, picAt = 0; static int labFrom = -1, fuseLo, fuseHi;
    static int callTo = -1, callA, scriptAt = -1;
    static System.Collections.Generic.HashSet<int> fxSeen = new System.Collections.Generic.HashSet<int>();
    static bool twoGame { get { return idleVar == 0x097C; } }
    static int talkEnd = -1; static bool stackAsk; static System.Collections.Generic.Dictionary<int, int> hot;
    static void Hook2() {
        if (PC == 0x3B8DEF && talkEnd >= 0) { set2(0x3F5, talkEnd); talkEnd = -1; }
        if (stackAsk && PC == 0x008236) { stackAsk = false; Console.Write("idle, S {0:X4}:", S); for (int q = 1; q < 70 && S + q < 0x2000; q++) Console.Write(" {0:X2}", wram[S + q]); Console.WriteLine(); }
        if (hot != null) { int h0; hot.TryGetValue(PC, out h0); hot[PC] = h0 + 1; }
        if (PC == 0x028410 && callTo >= 0) { push8(2); push16(0x840F); A = callA; MX = 0; PC = callTo; callTo = -1; bookHook(); return; }   // runs one of the game's own routines
        if (PC == 0x03ADA0 && scriptAt >= 0) { set2(0x90, scriptAt); scriptAt = -1; }
        if (PC == 0x3B8085) { battles++; homeCount = 0; inBattle = true; }
        if (PC == 0x028410) { homeCount++; inBattle = false; }
        if (PC == 0x0286DB) {
            steps++;
            if (tripPos >= 0) {
                if (tripDir >= 0) wram[0xFB] = (u8)tripDir;
                int f = wram[0xFB] & 3; wram[0x418] = (u8)((tripPos & 255) - goX[f]); wram[0x419] = (u8)((tripPos >> 8) - goY[f]); tripPos = -1; homeCount = 0;
            }
        }
        if (PC == 0x3BAF13 && Environment.GetEnvironmentVariable("HIT") != null) Console.WriteLine("hit {0} attack {1} buffs {2:X4}", w2(0x882), w2(0xDE), w2(0x1056));
        if (PC == 0x03B07E && seenId < 0) seenId = A & 0xFFFF;
        if (PC == 0x03B07E && talkId >= 0) { A = talkId; talkId = -1; memOpen = 0; memHook(); }
        if (fightGroup >= 0 && PC == 0x3BBF77) fC = 0;
        if (fightGroup >= 0 && PC == 0x3BBFCB) { A = A & 0xFF00; wram[0x354] = 0x80; }
        if (fightGroup >= 0 && PC == 0x3B80C7) { wram[0x79F] = (u8)fightGroup; wram[0x7A0] = (u8)(fightGroup >> 8); wram[0x7A1] = (u8)fightSize; wram[0x7A2] = (u8)(fightSize >> 8); fightGroup = -1; }
    }
    static byte[] marked; static int wwLo, wwHi; static byte[] wwOld = new byte[131072];
    // Game 1: "labels" watches the word over the walking view (EXIT, UP STAIR ...) against the square stood on
    static bool labWatch; static string labOld = ""; static int labBad;
    static void Labels() {
        var sb = new System.Text.StringBuilder(); bool any = false;
        for (int i = 0; i < 8; i++) { int c = vram[0x799C + i * 2]; if (c != 0) any = true; sb.Append(c == 0 ? " " : c == 0xC0 ? "E" : c == 0xDC ? "X" : c == 0xEE ? "I" : c == 0xC9 ? "T" : c.ToString("x2")); }
        string s = any ? sb.ToString().Trim() : ""; int k = wram[0x711] & 15, t = rom[0x59EF + k];
        var w = new System.Text.StringBuilder(); if (t < 10) for (int i = 0; i < 8; i++) { int c = rom[0x59FF + t * 16 + i * 2]; w.Append(c >= 0x0B && c < 0x25 ? (char)(c + 54) : c == 0xCF ? ' ' : '?'); }
        string want = w.ToString().Trim();
        labBad = s != want && s != "" && (ppu[0] & 128) == 0 ? labBad + 1 : 0;
        string now = s + "|" + want;
        if (now != labOld) { Console.WriteLine("label [{0}] square [{1}] kind {2:X2} pos {3:X4} area {4:X2} frame {5}", s, want, wram[0x711], w2(0x70C), wram[0x710], frameNo); labOld = now; }
        if (labBad == 20) Console.WriteLine("STRAY [{0}] square [{1}] kind {2:X2} pos {3:X4} area {4:X2} frame {5} mode {6} main {7:X2}", s, want, wram[0x711], w2(0x70C), wram[0x710], frameNo, ppu[5] & 7, ppu[0x2C]);
    }
    static bool txOn, txTalk; static int txId, txDone, txPrev, txLines; static string[] txRow = { "", "", "", "" };
    static void TextWatch() {   // game 2: what its message window does while "texts" plays messages
        if (PC == 0x03B1E1) { int w = w2(0x504); if ((w & 0x7F00) == 0) { int c = memLetter(w & 0xFF); txPrev = w & 0xFF; int r = w2(0x50A) >> 4; if (r < 4) txRow[r] += c > 0 ? (char)c : '~'; } else { if (w == 0x4001) txLines++; txPrev = 0; } }
        if (PC == 0x03B2AE) Console.WriteLine("{0:X4} {1} after \"{2}\"", txId, txPrev != 0 && (w2(0x504) & 0x3FF) != 0 && (w2(0x504) & 0x3FF) != 0x51 ? "EDGE" : "edge at a space", txRow[Math.Min(3, w2(0x50A) >> 4)]);
        if (PC == 0x03B691) for (int i = 0; i < 4; i++) txRow[i] = "";
        if (PC == 0x03B6EC) { bool any = false; foreach (char c in txRow[0]) if (char.IsLetterOrDigit(c)) any = true; if (any) Console.WriteLine("{0:X4} unread \"{1}\"", txId, txRow[0]); txRow[0] = txRow[1]; txRow[1] = txRow[2]; txRow[2] = ""; }
        if (PC == 0x03B200 && txTalk) { int k = w2(0x504) & 0x3FF; if (k == 0xF || k == 0x14 || k == 0x61 || k == 0xE || k == 0) { set2(0x504, 0xFFFF); S += 2; PC = 0x03B205; } else if (k != 0x65 && k != 0x66 && k != 0x67 && k != 0x68 && k != 0x63) { S += 2; PC = 0x03B205; } }
        if (PC == 0x03B0B1 && talkId < 0 && txDone == 0) { txDone = 1; if (txTalk) wram[0x523] = 1; }
        if (PC == 0x03B0CF && txDone == 1) { txDone = 2; wram[0x523] = 0; }
    }
    static int lowAt = -1, lowOp; static string lowName;
    static readonly System.Collections.Generic.HashSet<int> lowText = new System.Collections.Generic.HashSet<int>();
    static u8[] numOld = new u8[196608]; static int numBad, numRuns;
    static byte[] sceneNumOld = new byte[196608];
static void OldOne() {
    int k, x, y, r, px, d, glow = sceneGlow();   // where it gets lighter with distance the floor has that in its colours, so only one of them is used
    int area = wram[0x710], roof, ground, beam;
        roof = scenePlain(0, 20); ground = scenePlain(90, 111); beam = roof;
    if (area == 11 || area == 12 || area == 15 || area == 18) for (y = 24; y < 42 && beam == roof; y++) beam = scenePix(1, 2, 128, y);   // the steel gates have beams across
    if (sceneTall() > 43) {
        int top = sceneTop();
        for (k = 0; k < 4; k++) for (y = 0; y < 128; y++) for (x = 0; x < 128; x++) {
            r = top + y; px = 64 + x;
            if (y >= 104) {
                d = 1280 - ((y - 104) * 2 + 1) * 512 / 48; r = 65 + 23 * 1280 / d; if (r < 90) r = 90; px = 128 + (x - 64) * 1280 / d;
                if (px < 64) px = 64; if (px > 191) px = 191;
                d = k == 0 ? ground : scenePix(k, 0, px, r);
            } else if (k == 0) d = y >= 68 && y < 71 && beam != roof ? beam : sceneTall() == 56 && y == 68 ? scenePix(1, 1, 128, 32) : sceneTall() == 56 && y == 75 ? scenePix(1, 1, 128, 16) : roof;   // the temple has a panel in every square
            else if (r < 0) d = scenePix(k, 1, 128 + ((x - 64) >> 1), 65 + ((r - 65) >> 1));   // above the screen: from the same wall one square farther
            else d = scenePix(k, 0, px, r > 87 ? 87 : r);
            sceneNumOld[k * 16384 + y * 128 + x] = (u8)d;
        }
        return;
    }
    for (k = 0; k < 4; k++) for (y = 0; y < 116; y++) for (x = 0; x < 128; x++) {
        int kind = k, far = 0;
        px = 64 + x; r = 22 + y;
        if (y >= 66 && y < 68) r = 87;
        if (y >= 68) {
            d = 1280 - ((y - 68) % 24 * 2 + 1) * 512 / 48;               // distance from the eye, 1024 = one square
            r = y < 92 ? 65 - 43 * 1280 / d : 65 + 23 * 1280 / d;
            px = 128 + (x - 64) * 1280 / d;
            if (r < 0) r = 0; if (y < 92 && r > 20) r = 20; if (y >= 92 && r < 90) r = 90;   // without the line along the wall
            if (px < 64) px = 64; if (px > 191) px = 191;
        }
        d = glow != 0 ? scenePix(1, 1, 128, y < 92 ? 0 : 111) : y >= 92 ? ground : y < 71 ? beam : roof;
        sceneNumOld[k * 16384 + y * 128 + x] = (u8)(k == 0 || (glow != 0 && y >= 68) ? d : scenePix(kind, far, px, r));
    }
}
    static void OldNumbers() {
    int f, k, x, y, r, px, d, e, top = sceneTop(), rows = sceneEnd() - top + 1, roof = 65 - sceneTall();
    sceneViews();
    for (f = 0; f < 3; f++) for (k = 0; k < 4; k++) for (y = 0; y < 116; y++) for (x = 0; x < 128; x++) {
        if (y < (k == 0 ? 68 : rows > 68 ? rows : 68)) {
            r = top + (y < rows ? y : rows - 1); e = r < 0 && f == 0 ? 1 : f;   // what is above the screen comes from the wall one square farther
            d = 65 + ((r - 65) >> e); px = 128 + ((x - 64) >> e);
            if (k == 0) d = 0; else { int n = scenePix(k, e, px, d); d = (r < roof || r > 87) && n == scenePix(0, 0, px, d) ? n | 128 : n; }
        }
        else {
            d = 1280 - ((y - 68) % 24 * 2 + 1) * 512 / 48;               // distance from the eye, 1024 = one square
            r = y < 92 ? 65 - 43 * 1280 / d : 65 + 23 * 1280 / d; px = 128 + (x - 64) * 1280 / d;
            if (sceneBoards() == 0) { r = y < 92 ? (y - 68) % 12 : 111 - (y - 92) % 12; px = 64 + x; }   // rock and flesh: the pattern of the nearest rows
            if (r < 0) r = 0; if (r > 111) r = 111; if (px < 64) px = 64; if (px > 191) px = 191;
            d = scenePix(0, 0, px, r);
        }
        numOld[f * 65536 + k * 16384 + y * 128 + x] = (u8)d;
    }
}
    static int lightBad; static int OldLight(int far) {
    if (sceneTwo() != 0 && far == 3) { int a = OldLight(1), b = OldLight(2); return a > 0 ? b * b / a : 0; }   // game 2 has no wall there
    int x, y, sum = 0, top = far == 0 ? 24 : far == 1 ? 45 : far == 2 ? 56 : 61, end = far == 0 ? 86 : far == 1 ? 76 : far == 2 ? 70 : 67, half = far == 0 ? 60 : far == 1 ? 30 : far == 2 ? 15 : 7;
    for (y = top; y < end; y++) for (x = 128 - half; x < 128 + half; x++) { int c = pal[scenePix(1, far, x, y) & 255]; sum += (c >> 11 & 31) + (c >> 6 & 31) + (c >> 1 & 31); }
    return sum * 100 / ((end - top) * half * 2);
}
    static readonly bool colDo = System.Environment.GetEnvironmentVariable("COLCOUNT") == "1"; static int[] colOld, colHist = new int[256]; static int colAny, colUsed, colInk, colSeen, colGfx, colGfxOld; static bool[] colNow = new bool[128];
    static readonly bool sndDo = System.Environment.GetEnvironmentVariable("SND") == "1"; static int[] sndCpu = new int[4], sndDsp = new int[128];
    static void Snd(int r, int v) { if (!sndDo) return; if (r >= 0x100) { System.Console.WriteLine("S " + frameNo + " port " + (r & 3) + " = " + v.ToString("X2") + " pc " + PC.ToString("X6")); return; }
        if (r == 0x4C && v != 0) { var s = new System.Text.StringBuilder("S " + frameNo + " kon"); for (int i = 0; i < 8; i++) if ((v >> i & 1) != 0) s.Append(" " + i + ":src" + dsp[i * 16 + 4].ToString("X2") + ",p" + (dsp[i * 16 + 2] | dsp[i * 16 + 3] << 8).ToString("X4") + ",vol" + dsp[i * 16].ToString("X2") + "/" + dsp[i * 16 + 1].ToString("X2") + ((dsp[0x3D] >> i & 1) != 0 ? ",NOISE" + (dsp[0x6C] & 31) : "") + ((dsp[0x2D] >> i & 1) != 0 ? ",PMON" : "")); System.Console.WriteLine(s); }
        if (r == 0x3D && v != 0) System.Console.WriteLine("S " + frameNo + " noise voices " + v.ToString("X2") + " rate " + (dsp[0x6C] & 31)); }
    static readonly bool npcTrace = System.Environment.GetEnvironmentVariable("NPCT") == "1", npcDo = System.Environment.GetEnvironmentVariable("NPC") == "1"; static int npcX = -1, npcY, npcAt, npcWas, npcRealX = -1, npcRealY, npcRealAt, npcOn, npcFlat; static System.Collections.Generic.List<string> npcLog = new System.Collections.Generic.List<string>();
    static string PalSum() { string r = ""; for (int k = 0; k < 16; k++) { int s = 0; for (int i = 0; i < 16; i++) { int c = cgram[k * 16 + i]; s += (c & 31) + (c >> 5 & 31) + (c >> 10 & 31); } r += s + ","; } return r; }
    static string oddWas = "", oddLine = ""; static int oddRun, sprRun, sprAt; static string sprWas = "";
    static void Odd() {   // in fights: what differs from the view as it was built
        bool two = twoGame; if ((two ? wram[0x7A5] & 1 : inFight) == 0 || sceneBuilt == 0) return; int at = two ? 0x8000 : 0x5000, n = 0, palo = 0, x = 0, to = -1, from = -1; bool one = true;
        for (int i = 0; i < 896; i += 2) { int a = sceneMap[i] | sceneMap[i + 1] << 8, b = vram[at + i] | vram[at + i + 1] << 8; if (a == b) continue; n++; x |= a ^ b; if (((a ^ b) & ~0x1C00) == 0) { palo++; int p = b >> 10 & 7, q = a >> 10 & 7; if (to < 0) { to = p; from = q; } else if (to != p || from != q) one = false; } }
        string s = n == 0 ? "" : "kind " + (palo == n ? "colour " + from + ">" + to + (one ? "" : " mixed") : "tiles " + (n > 330 ? "most" : "some")) + " hidden " + (sceneOn == 2 ? 1 : 0) + " busy " + (sceneBusy > 0 ? 1 : 0) + " on " + (sceneOn != 0 ? 1 : 0);
        if (s != "" && s != oddWas && palo == n) { string r = "RATIO " + (two ? wram[0xFF] : wram[0x710]).ToString("X2"); for (int i = 1; i < 16; i++) r += " " + pal[from * 16 + i].ToString("X4") + ">" + pal[to * 16 + i].ToString("X4"); System.Console.WriteLine(r); }
        { string q = ""; int h = 7; for (int i = 128; i < 256; i++) h = h * 31 + pal[i]; q = h.ToString("X"); if (q != sprWas) { sprRun++; System.Console.WriteLine("SPR after " + (frameNo - sprAt)); sprWas = q; sprAt = frameNo; } }
        if (s != oddWas) { if (oddWas != "") System.Console.WriteLine("ODD " + oddWas + " frames " + oddRun + " until " + frameNo); oddWas = s; oddRun = 0; } oddRun++;
    }
    static void Npc() {   // NPC=1: how long is a square seen in 3D before the person on it appears?
        if (npcTrace) System.Console.WriteLine("T " + frameNo + " stay " + sceneStay + " cut " + sceneCut + " on " + sceneOn + " odd " + sceneOdd + " busy " + sceneBusy + " eye " + sceneX() + "," + sceneY() + " real " + wram[0x70C] + "," + wram[0x70D] + " person " + scenePerson() + " bright " + bright[60] + " fix " + fixedCol[0].ToString("X") + " math " + ppu[0x31].ToString("X2") + " ts " + ppu[0x2D].ToString("X2") + " pal " + PalSum() + " fight " + fighting());
        int x = sceneX(), y = sceneY(), rx = wram[twoGame ? 0x418 : 0x70C], ry = wram[twoGame ? 0x419 : 0x70D] & 63, p = fighting() == 0 && (ppu[5] & 7) == 1 && bright[60] > 0 ? (scenePerson() != 0 ? 1 : sceneOn == 1 && sceneOdd >= 7 ? 2 : sceneOn == 0 ? 3 : 0) : 0;
        if (x != npcX || y != npcY) { npcX = x; npcY = y; npcAt = frameNo; } if (rx != npcRealX || ry != npcRealY) { npcRealX = rx; npcRealY = ry; npcRealAt = frameNo; }
        if (p != 0 && npcWas == 0 && frameNo - npcRealAt < 400) npcLog.Add("NPC how " + p + " square " + rx + "," + ry + " map " + (twoGame ? wram[0x41A] : wram[0x710]).ToString("X2") + " kind " + (twoGame ? rom[0x2BDE6 + ry * 256 + rx * 2] & 63 : sceneKind(rx, ry) & 15) + " does " + sceneDoes(rx, ry) + " moved " + (frameNo - npcRealAt) + " eye " + (frameNo - npcAt) + " on " + npcOn + " stay " + sceneStay + " frame " + frameNo);
        npcWas = p; npcOn = sceneOn;
    }
    static readonly bool cenDo = System.Environment.GetEnvironmentVariable("CENSUS") == "1"; static System.Collections.Generic.SortedDictionary<string, int[]> cen = new System.Collections.Generic.SortedDictionary<string, int[]>();
    static void Census() {   // CENSUS=1: which of the sprites the app takes for frames are seen in the view, with their numbers and places
        if ((ppu[5] & 7) != 1 || (ppu[0x2C] & 16) == 0) return; int first = twoGame ? 32 : 64;
        for (int n = 0; n < 128; n++) { int y = oam[n * 4 + 1], ex = oam[512 + (n >> 2)] >> ((n & 3) * 2) & 3, x = oam[n * 4] - ((ex & 1) << 8), at = oam[n * 4 + 3]; if (y >= 116 || x <= -32) continue;
            string k = (n < first ? "frame " : "demon ") + (fighting() != 0 ? "fight" : "walk ") + " pr" + (at >> 4 & 3) + " pal" + (at >> 1 & 7) + " tile" + ((at & 1) << 8 | oam[n * 4 + 2] & 0xF0).ToString("X3") + ((ex & 2) != 0 ? "L" : "s"); int[] v; if (!cen.TryGetValue(k, out v)) cen[k] = v = new int[]{ 0, 999, 0, 999, -999, 999, 0, 0 };
            v[0]++; v[1] = Math.Min(v[1], n); v[2] = Math.Max(v[2], n); v[3] = Math.Min(v[3], x); v[4] = Math.Max(v[4], x); v[5] = Math.Min(v[5], y); v[6] = Math.Max(v[6], y); v[7] = frameNo; }
    }
    static void ColCount() {   // COLCOUNT=1: which colours change while game 2 shows its corridor, and does the corridor use them?
        if (sceneOn == 0) return; if (!twoGame) { if (frameNo % 7 != 0) return; numRuns++; sceneNumbers(); OldOne(); int bad = 0; for (int i = 0; i < 65536; i++) if ((i & 16383) < (sceneTall() > 43 ? 16384 : 116 * 128) && sceneNum[i] != sceneNumOld[i]) bad++; numBad += bad; for (int i = 0; i < 4; i++) lightBad += sceneLight(i) != OldLight(i) ? 1 : 0; return; } for (int i = 0; i < 4; i++) if (sceneLight(i) != OldLight(i)) lightBad++; if (!twoGame) { numRuns++; return; } int g = 0; sceneNumbers(); if (true) { numRuns++; OldNumbers(); for (int i = 0; i < 196608; i++) if ((i & 65535) % 16384 < 116 * 128 && numOld[i] != sceneNum[i]) numBad++; } for (int i = 0; i < 3 * 65536; i++) g = g * 31 + sceneNum[i]; int[] now = new int[240]; for (int i = 0; i < 128; i++) now[i] = pal[i]; for (int i = 0; i < 112; i++) now[128 + i] = sceneInk[i];
        if (g != colGfxOld || colOld == null) { colGfxOld = g; colGfx++; for (int i = 0; i < 128; i++) colNow[i] = false; for (int i = 0; i < 3 * 65536; i++) colNow[sceneNum[i] & 127] = true; }
        colSeen++; if (colOld != null) { bool any = false, used = false, ink = false; for (int i = 16; i < 240; i++) if (now[i] != colOld[i]) { any = true; colHist[i]++; if (i >= 128) ink = true; else if (colNow[i]) used = true; } if (any) colAny++; if (used) colUsed++; if (ink) colInk++; }
        colOld = now;
    }
    static readonly string[] goWord = { "there", "ON THE CITY MAP", "NO WAY", "STUCK, no control", "TIME IS UP", "", "STOPPED" }; static bool goQuiet;
    static string Here() { return string.Format("{0:X2} {1:X2} map {2:X2} frame {3}", wram[twoGame ? 0x418 : 0x70C], wram[twoGame ? 0x419 : 0x70D], wram[twoGame ? 0x41A : 0x710], frameNo); }
    static bool IsPit(int p) { return twoGame && (rom[0x2BDE5 + 1 + (p >> 8) * 256 + (p & 255) * 2] & 63) == 5; }
    static int Slide(int p, int goal, System.Collections.Generic.HashSet<int> seen) {   // the moving floors of game 2, kinds 12-15: north, east, south, west. Where one ends up
        if (!twoGame) return p; for (int n = 0; n < 64; n++) { if (seen != null) seen.Add(p); if (p == goal) return p; int k = (rom[0x2BDE5 + 1 + (p >> 8) * 256 + (p & 255) * 2] & 63) - 0x12; if (k < 0 || k > 3 || sceneWall(p & 255, p >> 8, k) == 1) return p; p += k == 0 ? -256 : k == 1 ? 1 : k == 2 ? 256 : -1; } return -1;
    }
    static bool IsLift(int p) { return twoGame && (rom[0x2BDE5 + 1 + (p >> 8) * 256 + (p & 255) * 2] & 63) == 12; }
    static int GoTo(int gx, int gy, int time, int down) {   // 0 there, 1 on the street map, 2 no way, 3 no control any more, 4 time is up, 6 the game stopped. down: lines to go down in the first menu met
        int i, first = goPicked, lim = frameNo + time, last, been = 0, press = 0, same = 0, was = -1, liftN = 0, beltN = 0; var shut = new System.Collections.Generic.HashSet<int>(); var used = new System.Collections.Generic.Dictionary<int, int>(); int[] ox = { 0, 1, 0, -1 }, oy = { -1, 0, 1, 0 };
        for (i = 0; i < 300 && (i < 30 || frameNo - dbgFree > 2 && frameNo - dbgOver > 2); i++) if (!Frame(0)) return 6; last = frameNo; Told();
while (frameNo < lim) {
    int px = wram[twoGame ? 0x418 : 0x70C] & 127, py = wram[twoGame ? 0x419 : 0x70D] & 63, dir = wram[twoGame ? 0xFB : 0x40D] & 3, pos = py << 8 | px, btn = 0, held = 4, gap = 8; bool free = frameNo - dbgFree < 3 && fighting() == 0;
    if (px == gx && py == gy) been = 1;
    if (free && been != 0) { return 0; }
    if (free && beltN < 40 && Slide(pos, -1, null) != pos) { beltN++; for (i = 0; i < 4; i++) { botFight = frameNo + 1; if (!Frame(0)) return 6; } continue; } if (free) beltN = 0;
    if (free) {
        last = frameNo; liftN = 0; if (pos == was) { if (++same > 3) { shut.Add(goAim); same = 0; } } else same = 0; was = -1;
        var from = new System.Collections.Generic.Dictionary<int, int>(); var q = new System.Collections.Generic.Queue<int>(); q.Enqueue(pos); from[pos] = -1; int goal = gy << 8 | gx;
        while (q.Count > 0 && !from.ContainsKey(goal)) { int p = q.Dequeue(), x = p & 255, y = p >> 8; for (i = 0; i < 4; i++) { int nx = x + ox[i], ny = y + oy[i], np = ny << 8 | nx; if (sceneWall(x, y, i) == 1 || nx < 0 || ny < 0 || nx > 127 || ny > 63 || shut.Contains(p * 4 + i)) continue; np = Slide(np, goal, null); if (np < 0 || from.ContainsKey(np) || np != goal && IsPit(np)) continue; from[np] = p * 4 + i; q.Enqueue(np); } }
        if (!from.ContainsKey(goal)) return 2;
        int w = goal, way = 0; while (from[w] >= 0) { way = from[w] & 3; w = from[w] >> 2; }
        int turn = (way - dir) & 3; btn = turn == 0 ? 0x0800 : turn == 3 ? 0x0200 : 0x0100; if (turn == 0) { held = 6; gap = twoGame ? 14 : 34; was = pos; goAim = pos * 4 + way; int un; used.TryGetValue(goAim, out un); used[goAim] = un + 1; if (un >= 3) shut.Add(goAim); } else if (!twoGame) gap = 26;
    } else if (frameNo - dbgOver < 3) { if (++press > 3) return 1; }
    else if (twoGame && fighting() == 0 && IsLift(pos)) { int l = wram[0x613], to = goQuiet ? down : goPick; gap = 30; if (liftN == 0 && frameNo - last < 300) { btn = 0; held = 0; gap = 2; } else if (liftN < 14 && l != to) { btn = l > to ? 0x0800 : 0x0400; liftN++; } else if (liftN < 20) { btn = 0x0080; gap = 240; liftN = 20; } else { btn = 0x8000; gap = 60; } }   // an elevator: one floor is picked, then B leaves it
    else if (twoGame && fighting() == 0 && wram[0x38A] == 5 && wram[0x38C] == 2) { btn = 0x8000; gap = 40; }   // the menu of the maze was opened by a press too many
    else if (twoGame && fighting() == 0 && frameNo - last < 130) { btn = 0; held = 0; gap = 2; }
    else { press++; btn = Choose(goQuiet ? (goPicked == first ? down : 0) : goPick); if (twoGame && press > 50 && press % (fighting() == 0 ? 5 : 7) == 0) btn = 0x0400; if (fighting() == 0 && frameNo - last > (twoGame ? 4000 : 1500) && (frameNo - last) / 300 % 3 == 0) { btn = 0x8000; gap = 50; } if (fighting() == 0 && frameNo - last > 5000 && press % 7 == 0) btn = 0x0400; }
    if (frameNo - last > (fighting() != 0 ? 60000 : 30000)) return 3;
    for (i = 0; i < held + gap; i++) { botFight = frameNo + 1; if (!Frame(i < held ? btn : 0)) return 6; }
    Told();
}
        return 4;
    }
    static int sought = -1; static byte[] seekHad; static bool Flag(int n) { return (wram[(twoGame ? 0xE00 : 0x7C0) + (n >> 3)] >> (n & 7) & 1) != 0; }
    static readonly System.Collections.Generic.HashSet<int> seekSkip = new System.Collections.Generic.HashSet<int>(new int[] { 0, 1, 2, 3, 4, 0xC, 0xFE, 0xFF });   // where the player is, not what happened
    static bool Sought() { if (sought < 0) return false; if (Flag(sought)) return true; for (int k = 0; k < 256; k++) if (seekHad[k] == 0 && Flag(k) && !seekSkip.Contains(k)) return true; return false; }   // the flag, or any other progress
    static void Back(object[] o, bool street) { Restore(o); inFight = 0; foeCount = 0; dbgFree = frameNo - 1000; dbgOver = street ? frameNo : frameNo - 1000; }
    // From a street map: every street, with real buttons. For each way in the state right after it
    static readonly int[] hop = new int[4]; static int hopH = -1, hopV = -1, hopW = -1;
    static int hopOf(object[] o) { if (hopH < 0) for (int i = 0; i < fields.Count; i++) { if (fields[i].Name == "hofs") hopH = i; if (fields[i].Name == "vofs") hopV = i; } if (twoGame) { if (hopW < 0) for (int i = 0; i < fields.Count; i++) if (fields[i].Name == "wram") hopW = i; var ow = (u8[])o[hopW]; return ow[0x787] << 24 | ow[0x70A] << 16 | (ow[0x722] & 128) << 8 | ow[0x70C]; } return hopH < 0 || hopV < 0 ? 0 : ((int[])o[hopH])[1] << 16 | ((int[])o[hopV])[1] & 0xFFFF; }   // where a kept state stands; hop: how one step in each direction changes it, so squares seen already need no step
    static string Bag() { string s = ""; if (!twoGame) for (int k = 0x782; k < 0x7BE && wram[k + 1] != 0; k += 2) s += wram[k].ToString("X2") + "x" + wram[k + 1] + " "; return s; }
    static int streetAt = -1;
    static int Spot() { return twoGame ? wram[0x787] << 24 | wram[0x70A] << 16 | (wram[0x722] & 128) << 8 | wram[0x70C] : hofs[1] << 16 | vofs[1] & 0xFFFF; }   // game 2's picture stops at the edge of its map, the player does not
    static System.Collections.Generic.List<object[]> Streets(System.Collections.Generic.HashSet<int> seenAt, int gx, int gy, ref int nodes) {
        var res = new System.Collections.Generic.List<object[]>(); int[] key = { 0x0800, 0x0100, 0x0400, 0x0200 }; var ways = new System.Collections.Generic.HashSet<int>(); var q = new System.Collections.Generic.Queue<object[]>(); int i;
        for (i = 0; i < 30; i++) if (!Frame(0)) return res; if (!seenAt.Add(Spot())) return res; q.Enqueue(Snap());
        while (q.Count > 0 && nodes++ < 8000) { var here = q.Dequeue();
            for (int k = 0; k < 4; k++) { int gu = hopOf(here); if (!twoGame && hop[k] != 0 && gu != 0 && seenAt.Contains(gu + hop[k])) continue; Back(here, true); int old = Spot(), now = old, still = 0; bool gone = false;
                for (i = 0; i < 90 && still < 6; i++) { if (!Frame(i < 6 || twoGame && now == old && i < 30 ? key[k] : 0)) break; int at = Spot(); if (at == now) { if (i > (twoGame ? now == old ? 30 : 22 : 8)) still++; } else still = 0; now = at; if (frameNo - dbgOver > 6) { gone = true; break; } }
                if (!gone) { if (twoGame && askLog == 9 && now != old) Console.WriteLine("STEP from " + old.ToString("X8") + " step " + key[k].ToString("X4") + " to " + now.ToString("X8")); if (now != old && hop[k] == 0 && (twoGame && now >> 24 != old >> 24 ? 9 : 0) + Math.Abs((now >> 16) - (old >> 16)) + Math.Abs((now & 0xFFFF) - (old & 0xFFFF)) == (twoGame ? 1 : 16)) hop[k] = now - old; if (now != old && seenAt.Add(now)) { q.Enqueue(Snap()); if ((now & 0xFF00FF) == streetAt) { res.Clear(); res.Add(Snap()); return res; } } continue; }
                object[] gate = twoGame ? Snap() : null; bool boxed = false; for (int rep = 0; rep < 2; rep++) { if (rep > 0) { if (!boxed) break; Back(gate, false); }   // a question in the street: both answers are tried
                dbgFree = dbgOver = frameNo - 1000; string bag = Bag(); int sb = 0; goPicked = 0; pickStep = 0; for (i = 0; i < (twoGame ? 14000 : 6000) && frameNo - dbgFree > 3 && frameNo - dbgOver > 3; i++) { botFight = frameNo + 1; if (i % 20 == 0) sb = twoGame && wram[0x906] == 1 && wram[0x80E] == 4 && (wram[0x80B] ^ wram[0x80D]) == 4 ? Choose(rep > 0 && goPicked == 0 ? 1 - Math.Min(goPick, 1) : goPick) : 0x0080; if (i > 120 && fighting() == 0 && wram[0x906] == 1 && wram[0x80E] == 4 && (wram[0x80B] ^ wram[0x80D]) == 4) boxed = true; if (!Frame(i > 120 && i % 20 < 4 ? sb : 0)) break; } if (frameNo - dbgFree > 3 && frameNo - dbgOver > 3) { if (askLog == 9) Console.WriteLine("LOST from " + old.ToString("X8") + " step " + key[k].ToString("X4")); if (lostN < 9) { ++lostN; Pic("build/story/lost" + System.Diagnostics.Process.GetCurrentProcess().Id % 100 + "_" + lostN + ".png"); }; continue; } if (Sought()) { res.Clear(); res.Add(Snap()); return res; }
                if (frameNo - dbgOver <= 3) { for (i = 0; i < 40; i++) if (!Frame(0)) return res; if (Bag() != bag) Console.WriteLine("BAG " + bag + " > " + Bag() + " moon " + wram[0x40A].ToString("X2") + " at " + now.ToString("X8")); now = Spot(); { string fl = ""; if (twoGame) { var ow = (u8[])here[hopW]; for (int f = 0; f < 256; f++) if (((ow[0xE00 + (f >> 3)] >> (f & 7) & 1) != 0) != Flag(f) && !seekSkip.Contains(f)) fl += (Flag(f) ? " +" : " -") + f.ToString("X2"); if (fl != "" || askLog == 9) Console.WriteLine("SCENE from " + old.ToString("X8") + " step " + key[k].ToString("X4") + " to " + now.ToString("X8") + fl); } } if (streetAt >= 0 && (now & 0xFF00FF) == streetAt) { streetKey = key[k]; res.Clear(); res.Add(here); return res; } if (seenAt.Add(now) || now == old && seenAt.Add(0x40000000 | now)) q.Enqueue(Snap()); continue; }
                int px = wram[twoGame ? 0x418 : 0x70C], py = wram[twoGame ? 0x419 : 0x70D] & 63, map = wram[twoGame ? 0x41A : 0x710]; if (ways.Add(map << 16 | py << 8 | px)) { res.Add(Snap()); if (askLog == 9) Console.WriteLine("WAY " + px.ToString("X2") + "," + py.ToString("X2") + " map " + map.ToString("X2") + " from " + old.ToString("X8") + " nodes " + nodes); if (px == gx && py == gy) return res; } } } }
        return res;
    }
    static System.Collections.Generic.HashSet<int> Reach(int from) {
        int[] ox = { 0, 1, 0, -1 }, oy = { -1, 0, 1, 0 }; var belt = new System.Collections.Generic.HashSet<int>(); var s = new System.Collections.Generic.HashSet<int>(); var q = new System.Collections.Generic.Queue<int>(); q.Enqueue(from); s.Add(from);
        while (q.Count > 0) { int p = q.Dequeue(), x = p & 255, y = p >> 8; for (int i = 0; i < 4; i++) { int nx = x + ox[i], ny = y + oy[i]; if (sceneWall(x, y, i) == 1 || nx < 0 || ny < 0 || nx > 127 || ny > 63) continue; int np = Slide(ny << 8 | nx, -1, belt); if (np >= 0 && s.Add(np) && !IsPit(np)) q.Enqueue(np); } } s.UnionWith(belt); return s;
    }
    static int botFight; static void Auto() { }   // the cursor on AUTO
    static bool stayIn;
    static int armSword { get { string s = Environment.GetEnvironmentVariable("SWORD"); return s == null ? 1 : Hex(s); } }
    static void Arm() { int n = twoGame ? 2 : 4; for (int k = 0; k < n; k++) { int x = 0x1000 + k * 0x60; if ((wram[x + 1] & 0xC0) != 0xC0) continue; int hp = twoGame ? 0x10 : 0x2E; if (w2(x + hp + 2) < 900) { set2(x + hp + 2, 900); set2(x + hp + 6, 300); } if (twoGame) for (int j = 0x19; j < 0x1F; j++) if (wram[x + j] < 25) wram[x + j] = 25; if (!twoGame) { if ((w2(x + 0x42) & 0x8000) != 0 || w2(x + 0x42) == 1) set2(x + 0x42, armSword); for (int j = 0; j < 6; j++) if (w2(x + 0x10 + j * 2) != 30) set2(x + 0x10 + j * 2, 30); } } debugHeal(1); }
    static bool pickHeld; static string codeNow = ""; static int streetKey; static string[] codes = { "" }; static int codeAt, codeGap, codeOf; static int lostN; static int askLog; static int goPicked, pickWas = -1, pickStep; static bool pickTwo; static int[] goPicks = { 0 }; static int goPick { get { return goPicks[Math.Min(goPicked, goPicks.Length - 1)]; } } static int Line9() { return wram[twoGame ? 0x613 : 0x9F3]; }
    static int Choose(int want) {   // probes with down: if the cursor moves it is a list; then to the wanted line and A. In fights always A
        if (fighting() != 0) { pickStep = 0; Auto(); return 0x0080; } int l = Line9();
        if (twoGame && codeNow != "") {   // the keypad of a gate: types the code
            if (wram[0x540] != 13 || wram[0x541] != 1 || wram[0x1900] != 4) { if (codeAt > 0 && codes.Length > 1) { codeOf = (codeOf + 1) % codes.Length; codeNow = codes[codeOf]; } codeAt = 0; codeGap = 5; }
            else { if (++codeGap % 4 != 0 || codeAt >= codeNow.Length) return 0; int cx = wram[0x612], cy = wram[0x613], dg = codeNow[codeAt] - 48, tx = dg == 0 ? 0 : (dg - 1) % 3, ty = dg == 0 ? 3 : 2 - (dg - 1) / 3; if (cx == tx && cy == ty) { codeAt++; return 0x0080; } return cy == 3 && cx > 0 ? 0x0200 : cy > ty ? 0x0800 : cx < tx ? 0x0100 : cx > tx ? 0x0200 : 0x0400; } }
        if (twoGame && wram[0x906] == 1 && (wram[0x80B] ^ wram[0x80D]) == 4) { pickStep = 0; int yn = wram[0x80B] == 4 ? 1 : 0; if (yn == Math.Min(want, 1)) { goPicked++; return 0x0080; } return yn == 1 ? 0x0800 : 0x0400; }   // game 2's Yes and No box is open
        if (pickStep == 0) { pickWas = l; pickTwo = false; pickStep = 1; return 0x0400; }
        if (twoGame && pickStep == 1 && l == pickWas + 2) pickTwo = true;
        if (twoGame && pickStep == 1 && l == pickWas && !pickHeld) { pickHeld = true; return 0; } pickHeld = false;   // a question may be opening just now
        if (pickStep == 1 && l == pickWas) { pickStep = 0; return 0x0080; }
        if (l == want || ++pickStep > 12) { pickStep = 0; goPicked++; return 0x0080; }
        if (pickStep == 1) pickStep = 2; if (pickTwo && (l & 1) != (want & 1)) return (want & 1) != 0 ? 0x0100 : 0x0200; return l > want ? 0x0800 : 0x0400;
    }
    static bool Portal(int p) { int k = rom[(twoGame ? 0x2BDE5 : 0x20000) + 1 + (p >> 8) * 256 + (p & 255) * 2] & (twoGame ? 63 : 0x8F); if (sought >= 0 && k >= 5 && k < (twoGame ? 48 : 32)) return true; return twoGame ? k >= 5 && k <= 9 || k == 12 : k >= 5 && k <= 9 || k == 12; }
    // Looks for a way to a square through exits, stairs, lifts and streets, all really played; goes on from the state the way led to
    static string Travel(int gx, int gy, int most) {
        var q = new System.Collections.Generic.Queue<object[]>(); var way = new System.Collections.Generic.Queue<string>(); var been = new System.Collections.Generic.HashSet<int>(); var streets = new System.Collections.Generic.HashSet<int>(); int goal = gy << 8 | gx, tries = 0, nodes = 0, i; string froze = "";
        for (i = 0; i < 30; i++) if (!Frame(0)) return "STOPPED"; Told(); int gp = goPicked; var home = Snap(); bool outside = frameNo - dbgOver <= 3; goQuiet = true;
        var next = new System.Collections.Generic.List<object[]>(); if (outside) next = Streets(streets, gx, gy, ref nodes); else next.Add(home); foreach (var s in next) { q.Enqueue(s); way.Enqueue(outside ? "street" : ""); }
        if (Sought()) { goQuiet = false; goPicked = gp; return "flag set on the street"; }
        while (q.Count > 0 && tries < most && !Late()) { var here = q.Dequeue(); string path = way.Dequeue(); Back(here, false);
            int pos = (wram[twoGame ? 0x419 : 0x70D] & 63) << 8 | wram[twoGame ? 0x418 : 0x70C] & 127; path += " " + (pos & 255).ToString("X2") + "," + (pos >> 8).ToString("X2"); var area = Reach(pos);
            if (area.Contains(goal)) { goQuiet = false; goPicked = gp; int r = GoTo(gx, gy, 90000, 0); if (r == 0 || r == 1 || (r != 2 && r != 6)) return goWord[r] + " by" + path; if (r == 6) return "STOPPED by" + path; goQuiet = true; }
            bool fresh = been.Add(pos); foreach (int p in area) { if (!Portal(p) || p == pos && !fresh || !been.Add(p | 1 << 16)) continue;
                for (int down = 0; down < 8; down++) { if (Late()) break; tries++; Back(here, false); int r = GoTo(p & 255, p >> 8, 20000, down); if (r == 3 || r == 6 || r == 4) { Pic("build/story/froze.png"); Pic("build/story/froze.png"); froze += " " + path + ">" + (p & 255).ToString("X2") + "," + (p >> 8).ToString("X2") + ":" + goWord[r]; break; }
                    int at = (wram[twoGame ? 0x419 : 0x70D] & 63) << 8 | wram[twoGame ? 0x418 : 0x70C] & 127; if (r == 2 && area.Contains(at)) break; string to = path + ">" + (p & 255).ToString("X2") + "," + (p >> 8).ToString("X2") + (down > 0 ? "/" + down : "");
                    if (Sought()) { goQuiet = false; goPicked = gp; return "flag set by" + to; }
                    if (r == 1 && stayIn) break; if (r == 1) { var ss = Streets(streets, gx, gy, ref nodes); if (Sought()) { goQuiet = false; goPicked = gp; return "flag set by" + to + " street"; } foreach (var s in ss) { q.Enqueue(s); way.Enqueue(to + " street"); } break; }
                    if (!area.Contains(at) && been.Add(at | 2 << 16)) { q.Enqueue(Snap()); way.Enqueue(to); } else if (IsLift(p) ? down > 4 : down > 0 || area.Contains(at)) break; } } }
        goQuiet = false; Back(home, outside); return (Late() ? "TIME, " : "") + "NOT FOUND, tried " + tries + " ways, " + nodes + " streets" + (froze != "" ? "; froze at" + froze : "");
    }
    static int goAim; static byte[] goFlags;
    static void Told() { if (goQuiet) return; int at = twoGame ? 0xE00 : 0x7C0; string s = ""; for (int k = 0; k < 256; k++) { int now = wram[at + (k >> 3)] >> (k & 7) & 1; if (goFlags != null && now != goFlags[k]) s += (now != 0 ? " +" : " -") + k.ToString("X2"); } if (goFlags == null) goFlags = new byte[256]; for (int k = 0; k < 256; k++) goFlags[k] = (byte)(wram[at + (k >> 3)] >> (k & 7) & 1); if (s != "") Console.WriteLine("  flags" + s + "  at {0:X2} {1:X2} map {2:X2} frame {3}", wram[twoGame ? 0x418 : 0x70C], wram[twoGame ? 0x419 : 0x70D], wram[twoGame ? 0x41A : 0x710], frameNo); }
    static string reel; static int reelStep, reelN, reelAt;
    static string wrapPic; static bool growLog = Environment.GetEnvironmentVariable("GROW") != null; static int wrapMore, wrapAt, wrapN, lastText;
    static System.Collections.Generic.HashSet<string> overLog; static int overAt = 48;
    static string stray; static int strayN, strayWas; static void Stray() { int h = 0, b; for (b = 0; b < 3; b++) { int m = (ppu[7 + b] & 0xFC) << 9; for (int r = 14; r < 17; r++) for (int q = 30; q < 32; q++) h = h * 33 + (vram[(m + r * 64 + q * 2) & 65535] | vram[(m + r * 64 + q * 2 + 1) & 65535] << 8); } if (h == strayWas) return; strayWas = h; if (strayN >= 40) return; string rr = stray; stray = null; Console.WriteLine("stray {0} frame {1}", ++strayN, frameNo); Pic(rr + strayN.ToString("D2") + ".png"); stray = rr; }
    static string[] exAt = (Environment.GetEnvironmentVariable("EXPORTAT") ?? "").Split(' ');   // "FRAME FILE ...": stages kept on the way
    static bool Frame(int btn) { for (int ex = 0; ex + 1 < exAt.Length; ex += 2) if (exAt[ex] == frameNo.ToString()) ExportTo(exAt[ex + 1]); if (wrapAt != 0 && frameNo >= wrapAt) { wrapAt = ++wrapMore < 7 ? frameNo + 22 : 0; if (wrapMore == 7) wrapMore = 0; if (wrapN < 60) { string wq = wrapPic; Pic(wq + (++wrapN).ToString("D2") + ".png"); } } if (stray != null) Stray(); if (reel != null && frameNo >= reelAt && reelN < 60) { string rr = reel; reel = null; Pic(rr + ++reelN + ".png"); reel = rr; reelAt = frameNo + reelStep; }
        if (lowAt >= 0 && frameNo >= lowAt) { lowAt = -1; string ln = System.Environment.GetEnvironmentVariable("LOWPIC"); if (ln != null) Pic(ln + lowName + ".png"); }
        int start = frameNo; labPad = btn; if (colDo) ColCount(); if (cenDo) Census(); if (npcDo) { Npc(); Odd(); }
        if (padFile != null && btn != padOld) { padFile.WriteLine("{0} {1:X4} 99999", frameNo, btn); padFile.Flush(); padOld = btn; }   // PADOUT=file writes the buttons as a script for the 3DS test mode
        foreach (int[] z in frozen) wram[z[0]] = (u8)z[1];
        while (frameNo == start && sBad == 0 && miss == 0) {
            if (handoff == 2) { Console.WriteLine("HANDOFF to game 2 at frame " + frameNo); return false; }
            boundary(); pad = labPad;
            if ((ppu[0] & 128) == 0) modeSeen[ppu[5]] = true;
            if ((ppu[0] & 128) == 0) { int fx = (ppu[6] > 15 ? ppu[6] : 0) << 24 | (ppu[0x2E] | ppu[0x2F]) << 16 | ppu[0x30] << 8 | ((ppu[0x23] | ppu[0x24] | ppu[0x25]) != 0 ? 1 : 0) | (ppu[0x33] << 1 & 0xFE); if (fxSeen.Add(fx)) Console.WriteLine("fx mosaic {0:X2} tmw/tsw {1:X2} 2130 {2:X2} win {3} 2133 {4:X2} 2131 {5:X2} at {6} frame {7}", fx >> 24 & 255, fx >> 16 & 255, fx >> 8 & 255, fx & 1, ppu[0x33], ppu[0x31], PC.ToString("X6"), frameNo); }
            Hook();
            if (txOn) TextWatch();
            if (!twoGame && PC == 0x0383DE) { if (wram[0xA2D] == 0xFA && w2(0xA28) >= 7 && lowOp != 0xFC && wram[0xC2] >= 0x30 && wram[0xC2] < 0x3A && rom[((wram[0xC2] & 0x7F) << 15 | (w2(0xC0) & 0x7FFF)) - 1] != 0xFA) Console.WriteLine("wiped unread: {0:X2}{1:X4} after {2:X2} frame {3}", wram[0xC2], w2(0xC0), lowOp, frameNo); lowOp = wram[0xA2D]; }
            if (!twoGame && PC == 0x0383C4 && w2(0xA28) >= 7 && wram[0xC2] >= 0x30 && wram[0xC2] < 0x3A) { int tp = (wram[0xC2] & 0x7F) << 15 | (w2(0xC0) & 0x7FFF); if (rom[tp] < 0xCF && lowText.Add(tp >> 5)) { if (lowAt < 0) { lowAt = frameNo + 50; lowName = tp.ToString("X6"); } Console.WriteLine("below the window: {0:X6} row {1} frame {2}", tp, w2(0xA28) + 1, frameNo); } }
            lastPC[lastN++ & 262143] = PC;
            int k = PC << 2 | MX; if (!seenPC[k]) { seenPC[k] = true; newCount++; }
            for (int i = 0; i < watch.Length; i++) if (watch[i] == PC) watchHit = PC;
            if (byRef) { while (!Step() && miss == 0 && !leaders.Contains(PC << 2 | MX)) { } continue; }   // REF=1 interprets instead, for comparison
            if (picId >= 0 && !twoGame && PC == 0x01E09E) { set2(0x50A, picId); set2(0xC0B, picId); set2(0x506, demonRace(picId)); }
            if (picId >= 0 && twoGame && PC == picAt) { set2(0x6E0, picId); }
            if (growLog && PC == 0x00BA70) Console.WriteLine("GROW to {0} from {1:X2}{2:X4} id {3:X4} lines {4} box {5} start {6:X4} at {7:X4} frame {8}", A & 0xFFFF, wram[S + 3], w2(S + 1), w2(0xA12), (short)w2(0xA28), w2(0xA2A), w2(0xA1A), w2(0x980), frameNo);
            if (wrapPic != null && PC == 0x0393B4 && w2(S + 1) == 0xFF18) { Console.WriteLine("WRAP id {0:X4} frame {1} row {2}", lastText, frameNo, wrapRow()); wrapAt = frameNo + (int.Parse(Environment.GetEnvironmentVariable("WAITPIC") ?? "20")); }
            if (overLog != null && PC == 0x0384F9 && w2(0xA33) > overAt) { var so = new System.Text.StringBuilder(); for (int i = 0; i < w2(0xA33); i += 2) so.Append((char)memLetter(wram[0x900 + i])); string os = string.Format("OVER id {0:X4} at {1:X4} start {2:X4} lines {3} box {4} cols {5} x {6:X4} [{7}]", lastText != 0 ? lastText : w2(0xA12), w2(0x980), w2(0xA1A), w2(0xA28), w2(0xA2A), w2(0xA33) / 2, w2(0xA1C), so); if (overLog.Add(os)) Console.WriteLine(os); }
            if (fuseLog) { if (PC == 0x0385ED) { int q = wram[0xC2] << 16 | w2(0xC0); if (q >= fuseLo && q < fuseHi) { var sb = new System.Text.StringBuilder(string.Format("PTR {0:X6}={1:X2} from", q, rom[(q >> 16 & 127) << 15 | q & 0x7FFF])); for (int z = 12; z > 0; z--) sb.Append(" ").Append(lastPC[(lastN - z) & 262143].ToString("X6")); Console.WriteLine(sb); } } if (PC == 0x03DF23) Console.WriteLine("CATHEDRAL count {0}", wram[0xA3B]); if (PC == 0x29AC19) Console.WriteLine("CATHEDRAL2 mode {0:X}", A); if (PC == 0x03EA77) Console.WriteLine("REAL asks {0:X} + {1:X} third {2:X} count {3}", w2(0xBED), w2(0xBEF), w2(0xBF1), wram[0xA3B]); if (PC == 0x03DF99) Console.WriteLine("REAL gets {0:X}", w2(0xC0B)); if (PC == 0x04E505) Console.WriteLine("REAL2 asks {0:X} + {1:X} third {2:X}", w2(0x56F), w2(0x571), w2(0x573)); if (PC == 0x29ACCA) Console.WriteLine("REAL2 gets {0:X}", wram[0x6E0]); }
            int wp = PC; dispatch(); if (wwHi != 0) for (int i = wwLo; i < wwHi; i++) if (wram[i] != wwOld[i]) { int pn = lastN; Console.WriteLine("W {0:X4} {1:X2}>{2:X2} f" + frameNo + " at {3:X6} after {4:X6} {5:X6} {6:X6}", i, wwOld[i], wram[i], wp, lastPC[(pn - 2) & 262143], lastPC[(pn - 3) & 262143], lastPC[(pn - 4) & 262143]); wwOld[i] = wram[i]; }
            if (miss == 1) { miss = 0; if (fallback.Add(PC << 2 | MX)) { Console.WriteLine("fallback {0:X6}/{1} frame {2}", PC, MX, frameNo); if (Environment.GetEnvironmentVariable("FBPATH") != null) { var fp = new System.Text.StringBuilder("fbpath again " + again + " story " + storyOn + " dbgFoe " + dbgFoe + " foe " + w2(0x79F).ToString("X") + " cur " + w2(0xDA).ToString("X") + "/" + w2(0xDC).ToString("X") + " skills " + BitConverter.ToString(wram, 0x1000 + (w2(0xDA) & 0xFFF), 96) + " item " + w2(0x57E).ToString("X") + " cmd " + wram[0x1008 + (w2(0xDA) & 0xFFF)].ToString("X") + "," + wram[0x1055 + (w2(0xDA) & 0xFFF)].ToString("X") + " last " + string.Join(",", lastCmd) + " A" + A.ToString("X4") + " X" + X.ToString("X4") + " S" + S.ToString("X4")); for (int z = 260000; z > 0; z--) if (lastPC[(lastN - z) & 262143] >= 0x098000 && lastPC[(lastN - z) & 262143] != 0x0081FC || z < 5) fp.Append(" ").Append(lastPC[(lastN - z) & 262143].ToString("X6")); Console.WriteLine(fp); } } while (!Step() && miss == 0 && !leaders.Contains(PC << 2 | MX)) { } }
        }
        if (labWatch && !twoGame) Labels();
        if (sBad != 0 || miss != 0) { Console.WriteLine("STOPPED PC{0:X6} mx{1} bad{2:X} miss{3} frame {4}", PC, MX, sBad, miss, frameNo); var sb = new System.Text.StringBuilder("path"); for (int i = 63; i >= 0; i--) sb.Append(" ").Append(lastPC[(lastN - 1 - i) & 262143].ToString("X6")); Console.WriteLine(sb); if (Environment.GetEnvironmentVariable("PATHOUT") != null) { var pl = new System.Collections.Generic.List<string>(); for (int i = 262143; i >= 0; i--) pl.Add(lastPC[(lastN - 1 - i) & 262143].ToString("X6")); System.IO.File.WriteAllLines(Environment.GetEnvironmentVariable("PATHOUT"), pl.ToArray()); } return false; }
        return true;
    }
    static void Look() {
        foreach (int y in new int[]{ 12, 60, 117, 125, 180 }) { var s = new System.Text.StringBuilder("line " + y); for (int i = 1; i < 14; i++) s.Append(" " + lineState[y * 16 + i].ToString("X8")); Console.WriteLine(s + " bright " + bright[y]); }
        for (int n = 0; n < 128; n++) { int x = oam[n * 4] - ((oam[512 + (n >> 2)] >> ((n & 3) * 2) & 1) << 8), y = oam[n * 4 + 1]; if (y < 224 && x > -64) Console.WriteLine("sprite {0} at {1},{2} tile {3:X3} pal {4} prio {5} big {6}", n, x, y, oam[n * 4 + 2] | (oam[n * 4 + 3] & 1) << 8, oam[n * 4 + 3] >> 1 & 7, oam[n * 4 + 3] >> 4 & 3, oam[512 + (n >> 2)] >> ((n & 3) * 2 + 1) & 1); } }
    static int artOnly { set { shotPlanes = value; } }
    static void ExportTo(string name) { using (var w = new System.IO.BinaryWriter(System.IO.File.Create(name))) foreach (var fi in System.Linq.Enumerable.Concat(fields, System.Linq.Enumerable.Select(new string[]{ "sceneMap", "sceneBuilt", "lastCmd", "again", "topMenu", "rolled", "inFight", "foeCount", "book", "bookSlot", "foeId", "foeMet", "walkFrame", "hallAsk", "hallFrom", "hallLines", "skillAsk", "skillNew", "skillCount", "skillPool", "skillFrom", "skillOn", "skillPick", "mem", "memSlot", "memSide", "memUsed", "memTalk", "memStamp", "dbgBack", "dbgMX" }, q => typeof(P).GetField(q, System.Reflection.BindingFlags.NonPublic | System.Reflection.BindingFlags.Static)))) {   // the current state as a file for the 3DS test mode
                object v = fi.GetValue(null); Array ar = v as Array; if (!(v is int) && !(ar is int[] || ar is u8[] || ar is u16[] || ar is short[])) continue;
                byte[] d; if (ar == null) d = BitConverter.GetBytes((int)v); else { d = new byte[Buffer.ByteLength(ar)]; Buffer.BlockCopy(ar, 0, d, 0, d.Length); }
                w.Write(System.Text.Encoding.ASCII.GetBytes(fi.Name)); w.Write((byte)0); w.Write(d.Length); w.Write(d); } }
    static System.Collections.Generic.List<bool[]> gaKnown = new System.Collections.Generic.List<bool[]>(); static int gaOut;
    static void Pic(string name) { int sv = skipVideo; skipVideo = 0; Frame(0); Frame(0); shots = name + ".tmp"; System.IO.Directory.CreateDirectory(shots); Shot(); skipVideo = sv; string src = shots + "/f" + frameNo.ToString("D6") + ".png"; System.IO.File.Copy(src, name, true); System.IO.File.Delete(src); System.IO.Directory.Delete(shots); shots = null; }
    static int Hex(string s) { return Convert.ToInt32(s, 16); }
    static int battles, steps; static bool inBattle;
    static bool[] modeSeen = new bool[256];
    static int padOld; static System.IO.StreamWriter padFile = Environment.GetEnvironmentVariable("PADOUT") == null ? null : new System.IO.StreamWriter(Environment.GetEnvironmentVariable("PADOUT"));
    static bool byRef = Environment.GetEnvironmentVariable("REF") == "1";
    static readonly System.Diagnostics.Stopwatch clock = System.Diagnostics.Stopwatch.StartNew(); static bool Late() { string t = Environment.GetEnvironmentVariable("LATE"); return t != null && clock.Elapsed.TotalSeconds > int.Parse(t); }   // LATE=seconds: walks after that are left out, so the state is still saved
    static bool Exec(string line) { if (Late() && (line.StartsWith("to ") || line.StartsWith("go ") || line.StartsWith("city") || line.StartsWith("seek "))) { Console.WriteLine("LATE, left out: " + line); return true; }
        string[] c = line.Split('#')[0].Split(new char[]{' '}, StringSplitOptions.RemoveEmptyEntries); if (c.Length == 0) return true; int n, i;
        switch (c[0]) {
            case "after": bridge = 1; break;   // game 2 as it begins after game 1
            case "sram": System.IO.File.ReadAllBytes(c[1]).CopyTo(sram, 0); break;
            case "run": for (n = int.Parse(c[1]); n > 0; n--) if (!Frame(0)) return false; break;
            case "at": for (n = int.Parse(c[1]); frameNo < n; ) if (!Frame(0)) return false; break;
            case "tap": { int hold = c.Length > 2 ? int.Parse(c[2]) : 4, gap = c.Length > 3 ? int.Parse(c[3]) : 20; for (i = 0; i < hold + gap; i++) if (!Frame(i < hold ? Hex(c[1]) : 0)) return false; break; }
            case "poke": for (i = 2; i < c.Length; i++) wram[(Hex(c[1]) + i - 2) & 0x1FFFF] = (u8)Hex(c[i]); break;
            case "freeze": for (i = 2; i < c.Length; i++) frozen.Add(new int[]{ (Hex(c[1]) + i - 2) & 0x1FFFF, Hex(c[i]) }); break;
            case "thaw": frozen.Clear(); break;
            case "speek": { var sb = new System.Text.StringBuilder("save " + c[1] + ":"); for (i = 0; i < int.Parse(c[2]); i++) sb.Append(' ').Append(sram[(Hex(c[1]) + i) & 0x1FFF].ToString("X2")); Console.WriteLine(sb); break; }
            case "peek": { var sb = new System.Text.StringBuilder(c[1] + ":"); for (i = 0; i < int.Parse(c[2]); i++) sb.Append(' ').Append(wram[(Hex(c[1]) + i) & 0x1FFFF].ToString("X2")); Console.WriteLine(sb); foreach (int y in new int[]{ 100, 116, 117, 119, 122, 125, 130, 134, 138, 145 }) Console.Write(" {0}:{1:X} {2:X} {3:X} {4:X}/{5:X},{6:X},{7:X}", y, planes[y * 256 + 20], planes[65536 + y * 256 + 20], planes[131072 + y * 256 + 20], planes[196608 + y * 256 + 20], lineState[y * 16], lineState[y * 16 + 2], lineState[y * 16 + 3]); Console.WriteLine(); break; }
            case "dsp": { var sb = new System.Text.StringBuilder("dsp"); for (i = 0; i < 128; i++) sb.Append(i % 16 == 0 ? "\n" + i.ToString("X2") + ": " : " ").Append(dsp[i].ToString("X2")); Console.WriteLine(sb); foreach (int y in new int[]{ 100, 116, 117, 119, 122, 125, 130, 134, 138, 145 }) Console.Write(" {0}:{1:X} {2:X} {3:X} {4:X}/{5:X},{6:X},{7:X}", y, planes[y * 256 + 20], planes[65536 + y * 256 + 20], planes[131072 + y * 256 + 20], planes[196608 + y * 256 + 20], lineState[y * 16], lineState[y * 16 + 2], lineState[y * 16 + 3]); Console.WriteLine(); break; }
            case "aram": System.IO.File.WriteAllBytes(c[1], aram); break;
            case "layer": {   // layer n file [idx]: one background alone, with its raw colour numbers in file.idx
                n = int.Parse(c[1]); int sc = ppu[7 + n], map = (sc & 0xFC) << 9, bpp = n == 2 ? 2 : 4, chr = (ppu[0x0B + (n >> 1)] >> ((n & 1) * 4) & 15) << 13; var idx = new byte[256 * 224]; var pri = new byte[256 * 224];
                using (var bmp = new System.Drawing.Bitmap(256, 224)) {
                    for (int y = 0; y < 224; y++) for (int x = 0; x < 256; x++) {
                        int sx = (x + hofs[n]) & 1023, sy = (y + 1 + vofs[n]) & 1023, tx = sx >> 3, ty = sy >> 3;
                        int e = map + ((ty & 31) << 6) + ((tx & 31) << 1) + ((sc & 1) != 0 && (tx & 32) != 0 ? 2048 : 0) + ((sc & 2) != 0 && (ty & 32) != 0 ? ((sc & 1) != 0 ? 4096 : 2048) : 0);
                        int t = vram[e & 65535] | vram[e + 1 & 65535] << 8, fx = (t & 0x4000) != 0 ? sx & 7 : 7 - (sx & 7), fy = (t & 0x8000) != 0 ? 7 - (sy & 7) : sy & 7, a = chr + (t & 1023) * bpp * 8 + fy * 2;
                        int p = (vram[a & 65535] >> fx & 1) | (vram[a + 1 & 65535] >> fx & 1) << 1; if (bpp == 4) p |= (vram[a + 16 & 65535] >> fx & 1) << 2 | (vram[a + 17 & 65535] >> fx & 1) << 3;
                        int k = p == 0 ? 0 : ((t >> 10 & 7) << bpp) + p, q = pal[k]; idx[y * 256 + x] = (byte)k; bmp.SetPixel(x, y, p == 0 ? System.Drawing.Color.Magenta : System.Drawing.Color.FromArgb((q >> 11 & 31) * 255 / 31, (q >> 6 & 31) * 255 / 31, (q >> 1 & 31) * 255 / 31));
                    }
                    bmp.Save(c[2]);
                }
                System.IO.File.WriteAllBytes(c[2] + ".idx", idx); Console.WriteLine("layer " + n + " at " + hofs[n] + "," + vofs[n]); break;
            }
            case "film": {   // film frames buttons: one line whenever the dungeon layer, the place or the scroll changes
                int old = 0; for (n = int.Parse(c[1]); n > 0; n--) {
                    if (!Frame(n > int.Parse(c[1]) - 4 ? Hex(c[2]) : 0)) return false;
                    int h = 17, bm = (ppu[8] & 0xFC) << 9; for (i = 0; i < 4096; i++) h = h * 31 + vram[(bm + i) & 65535]; h = h * 31 + hofs[1] * 7 + vofs[1]; int ch = 7; for (i = 0; i < 8192; i++) ch = ch * 31 + vram[((ppu[11] >> 4) << 13) + i & 65535]; h = h * 31 + ch + ppu[8] + wram[0x70C] * 3 + wram[0x70D] * 5 + wram[0x40D];
                    if (h != old) Console.WriteLine("film {0} map {1:X2} scroll {2},{3} at {4},{5} dir {6} chars {7:X8} on {8:X2}/{9:X2} bright {10}", int.Parse(c[1]) - n, ppu[8], hofs[1], vofs[1], wram[0x70C], wram[0x70D], wram[0x40D], ch, ppu[0x2C], ppu[0x2D], ppu[0]); old = h;
                } break;
            }
            case "wallview": {   // wallview kind far file: a wall as the game would draw it right ahead
                using (var bmp = new System.Drawing.Bitmap(256, 112)) {
                    for (int y = 0; y < 112; y++) for (int x = 64; x < 192; x++) { int q = pal[scenePix(int.Parse(c[1]), int.Parse(c[2]), x, y)]; bmp.SetPixel(x, y, System.Drawing.Color.FromArgb((q >> 11 & 31) * 255 / 31, (q >> 6 & 31) * 255 / 31, (q >> 1 & 31) * 255 / 31)); }
                    bmp.Save(c[3]);
                } break;
            }
            case "pixcol": { var sb = new System.Text.StringBuilder("pix k" + c[1] + " far" + c[2] + " x" + c[3] + ":"); int was = -1; for (i = 0; i < 112; i++) { int q = scenePix(int.Parse(c[1]), int.Parse(c[2]), int.Parse(c[3]), i); if (q != was) sb.Append(" " + i + "=" + q.ToString("X2") + "/" + (pal[q] >> 11 & 31) + "," + (pal[q] >> 6 & 31) + "," + (pal[q] >> 1 & 31)); was = q; } Console.WriteLine(sb); foreach (int y in new int[]{ 100, 116, 117, 119, 122, 125, 130, 134, 138, 145 }) Console.Write(" {0}:{1:X} {2:X} {3:X} {4:X}/{5:X},{6:X},{7:X}", y, planes[y * 256 + 20], planes[65536 + y * 256 + 20], planes[131072 + y * 256 + 20], planes[196608 + y * 256 + 20], lineState[y * 16], lineState[y * 16 + 2], lineState[y * 16 + 3]); Console.WriteLine(); break; }
            case "hold": for (n = int.Parse(c[2]); n > 0; n--) if (!Frame(Hex(c[1]))) return false; break;
            case "dmas": for (i = 0; i < 8; i++) Console.WriteLine("ch{0} ctl {1:X2} to 21{2:X2} from {3:X2}{4:X2}{5:X2} ind {6:X2}", i, dma[i*16], dma[i*16+1], dma[i*16+4], dma[i*16+3], dma[i*16+2], dma[i*16+7]); break;
            case "rowwatch": {   // rowwatch x y0 y1 n [buttons]: runs n frames and tells when the rows y0 to y1 change at x: the colour of each plane, mode, scroll
                int wx = int.Parse(c[1]), w0 = int.Parse(c[2]), w1 = int.Parse(c[3]); string wl = ""; for (n = int.Parse(c[4]); n > 0; n--) { if (!Frame(c.Length > 5 ? Hex(c[5]) : 0)) return false; string ws = ""; for (i = w0; i <= w1; i++) ws += string.Format(" |{0} m{1} {2:X4} {3:X4} s{4:X8} sc{5:X4}", i, lineState[i * 16 + 1] >> 8 & 7, planes[2 * 65536 + i * 256 + wx], planes[3 * 65536 + i * 256 + wx], lineState[i * 16 + 7], lineState[i * 16 + 2] & 0xFFFF); if (ws != wl) Console.WriteLine("f" + frameNo + ws); wl = ws; } break; }
            case "frame": Console.WriteLine("frame " + frameNo); break;
            case "scene": sceneOpt = Hex(c[1]); break;
            case "lines": {   // lines: what changes from line to line of the view: the palette numbers and their colours at a few lines; and the colour maths
                Console.WriteLine("map " + wram[0x41A].ToString("X2") + " style " + wram[0xFF].ToString("X2") + " on " + ppu[0x2C].ToString("X2") + "/" + ppu[0x2D].ToString("X2") + " maths " + ppu[0x30].ToString("X2") + " " + ppu[0x31].ToString("X2") + " fixed " + fixedCol[0].ToString("X4") + " hdma " + hdmaEn.ToString("X2"));
                for (int ch = 0; ch < 8; ch++) if ((hdmaEn >> ch & 1) != 0) { string s = "  ch" + ch + " mode " + dma[ch * 16].ToString("X2") + " to 21" + dma[ch * 16 + 1].ToString("X2") + " table"; int tb = dma[ch * 16 + 4] << 16 | dma[ch * 16 + 2] | dma[ch * 16 + 3] << 8; for (i = 0; i < 26; i++) s += " " + r8(tb + i).ToString("X2"); Console.WriteLine(s); } break; }
            case "views": {   // views file: each kind of wall 0-2 squares ahead, and the three textures
                if (sceneTwo() != 0) sceneNumbers(); using (var b = new System.Drawing.Bitmap(1024, 336 + 256)) { for (int f = 0; f < 3; f++) for (int kd = 0; kd < 4; kd++) for (int y = 0; y < 112; y++) for (i = 0; i < 256; i++) { int nn = scenePix(kd, f, i, y), cc = (nn & 0x6F) == 0x2F ? sceneInk[y] : pal[nn]; b.SetPixel(kd * 256 + i, f * 112 + y, System.Drawing.Color.FromArgb((cc >> 11 & 31) * 8, (cc >> 6 & 31) * 8, (cc >> 1 & 31) * 8)); }
                for (int f = 0; f < 3; f++) for (int y = 0; y < 128; y++) for (i = 0; i < 512; i++) { int cc = sceneColour(f, i, y); b.SetPixel(i + (f & 1) * 512, 336 + (f >> 1) * 128 + y, System.Drawing.Color.FromArgb((cc >> 11 & 31) * 8, (cc >> 6 & 31) * 8, (cc >> 1 & 31) * 8)); } b.Save(c[1]); } break; }
            case "tops": {   // tops: first and last row where a wall 0-2 squares ahead differs from the empty view; and the tiles of the empty view, in the pieces and in the game
                sceneNumbers(); for (int kd = 1; kd < 4; kd++) { string s = "tops map " + wram[0x41A].ToString("X2") + " kind " + kd; for (int f = 0; f < 3; f++) { int a0 = 999, b0 = -1; int hw = 60 >> f; for (int y = 0; y < 112; y++) for (i = 128 - hw; i < 128 + hw; i++) if (scenePix(kd, f, i, y) != scenePix(0, 0, i, y)) { if (y < a0) a0 = y; if (y > b0) b0 = y; } s += "  " + a0 + "-" + b0; } Console.WriteLine(s); }
                for (int r = 0; r < 14; r++) { string s = "row " + r + ":"; for (i = 2; i < 30; i++) s += " " + sceneView[r * 32 + i].ToString("X4"); Console.WriteLine(s); } break; }
            case "doors": {   // doors n: trips to n squares with a door ahead that can be walked to
                var seen = new bool[128 * 64]; var q = new System.Collections.Generic.Queue<int>(); int s0 = (wram[0x419] & 63) * 128 + wram[0x418], left = int.Parse(c[1]), total = 0; seen[s0] = true; q.Enqueue(s0); var o = ""; int[] ox = { 0, 1, 0, -1 }, oy = { -1, 0, 1, 0 };
                while (q.Count > 0) { int p = q.Dequeue(), px = p & 127, py = p >> 7; total++; for (i = 0; i < 4; i++) { int w = sceneWall(px, py, i), nx = px + ox[i], ny = py + oy[i]; if (w == 1 || nx < 0 || ny < 0 || nx > 127 || ny > 63) continue; if (w == 3 && left > 0 && rom[0x2BDE6 + p * 2] == 0) { left--; o += " " + py.ToString("X2") + px.ToString("X2") + "/" + i; } int np = ny * 128 + nx; if (!seen[np]) { seen[np] = true; q.Enqueue(np); } } }
                Console.WriteLine("doors map " + wram[0x41A].ToString("X2") + " squares " + total + o); break; }
            case "open": for (i = 0; i < 4; i++) if (sceneWall(wram[0x418], wram[0x419] & 63, i) == 0) { wram[0xFB] = (u8)i; break; } break;   // open: faces a side without a wall, for trip
            case "enc": optEnc = Hex(c[1]); storyOn = 1; break;   // enc 2: no chance battles
            case "rompoke": rom[Hex(c[1])] = (u8)Hex(c[2]); break;   // in memory only
            case "spots": {   // spots n seed file: goes to n random squares in reach of here, one after the other, and stores pictures and states <file><i>
                var seen = new bool[128 * 64]; var q = new System.Collections.Generic.List<int>(); int s0 = (wram[0x419] & 63) * 128 + wram[0x418]; seen[s0] = true; q.Add(s0); int[] ox = { 0, 1, 0, -1 }, oy = { -1, 0, 1, 0 };
                for (int h = 0; h < q.Count; h++) { int p = q[h], px = p & 127, py = p >> 7; for (i = 0; i < 4; i++) { int nx = px + ox[i], ny = py + oy[i], np = ny * 128 + nx; if (sceneWall(px, py, i) != 0 || nx < 0 || ny < 0 || nx > 127 || ny > 63 || seen[np]) continue; seen[np] = true; q.Add(np); } }
                q.RemoveAll(p => rom[0x2BDE6 + p * 2] != 0); var rnd = new Random(int.Parse(c[2])); optEnc = 2; storyOn = 1;
                for (int k = 0; k < int.Parse(c[1]) && q.Count > 0; k++) { int p = q[rnd.Next(q.Count)]; if (!Exec("open") || !Exec("trip " + (p >> 7).ToString("X2") + (p & 127).ToString("X2") + " " + rnd.Next(4)) || !Exec("run 90") || !Exec("shot " + c[3] + k + ".png") || !Exec("export " + c[3] + k + ".bin")) return false; Console.WriteLine("spot " + c[3] + k + " at " + wram[0x418] + "," + wram[0x419] + " wanted " + (p & 127) + "," + (p >> 7) + " of " + q.Count); } break; }
            case "rank": {   // rank: brightness (0-93) of the wall ahead at 0-2 squares, by share of the pixels from the brightest down
                if (sceneTwo() != 0) sceneViews(); for (int kd = 1; kd < 4; kd++) { string s = "rank map " + wram[0x41A].ToString("X2") + " style " + wram[0xFF].ToString("X2") + " kind " + kd; for (int f = 0; f < 3; f++) { var l = new System.Collections.Generic.List<int>(); int hf = 60 >> f, ta = f == 0 ? 24 : f == 1 ? 45 : 56, tb = f == 0 ? 86 : f == 1 ? 76 : 70; for (int y = ta; y < tb; y++) for (i = 128 - hf; i < 128 + hf; i++) { int c1 = pal[scenePix(kd, f, i, y)]; l.Add((c1 >> 11 & 31) + (c1 >> 6 & 31) + (c1 >> 1 & 31)); } l.Sort(); l.Reverse(); s += " |"; foreach (int pc in new int[] { 2, 5, 10, 20, 40, 60, 80 }) s += " " + l[l.Count * pc / 100]; } Console.WriteLine(s); } break; }
            case "farmap": {   // farmap: for each colour number of a wall right ahead, the commonest numbers at the same place 1 and 2 squares farther
                if (sceneTwo() != 0) sceneViews(); for (int kd = 1; kd < 4; kd += 2) { var cnt = new int[3, 128, 128]; for (int y = 0; y < 66; y++) for (i = 0; i < 128; i++) { int c0 = scenePix(kd, 0, 64 + i, 22 + y); cnt[0, c0, c0]++; cnt[1, c0, scenePix(kd, 1, 96 + i / 2, 65 + (y - 43) / 2)]++; cnt[2, c0, scenePix(kd, 2, 112 + i / 4, 65 + (y - 43) / 4)]++; }
                for (int q = 0; q < 128; q++) if (cnt[0, q, q] > 40) { string s = "kind " + kd + " n" + q.ToString("X2") + " x" + cnt[0, q, q] + " " + pal[q].ToString("X4"); for (int f = 1; f < 3; f++) { int bi = 0; for (i = 0; i < 128; i++) if (cnt[f, q, i] > cnt[f, q, bi]) bi = i; s += " far" + f + " n" + bi.ToString("X2") + " " + cnt[f, q, bi] * 100 / cnt[0, q, q] + "% " + pal[bi].ToString("X4"); } Console.WriteLine(s); } } break; }
            case "light": if (sceneTwo() != 0) sceneViews(); Console.WriteLine("light {0} {1} {2} {3}", sceneLight(0), sceneLight(1), sceneLight(2), sceneLight(3)); break;
            case "scenefilm": { string was = ""; for (n = 0; n < int.Parse(c[2]); n++) { if (!Frame(Hex(c[1]))) return false; string s = "on" + sceneOn + " cam" + sceneX() + "," + sceneY() + " steps" + sceneSteps + " busy" + (sceneBusy > 0 ? 1 : 0) + " odd" + (sceneOdd > 0 ? 1 : 0) + " at" + wram[twoGame ? 0x418 : 0x70C] + "," + wram[twoGame ? 0x419 : 0x70D] + "/" + wram[twoGame ? 0xFB : 0x40D] + " map" + ppu[8].ToString("X2") + " mode" + ppu[5].ToString("X2") + " on" + ppu[0x2C].ToString("X2") + "/" + ppu[0x2D].ToString("X2") + " here" + sceneHere() + " scroll" + hofs[1] + "," + vofs[1]; if (s != was) Console.WriteLine(n + " " + s); was = s; } break; }
            case "film2": {   // film2 btn n: game 2, what changes in the view frame by frame
                string was = ""; for (n = 0; n < int.Parse(c[2]); n++) { if (!Frame(n < (c.Length > 4 ? int.Parse(c[4]) : 6) ? Hex(c[1]) : 0)) return false; int h1 = 0, h2 = 0, map = (ppu[8] & 0xFC) << 9; for (i = 0; i < 896; i++) { h1 = h1 * 31 + vram[map + i]; h2 = h2 * 31 + wram[0xA00 + i]; }
                string s = "at" + wram[0x418] + "," + wram[0x419] + "/" + wram[0xFB] + " map" + ppu[8].ToString("X2") + " mode" + ppu[5].ToString("X2") + " on" + ppu[0x2C].ToString("X2") + "/" + ppu[0x2D].ToString("X2") + " scroll" + hofs[1] + "," + vofs[1] + " view" + (h1 & 0xFFFF).ToString("X4") + " buf" + (h2 & 0xFFFF).ToString("X4") + " bright" + ppu[0] + " chr" + ppu[0x0B].ToString("X2") + " hdma" + ppu[0x0C].ToString("X2") + " 304=" + wram[0x304].ToString("X2") + " step" + steps + " on" + sceneOn + " busy" + sceneBusy / 10 + " odd" + (sceneOdd > 0 ? 1 : 0); if (s != was) Console.WriteLine(n + " " + s); was = s; if (c.Length > 3 && c[3] != "-") Pic(c[3] + n.ToString("D3") + ".png"); } break; }
            case "scenelog": { int[] tally = new int[3]; for (n = int.Parse(c[2]); n > 0; n--) { if (!Frame(Hex(c[1]))) return false; tally[sceneOn]++; } Console.WriteLine("scene off {0} on {1} moving {2}, now {3} odd {4}", tally[0], tally[1], tally[2], sceneOn, sceneOdd); break; }
            case "vramdump": { System.IO.File.WriteAllBytes(c[1], vram); System.IO.File.WriteAllText(c[1] + ".txt", string.Format("bgmode {0:X2} bases {1:X2} {2:X2} {3:X2} {4:X2} chars {5:X2} {6:X2} obj {7:X2}", ppu[5], ppu[7], ppu[8], ppu[9], ppu[10], ppu[11], ppu[12], ppu[1])); var cg = new byte[cgram.Length * 2]; for (i = 0; i < cgram.Length; i++) { cg[i * 2] = (byte)cgram[i]; cg[i * 2 + 1] = (byte)(cgram[i] >> 8); } System.IO.File.WriteAllBytes(c[1] + ".pal", cg); break; }
            case "dump": System.IO.File.WriteAllBytes(c[1], wram); break;
            case "shot": Pic(c[1]); break;
            case "split": splitOpt = Hex(c[1]); break;
            case "snap": { shots = c[1] + ".tmp"; System.IO.Directory.CreateDirectory(shots); Shot(); string sn = shots + "/f" + frameNo.ToString("D6") + ".png"; System.IO.File.Copy(sn, c[1], true); System.IO.File.Delete(sn); System.IO.Directory.Delete(shots); shots = null; break; }   // the picture just drawn (after "video 1")
            case "video": skipVideo = Hex(c[1]) == 0 ? 1 : 0; break;
            case "brights": { var sb = new System.Text.StringBuilder("brights " + frameNo + ":"); for (int y = 0; y < 224; y++) if (y == 0 || bright[y] != bright[y - 1]) sb.Append(" " + y + "=" + bright[y]); Console.WriteLine(sb); foreach (int y in new int[]{ 100, 116, 117, 119, 122, 125, 130, 134, 138, 145 }) Console.Write(" {0}:{1:X} {2:X} {3:X} {4:X}/{5:X},{6:X},{7:X}", y, planes[y * 256 + 20], planes[65536 + y * 256 + 20], planes[131072 + y * 256 + 20], planes[196608 + y * 256 + 20], lineState[y * 16], lineState[y * 16 + 2], lineState[y * 16 + 3]); Console.WriteLine(); break; }
            case "sprites": { var os = new System.Text.StringBuilder(); for (i = 0; i < 128; i++) { int oy = oam[i * 4 + 1]; if (oy >= Hex(c[1]) && oy < Hex(c[2])) os.AppendFormat("{0}:{1},{2} {3:X2}{4:X2}  ", i, oam[i * 4] | (oam[512 + i / 4] >> (i % 4 * 2) & 1) << 8, oy, oam[i * 4 + 3], oam[i * 4 + 2]); } Console.WriteLine("sprites on {0:X} size {1:X} main {2:X}: {3}", ppu[5], ppu[1], lineState[140 * 16 + 3] >> 8 & 255, os); break; }
            case "undermap": for (int uy = int.Parse(c[1]); uy <= int.Parse(c[2]); uy++) for (int um = 0; um < 2; um++) { splitUnder(uy); var ub2 = new System.Text.StringBuilder(uy + (um == 0 ? " under " : " seen  ")); for (i = 8; i < 130; i++) { int uv = um == 0 ? underRow[i] : planes[3 * 65536 + uy * 256 + i]; ub2.Append(uv <= 1 ? '.' : uv == 0x3A0F ? 'f' : '#'); } Console.WriteLine(ub2); } break;
            case "under": { int ub = 0, un = 0; for (int uy = int.Parse(c[1]); uy <= int.Parse(c[2]); uy++) { splitUnder(uy); for (i = 8; i < 248; i++) { un++; if (underRow[i] != planes[3 * 65536 + uy * 256 + i]) { if (ub++ < 4) Console.Write("({0},{1} {2:X} {3:X}) ", i, uy, underRow[i], planes[3 * 65536 + uy * 256 + i]); } } } Console.WriteLine("under: {0} of {1} dots differ", ub, un); break; }
            case "npc": foreach (var e in npcLog) Console.WriteLine(e); break;
            case "census": foreach (var e in cen) Console.WriteLine("CEN {0} | {1} n {2}-{3} x {4}-{5} y {6}-{7} last {8}", e.Key, e.Value[0], e.Value[1], e.Value[2], e.Value[3], e.Value[4], e.Value[5], e.Value[6], e.Value[7]); break;
            case "asks": askLog = Hex(c[1]); break;   // game 1: tells every story flag its own code tests, sets or clears
            case "line": goPicks = Array.ConvertAll(c[1].Split(','), int.Parse); goPicked = 0; break;   // which line is chosen in lists and questions, from 0
            case "go": { int gr = GoTo(Hex(c[1]), Hex(c[2]), c.Length > 3 ? int.Parse(c[3]) : 60000, 0); if (gr == 6) return false; Console.WriteLine("go {0} {1}: {2} at {3}", c[1], c[2], goWord[gr], Here()); break; }   // go X Y [frames]: walks to a square with real buttons, through doors, talks and fights on the way, until the player is free again after it. Every story flag that changes is told
            case "stay": stayIn = c[1] != "0"; break;   // stay 1: "to" leaves out the ways to the street
            case "near": { int dp = (wram[twoGame ? 0x419 : 0x70D] & 63) << 8 | wram[twoGame ? 0x418 : 0x70C] & 127; var ds = new System.Text.StringBuilder("doors:"); foreach (int p in Reach(dp)) if (Portal(p)) ds.Append(" " + (p & 255).ToString("X2") + "," + (p >> 8).ToString("X2")); Console.WriteLine(ds); break; }   // stairs and exits that can be reached on foot
            case "code": codes = (c.Length > 1 ? c[1] : "").Split(','); codeNow = codes[codeOf = 0]; codeAt = 0; break;   // code NNNN: what the keypads get from now on
            case "street": { int cn = 0; var home = Snap(); streetKey = 0; streetAt = Hex(c[1]) << 16 | Hex(c[2]); var ss = Streets(new System.Collections.Generic.HashSet<int>(), -1, -1, ref cn); int want = streetAt;  streetAt = -1; bool ok = ss.Count == 1; if (ok) { Back(ss[0], true); ok = streetKey != 0 || (Spot() & 0xFF00FF) == want; } if (!ok) Back(home, true); Console.WriteLine("street " + (ok ? streetKey != 0 ? "one step before, press " + streetKey.ToString("X4") : "there" : "NOT FOUND") + ", streets " + cn); break; }   // street X Y: walks to a square of the map seen from above
            case "city": { int cn = 0; var home = Snap(); string all = ""; int cx = c.Length > 2 ? Hex(c[1]) : -1, cy = c.Length > 2 ? Hex(c[2]) : -1; bool ok = false; foreach (var s in Streets(new System.Collections.Generic.HashSet<int>(), cx, cy, ref cn)) { Back(s, false); all += " " + wram[twoGame ? 0x418 : 0x70C].ToString("X2") + "," + (wram[twoGame ? 0x419 : 0x70D] & 63).ToString("X2"); if (wram[twoGame ? 0x418 : 0x70C] == cx && (wram[twoGame ? 0x419 : 0x70D] & 63) == cy) { ok = true; break; } } if (!ok) Back(home, true); Console.WriteLine("city " + (ok ? "there" : cx < 0 ? "all" : "NOT FOUND") + ", streets " + cn + ", ways in:" + all); break; }   // city [X Y]: from a street map, finds the way in to that square, or lists all
            case "arm": Arm(); break;   // a party that has trained: much HP and a sword; everyone well
            case "seek": { for (n = 0; n < 40; n++) { Arm(); sought = Hex(c[1]); if (Flag(sought)) break; seekHad = new byte[256]; for (i = 0; i < 256; i++) seekHad[i] = (byte)(Flag(i) ? 1 : 0); int f0 = frameNo; string tr = Travel(-1, -1, c.Length > 2 ? int.Parse(c[2]) : 400); sought = -1; Told(); Console.WriteLine("seek {0}: {1} | now {2}{3}", c[1], tr, Here(), frameNo - dbgOver <= 3 ? " street" : ""); if (tr.StartsWith("STOPPED")) return false; if (!tr.StartsWith("flag")) break; } sought = -1; break; }   // seek FLAG: tries streets and ways until a story flag is set
            case "to": { int f0 = frameNo; string tr = Travel(Hex(c[1]), Hex(c[2]), c.Length > 3 ? int.Parse(c[3]) : 400); Console.WriteLine("to {0} {1}: {2} | now {3}", c[1], c[2], tr, Here()); if (tr.StartsWith("STOPPED")) return false; break; }   // to X Y: finds a way there through exits, stairs, lifts and streets, all with real buttons
            case "colcount": { var sb = new System.Text.StringBuilder(); for (i = 0; i < 240; i++) if (colHist[i] > 0) sb.Append(" " + (i < 128 ? i.ToString("X2") + (colNow[i] ? "*" : "") : "ink" + (i - 128)) + ":" + colHist[i]); Console.WriteLine("numbers compared {0} times, different {1}, light different {2}", numRuns, numBad, lightBad); Console.WriteLine("corridor {0} frames, graphics new {1}, some colour changed {2}, one the walls use {3}, a line colour {4};{5}", colSeen, colGfx, colAny, colUsed, colInk, sb); break; }
            case "botq": case "bot": {   // bot seed frames every prefix: plays with real buttons: walks to squares not seen yet, opens doors, talks, fights; a picture each <every> frames and in each new place; the buttons go to <prefix>.txt
                var rnd = new Random(int.Parse(c[1])); int lim = frameNo + int.Parse(c[2]), every = int.Parse(c[3]), next = frameNo + every, pics = 0, held = 0, btn = 0, lastFree = frameNo, fights = 0, wasFight = 0, over = 0, ovDir = 0x0800, ovLeft = 0, longest = 0;
                var seen = new System.Collections.Generic.Dictionary<int, int>(); var bad = new System.Collections.Generic.HashSet<int>(); var maps = new System.Collections.Generic.HashSet<int>(); int aim = -1, tries = 0, lastPos = -1, stuck = 0, back = 0; var keepS = new System.Collections.Generic.List<object[]>(); var keepN = new System.Collections.Generic.List<int>(); var lines = new System.Collections.Generic.List<string>(); int[] ox = { 0, 1, 0, -1 }, oy = { -1, 0, 1, 0 };
                int turns = 0, giveUp = int.Parse(c[2]) / 10; while (frameNo < lim && ++turns < giveUp) {
                    int px = wram[twoGame ? 0x418 : 0x70C] & 127, py = wram[twoGame ? 0x419 : 0x70D] & 63, dir = wram[twoGame ? 0xFB : 0x40D] & 3, map = wram[twoGame ? 0x41A : 0x710], pos = map << 16 | py << 8 | px;
                    bool free = frameNo - dbgFree < 3, ov = frameNo - dbgOver < 3; if (fighting() != 0 && wasFight == 0) fights++; wasFight = fighting();
                    if (free || ov) lastFree = frameNo; if (frameNo - lastFree > longest) longest = frameNo - lastFree;
                    if (frameNo - lastFree > (keepS.Count == 0 ? 40000 : 9000)) { stuck++; string sn = c[4] + "_stuck" + stuck.ToString("D2"); Pic(sn + ".png"); Console.WriteLine("bot stuck: no control for 9000 frames at frame " + frameNo + " map " + map.ToString("X2") + " " + px + "," + py); if (keepS.Count == 0) break; back = keepS.Count > 1 && stuck % 3 == 0 ? keepS.Count - 2 : keepS.Count - 1; Restore(keepS[back]); keepS.RemoveRange(back + 1, keepS.Count - back - 1); lines.RemoveRange(keepN[back], lines.Count - keepN[back]); keepN.RemoveRange(back + 1, keepN.Count - back - 1); lastFree = frameNo; aim = -1; lastPos = -1; continue; }
                    if (free && fighting() == 0 && (keepS.Count == 0 || lines.Count - keepN[keepN.Count - 1] > 150)) { keepS.Add(Snap()); keepN.Add(lines.Count); if (keepS.Count > 12) { keepS.RemoveAt(0); keepN.RemoveAt(0); } }
                    int gap = 8; held = 4;
                    if (free) {
                        if (maps.Add(map)) { Console.WriteLine("bot map {0:X2} at {1},{2} frame {3} fights {4}", map, px, py, frameNo, fights); Pic(c[4] + "_" + (pics++).ToString("D3") + ".png"); }
                        int sv; seen.TryGetValue(pos, out sv); seen[pos] = sv + 1;
                        if (aim >= 0 && pos == lastPos) { if (++tries > 3) { bad.Add(aim); tries = 0; aim = -1; } } else { tries = 0; aim = -1; }
                        lastPos = pos;
                        if (c[0] == "bot" && !twoGame && fighting() == 0 && rnd.Next(25) == 0) debugAsk(2, 0, 0, 0, -1);
                        if (rnd.Next(300) == 0) { btn = 0x0040; aim = -1; } else {
                            var from = new System.Collections.Generic.Dictionary<int, int>(); var q = new System.Collections.Generic.Queue<int>(); q.Enqueue(pos); from[pos] = -1; int best = -1, bv = 1 << 30; var far = new System.Collections.Generic.Dictionary<int, int>(); far[pos] = 0;
                            while (q.Count > 0) { int p = q.Dequeue(), x = p & 255, y = p >> 8 & 255; int v; seen.TryGetValue(p, out v); int cost = v * 40 + far[p]; if (p != pos && cost < bv) { bv = cost; best = p; }
                                for (i = 0; i < 4; i++) { if (sceneWall(x, y, i) == 1 || bad.Contains((p & 0xFFFF) * 4 + i + (map << 18))) continue; int nx = x + ox[i], ny = y + oy[i]; if (nx < 0 || ny < 0 || nx > 127 || ny > 63) continue; int np = map << 16 | ny << 8 | nx; if (from.ContainsKey(np)) continue; from[np] = p * 4 + i; far[np] = far[p] + 1; q.Enqueue(np); } }
                            if (best < 0) { btn = new int[]{ 0x0100, 0x0800, 0x0080, 0x0200 }[rnd.Next(4)]; if (rnd.Next(8) == 0) bad.Clear(); }
                            else { int p = best, way = 0; while (from[p] >= 0) { way = from[p] & 3; int pp = from[p] >> 2; if (pp == pos) break; p = pp; }
                                int turn = (way - dir) & 3; btn = turn == 0 ? 0x0800 : turn == 3 ? 0x0200 : 0x0100; if (turn == 0) { aim = (pos & 0xFFFF) * 4 + way + (map << 18); held = 6; gap = twoGame ? 14 : 34; } else { aim = -1; if (!twoGame) gap = 26; } }
                        }
                    } else if (ov) {
                        if (over++ == 0) { Console.WriteLine("bot city map at {0},{1} frame {2}", px, py, frameNo); Pic(c[4] + "_" + (pics++).ToString("D3") + ".png"); }
                        if (--ovLeft < 0) { ovLeft = 1 + rnd.Next(5); ovDir = new int[]{ 0x0800, 0x0400, 0x0200, 0x0100 }[rnd.Next(4)]; } btn = rnd.Next(12) == 0 ? 0x0080 : ovDir; held = 20; gap = 2;
                    } else {
                        int r = rnd.Next(100), hard = frameNo - lastFree > 1500 ? 25 : 12; btn = r < hard ? 0x0400 : r < hard + 5 ? 0x8000 : r < hard + 11 ? 0x0100 : r < hard + 12 ? 0x1000 : 0x0080; if (r > 95) btn = 0x0800; aim = -1; if (frameNo - lastFree > 700 && (frameNo - lastFree) % 900 < 260 || (fighting() == 0 && frameNo - lastFree > 200 && rnd.Next(4) == 0)) btn = 0x8000;
                    }
                    lines.Add(frameNo + " " + btn.ToString("X4") + " " + held); for (i = 0; i < held + gap; i++) if (!Frame(i < held ? btn : 0)) { Console.WriteLine("bot: the game stopped at frame " + frameNo); return false; }
                    if (frameNo >= next) { next += every; Pic(c[4] + "_" + (pics++).ToString("D3") + ".png"); }
                }
                System.IO.File.WriteAllLines(c[4] + ".txt", lines);
                Console.WriteLine("bot done frame {0} squares {1} maps {2} fights {3} longest without control {4}", frameNo, seen.Count, maps.Count, fights, longest); break; }
            case "map": { int mx0 = int.Parse(c[1]), my0 = int.Parse(c[2]); for (int my = my0; my < my0 + int.Parse(c[4]); my++) { string a1 = "", a2 = ""; for (int mx = mx0; mx < mx0 + int.Parse(c[3]); mx++) { string wl = " -~D", ws = " |:d"; bool me = mx == wram[twoGame ? 0x418 : 0x70C] && my == wram[twoGame ? 0x419 : 0x70D]; a1 += "+" + wl[sceneWall(mx, my, 0)] + wl[sceneWall(mx, my, 0)]; a2 += ws[sceneWall(mx, my, 3)] + (me ? "@" : sceneKind(mx, my) != 0 ? "x" : " ") + ws[sceneWall(mx, my, 1)]; } Console.WriteLine(a1 + "\n" + a2); } break; }
            case "tiles": for (int ti = 1; ti + 1 < c.Length; ti += 2) Console.Write("{0},{1}:{2:X4} ", c[ti], c[ti + 1], splitTile(int.Parse(c[ti]), int.Parse(c[ti + 1]))); Console.WriteLine(); break;
            case "look": Look(); break;   // the video settings of three lines and the sprites in sight
            case "shotart": artOnly = Hex(c[2]); Pic(c[1]); artOnly = 15; break;   // only some of the four planes (bits)
            case "keep": kept[c[1]] = Snap(); break;
            case "back": memTalk = 0; memOpen = 0; Restore(kept[c[1]]); break;
            case "store": { var b = new System.Runtime.Serialization.Formatters.Binary.BinaryFormatter(); using (var f = System.IO.File.Create(c[1])) b.Serialize(f, Snap()); break; }
            case "sweep": {   // sweep part of: goes to every square where something happens and prints the first script (game 1) or message (game 2) there
                object[] sw = Snap(); int sk = 0, sp = int.Parse(c[1]), so = int.Parse(c[2]);
                for (int sq = 0; sq < 8192; sq++) { int sx = sq & 127, sy = sq >> 7, kd = twoGame ? rom[0x2BDE6 + sy * 256 + sx * 2] & 63 : sceneKind(sx, sy) & 127; if (kd == 0 || (twoGame ? kd != 29 && (kd < 3 || kd > 17) : (kd & 15) < 6) || sk++ % so != sp) continue;
                    int sd = 0; for (i = 0; i < 4; i++) if (sceneWall(sx, sy, i) != 1) { sd = (i + 2) & 3; break; }
                    Restore(sw); memTalk = 0; memOpen = 0; seenId = -1; bool okS = true; try { okS = Exec("trip " + sy.ToString("X2") + sx.ToString("X2") + (twoGame ? " " + sd : " " + wram[0x710].ToString("X") + " " + sd)); int lim = c.Length > 3 ? int.Parse(c[3]) : 40; for (i = 0; i < lim && okS && seenId < 0; i++) okS = Frame(i > 60 && i % 20 < 4 ? 0x80 : 0); } catch (Exception) { okS = false; }
                    Console.WriteLine("sq {0:X2} {1:X2} kind {2:X2} from {3} id {4:X4}{5} map {6:X2}", sx, sy, kd, sd, seenId & 0xFFFF, okS ? "" : " stopped", twoGame ? wram[0x41A] : wram[0x710]); } Restore(sw); break; }
            case "paint": {   // paint n: draws every frame; how many lines were drawn anew, and what had changed for them (state word, or pal, vram, obj)
                var why = new System.Collections.Generic.SortedDictionary<string, int>(); int all = 0, drawn = 0; var st = new int[4096]; var ob = new int[256]; var hs = new int[4096]; int n0 = int.Parse(c[1]);
                for (n = 0; n < n0; n++) {
                    skipVideo = 0; Buffer.BlockCopy(lineState, 0, st, 0, 16384); Buffer.BlockCopy(lineObj, 0, ob, 0, 1024); Buffer.BlockCopy(lineHash, 0, hs, 0, 16384); int gen = drawGen; paintMark = new bool[256]; lineTests = 0; if (!Frame(0)) return false;
                    for (i = 0; i < 224; i++) { all++; string s = ""; for (int j = 0; j < 16; j++) { if (st[i * 16 + j] != lineState[i * 16 + j]) s += " s" + j; } if (ob[i] != lineObj[i]) s += " obj"; for (int j = 0; j < 16; j++) if (hs[i * 16 + j] != lineHash[i * 16 + j] && (linePal[i] >> j & 1) != 0) s += " pal" + j; if (s != "") { drawn++; int w; why.TryGetValue(s, out w); why[s] = w + 1; } } same0 += lineTests; }
                Console.WriteLine("paint: lines {0}, changed {1}, unchanged as tested {2}, wrong {3}", all, drawn, same0, lineBad); foreach (var kv in why) if (kv.Value > n0) Console.WriteLine("paint why {0} x{1}", kv.Key, kv.Value); if (n0 == 1) Console.WriteLine("paint state main {0:X2} sub {1:X2} math {2:X2} sel {3:X2} win {4:X2} {5:X2} of {6:X2} {7:X2} {8:X2} fixed {9:X} bend {10} {11}", ppu[0x2C], ppu[0x2D], ppu[0x31], ppu[0x30], ppu[0x2E], ppu[0x2F], ppu[0x23], ppu[0x24], ppu[0x25], fixedCol[0], hofs[0], hofs[1]); same0 = 0; break; }
            case "import": using (var r = new System.IO.BinaryReader(System.IO.File.OpenRead(c[1]))) while (r.BaseStream.Position < r.BaseStream.Length) {   // a state file of the 3DS test mode
                var nm = new System.Text.StringBuilder(); byte ch; while ((ch = r.ReadByte()) != 0) nm.Append((char)ch); byte[] d = r.ReadBytes(r.ReadInt32());
                var fi = typeof(P).GetField(nm.ToString(), System.Reflection.BindingFlags.NonPublic | System.Reflection.BindingFlags.Static); if (fi == null) { Console.WriteLine("no " + nm); continue; }
                Array ar = fi.GetValue(null) as Array; if (ar == null) fi.SetValue(null, BitConverter.ToInt32(d, 0)); else Buffer.BlockCopy(d, 0, ar, 0, Math.Min(d.Length, Buffer.ByteLength(ar))); } for (i = 0; i < lineState.Length; i++) lineState[i] = -1; Array.Clear(altState, 0, altState.Length); Array.Clear(altGood, 0, altGood.Length); Array.Clear(lineClean, 0, 256); Array.Clear(lineBack, 0, 256); Array.Clear(idxGood, 0, 256); Array.Clear(lineFew, 0, 256); objFrom = 0; objTo = 256; picGen++; drawGen++; oamGen++; ringGen = -1; sceneStay = 0; break;
            case "fetch": memTalk = 0; memOpen = 0; sceneBuilt = 0; sceneStay = 0; sceneBusy = 0; { var b = new System.Runtime.Serialization.Formatters.Binary.BinaryFormatter(); using (var f = System.IO.File.OpenRead(c[1])) Restore((object[])b.Deserialize(f)); break; }
            case "mash": case "walk": seed = int.Parse(c[1]); mkEnd = 0; for (n = int.Parse(c[2]); n > 0; n--) if (!Frame(c[0] == "mash" ? Monkey() : Walk())) return false; break;
            case "hits": { var sb = new System.Text.StringBuilder("hits"); for (i = 1; i < c.Length; i++) { int p = Hex(c[i]); bool h = false; for (int m = 0; m < 4; m++) h |= seenPC[p << 2 | m]; sb.Append(' ').Append(c[i]).Append(h ? "=yes" : "=no"); } Console.WriteLine(sb); foreach (int y in new int[]{ 100, 116, 117, 119, 122, 125, 130, 134, 138, 145 }) Console.Write(" {0}:{1:X} {2:X} {3:X} {4:X}/{5:X},{6:X},{7:X}", y, planes[y * 256 + 20], planes[65536 + y * 256 + 20], planes[131072 + y * 256 + 20], planes[196608 + y * 256 + 20], lineState[y * 16], lineState[y * 16 + 2], lineState[y * 16 + 3]); Console.WriteLine(); break; }
            case "night": keepPad = true; Console.WriteLine("night: still {0} over {1}", nightFor, nightOver); break;
            case "until": watch = new int[]{ Hex(c[1]) }; watchHit = -1; for (n = int.Parse(c[2]); n > 0 && watchHit < 0; n--) if (!Frame(0)) return false; Console.WriteLine("until {0}: {1}", c[1], watchHit >= 0 ? "hit at frame " + frameNo : "no"); watch = new int[0]; break;
            case "cover": { var o = new System.Collections.Generic.List<string>(); for (i = 0; i < seenPC.Length; i++) if (seenPC[i]) o.Add(i.ToString("X")); System.IO.File.WriteAllLines(c[1], o.ToArray()); break; }
            case "has": { var hs = new System.Text.StringBuilder("has"); for (i = 1; i < c.Length; i++) { int hf = Hex(c[i]); hs.Append(" " + c[i] + ((wram[(twoGame ? 0xE00 : 0x7C0) + (hf >> 3)] >> (hf & 7) & 1) != 0 ? "+" : "-")); } Console.WriteLine(hs); break; }   // has A B C: which story flags are set
            case "flag": { int fl = Hex(c[1]), on = c.Length > 2 ? int.Parse(c[2]) : 1; if (on != 0) wram[(twoGame ? 0xE00 : 0x7C0) + (fl >> 3)] |= (u8)(1 << (fl & 7)); else wram[(twoGame ? 0xE00 : 0x7C0) + (fl >> 3)] &= (u8)~(1 << (fl & 7)); break; }
            // trip pos [area dir]: steps onto a tile. fight group [size]: starts a random battle. Both turn left first.
            case "trip": if (twoGame) { tripPos = Hex(c[1]); tripDir = c.Length > 2 ? Hex(c[2]) : -1; homeCount = 0; for (i = 0; i < 40; i++) if (!Frame(i < 4 ? 0x0800 : 0)) return false; break; }
                tripPos = Hex(c[1]); tripArea = c.Length > 2 ? Hex(c[2]) : -1; tripDir = c.Length > 3 ? Hex(c[3]) : -1; homeCount = 0; for (i = 0; i < 40; i++) if (!Frame(i < 4 ? 0x0200 : 0)) return false; break;
            // talk id: runs any script by number, from a harmless conversation tile. flags seed: random story flags, keeping the first and last bytes.
            case "texts": {   // texts from to [prefix]: game 2, every message of these numbers in the window of a conversation; with a prefix a picture of each page
                int skipped = 0, played = 0; object[] at0 = Snap(); for (int id = Hex(c[1]); id <= Hex(c[2]); id++) {
                    memTalk = 0; memOpen = 0; Restore(at0); txId = id; txTalk = id >> 12 == 4 || id >> 12 == 5; txDone = 0; for (i = 0; i < 4; i++) txRow[i] = ""; talkId = id; txOn = true; int pg = 0, wait0 = txLines;
                    scriptAt = 0x21864B; callTo = 0x0096BF; callA = 0; int lim = 40000; for (n = 0; n < lim && txDone < 2; n++) { bool tap = n > 30 && n % 24 < 4; if (c.Length > 3 && txDone == 1 && n % 24 == 23) Pic(c[3] + id.ToString("X4") + "_" + (pg++).ToString("00") + ".png"); if (!Frame(tap ? 0x0080 : 0)) return false; }
                    if (txDone < 2) { Console.WriteLine("{0:X4} NEVER ENDED (state {1})", id, txDone); skipped++; } else played++; txOn = false; talkId = -1;
                }
                Console.WriteLine("played {0}, not ended {1}, frame {2}", played, skipped, frameNo); break; }
            case "text": lastText = textId = Hex(c[1]); talkId = 0x400A; tripPos = 0x0405; tripArea = -1; tripDir = 0; homeCount = 0; for (i = 0; i < 40; i++) if (!Frame(i < 4 ? 0x0200 : 0)) return false; break;   // game 1: this very text, table << 14 | group << 8 | message
            case "talk": if (twoGame) { talkId = Hex(c[1]); break; }   // the next message shown is replaced
                talkId = Hex(c[1]); tripPos = 0x0405; tripArea = -1; tripDir = 0; homeCount = 0; for (i = 0; i < 40; i++) if (!Frame(i < 4 ? 0x0200 : 0)) return false; break;
            case "flags": if (twoGame) { seed = int.Parse(c[1]); for (i = 1; i < 20; i++) wram[0xE00 + i] = (u8)(Rnd(256) & Rnd(256)); break; } else { seed = int.Parse(c[1]); for (i = 1; i < 31; i++) wram[0x7C0 + i] = (u8)(Rnd(256) & Rnd(256)); wram[0x7C0 + 5] &= 0x7F; break; }
            case "fight": if (twoGame) { fightGroup = Hex(c[1]); fightSize = c.Length > 2 ? Hex(c[2]) : 0xFFFF; homeCount = 0; for (i = 0; i < 40; i++) if (!Frame(i < 4 ? 0x0800 : 0)) return false; break; }
                fightGroup = Hex(c[1]); fightSize = c.Length > 2 ? Hex(c[2]) : 0; homeCount = 0; for (i = 0; i < 40; i++) if (!Frame(i < 4 ? 0x0200 : 0)) return false; break;
            // home seed frames: random buttons until the player is back in control
            // the Debug page: dwarp x y map dir, dfight id, dadd id, dset switches
            case "dwarp": case "dfight": { foeCount = 0; int r0 = c[0] == "dwarp" ? debugAsk(1, Hex(c[1]) | Hex(c[2]) << 8, Hex(c[3]), Hex(c[4]), 0) : debugAsk(2, 0, 0, 0, Hex(c[1])); for (i = 0; i < 30 && dbgDo != 0; i++) if (!Frame(0)) return false; Console.WriteLine(line + ": " + r0 + (dbgDo != 0 ? " STILL WAITING" : "")); break; }
            case "askmeet": debugAsk(2, 0, 0, 0, -1); break;
            case "meet": { debugAsk(2, 0, 0, 0, -1); if (twoGame) wram[0x7A5] = 0; for (i = 0; i < 60; i++) if (!Frame(0)) return false; int m1 = w2(twoGame ? 0x79F : 0x50A), m2 = twoGame ? w2(0x7A1) : 0xFFFF; Console.WriteLine("meet map {0:X2} {1} {2} L{3} + {4}", wram[0x41A], dbgDo != 0 ? "WAITING" : "", m1 < 512 ? Name(m1) : "?", m1 < 512 ? demonLevel(m1) : 0, m2 < 512 ? Name(m2) + " L" + demonLevel(m2) : "-"); break; }   // a chance battle here and now
            case "hot": { hot = new System.Collections.Generic.Dictionary<int, int>(); for (i = 0; i < int.Parse(c[1]); i++) if (!Frame(i < 4 && c.Length > 2 ? Hex(c[2]) : 0)) return false; var hk = new System.Collections.Generic.List<int>(hot.Keys); hk.Sort((p1, p2) => hot[p2] - hot[p1]); for (i = 0; i < hk.Count && i < 6000; i++) Console.Write("{0:X6}:{1} ", hk[i], hot[hk[i]]); Console.WriteLine(); hot = null; break; }   // where the game spends its time
            case "regs": Console.Write("PC {0:X6} A {1:X4} X {2:X4} Y {3:X4} S {4:X4} D {5:X4} MX {6}:", PC, A, X, Y, S, D, MX); for (i = 1; i < 40; i++) Console.Write(" {0:X2}", wram[S + i]); Console.WriteLine(); break;
            case "spc": Console.Write("spc PC {0:X4} A {1:X2} X {2:X2} Y {3:X2} toCpu {4:X2} {5:X2} {6:X2} {7:X2} toSpc {8:X2} {9:X2} {10:X2} {11:X2} hold {12:X4} new {13} ask {14:X2}:", sPC, sA, sX, sY, toCpu[0], toCpu[1], toCpu[2], toCpu[3], toSpc[0], toSpc[1], toSpc[2], toSpc[3], spcHold, portNew, wram[0x982]); for (i = -24; i < 24; i++) Console.Write((i == 0 ? " >" : " ") + aram[(sPC + i) & 0xFFFF].ToString("X2")); Console.WriteLine(); break;
            case "idle": stackAsk = true; if (!Frame(0)) return false; break;
            case "talkend": talkEnd = Hex(c[1]); break;   // how the next talk in game 2 ends: 6 and 7, it joins
            case "narrow": wrapLess = 2 * (24 - int.Parse(c[1])); break;   // narrow N: game 1's box is taken to hold only N letters
            case "wraps": wrapPic = c[1]; break;   // wraps PREFIX: tells each word moved to the next line, with a picture a little later
            case "over": overLog = new System.Collections.Generic.HashSet<string>(); overAt = 2 * int.Parse(c[1]); break;   // over N: game 1's lines of more than N letters
            case "stray": stray = c[1]; break;   // stray PREFIX: a picture whenever letters change at the right edge, beside the message box
            case "reel": reel = c.Length > 2 ? c[1] : null; reelN = 0; reelAt = c.Length > 3 ? int.Parse(c[3]) : 0; reelStep = c.Length > 2 ? int.Parse(c[2]) : 1; break;   // reel PREFIX FRAMES: a picture every so many frames, up to 60
            case "dadd": Console.WriteLine(line + " " + Name(Hex(c[1])) + ": " + demonAdd(Hex(c[1]), purse()) + " at " + ownSlot(Hex(c[1])).ToString("X4")); break;
            case "dset": dbgSet = Hex(c[1]); break;
            case "endfight": { int e = Hex(c[1]), q = 0; for (n = int.Parse(c[2]); n > 0 && q < 20; n--) { q = frameNo - dbgFree < 3 && fighting() == 0 ? q + 1 : 0; if (!Frame(fighting() != 0 && n % 16 < 4 ? e != 0 && n % 64 < 4 ? 0x0100 : 0x0080 : 0)) return false; } Console.WriteLine("endfight: " + (q > 0 ? "over" : "NOT OVER") + " at " + Here()); break; }   // endfight 0 N: presses A until the player is free again, without a step; endfight 1: also right now and then (to get to ESCAPE)
            case "where": if (twoGame) Console.WriteLine("scroll {0:X8}", hofs[1] << 16 | vofs[1] & 0xFFFF); Console.WriteLine("where {0:X2} {1:X2} map {2:X2} dir {3} free {4} over {5}", wram[twoGame ? 0x418 : 0x70C], wram[twoGame ? 0x419 : 0x70D], wram[twoGame ? 0x41A : 0x710], wram[twoGame ? 0xFB : 0x40D], frameNo - dbgFree, frameNo - dbgOver); break;
            case "home": { seed = int.Parse(c[1]); mkEnd = 0; int lim = int.Parse(c[2]), f0 = frameNo; for (n = lim; n > 0 && homeCount == 0; n--) if (!Frame(Monkey())) return false; Console.WriteLine("{0} after {1} frames, pos {2:X2}{3:X2} area {4:X2} new {5}", homeCount > 0 ? "home" : "AWAY", frameNo - f0, wram[twoGame ? 0x419 : 0x70D], wram[twoGame ? 0x418 : 0x70C], wram[twoGame ? 0x304 : 0x710], newCount); newCount = 0; break; }
            // trace n: runs n frames without buttons and prints brightness changes and blocks run for the first time
            case "trace": { int lb = -1; bool[] had = (bool[])seenPC.Clone(); for (n = int.Parse(c[1]); n > 0; n--) { if (!Frame(0)) return false; int br = ppu[0]; var nb = new System.Text.StringBuilder(); int k = 0; for (i = 0; i < 0x1000000; i++) if (seenPC[i] && !had[i]) { had[i] = true; if (k++ < 24) nb.Append(" ").Append((i >> 2).ToString("X6")); } if (br != lb || k > 0) Console.WriteLine("{0} bright {1:X2} new {2}{3}", frameNo, br, k, nb); lb = br; } break; }
            case "oam": { var sb = new System.Text.StringBuilder("obsel " + ppu[1].ToString("X2")); for (i = 0; i < 128; i++) { int ex = oam[512 + (i >> 2)] >> ((i & 3) * 2) & 3; if (oam[i * 4 + 1] < 0xE0) sb.Append(string.Format(" {0}:{1:X}{2:X2},{3:X2},{4:X2}{5:X2}{6}", i, ex & 1, oam[i * 4], oam[i * 4 + 1], oam[i * 4 + 3], oam[i * 4 + 2], (ex & 2) != 0 ? "L" : "")); } Console.WriteLine(sb); foreach (int y in new int[]{ 100, 116, 117, 119, 122, 125, 130, 134, 138, 145 }) Console.Write(" {0}:{1:X} {2:X} {3:X} {4:X}/{5:X},{6:X},{7:X}", y, planes[y * 256 + 20], planes[65536 + y * 256 + 20], planes[131072 + y * 256 + 20], planes[196608 + y * 256 + 20], lineState[y * 16], lineState[y * 16 + 2], lineState[y * 16 + 3]); Console.WriteLine(); break; }
            case "finish": Finish("lab"); break;   // writes the WAV file
            case "mode7": {   // the mode 7 registers and, unless the name is "-", the whole 1024x1024 map
                Console.WriteLine("m7 {0} {1} {2} {3} {4} {5} {6} {7} {8}", m7r[0], m7r[1], m7r[2], m7r[3], m7r[4], m7r[5], m7r[6], m7r[7], ppu[0]); if (c[1] == "-") break;
                var mb = new System.Drawing.Bitmap(1024, 1024); for (int my = 0; my < 1024; my++) for (int mx = 0; mx < 1024; mx++) { int t = vram[((my >> 3) * 128 + (mx >> 3)) * 2], q = vram[(t * 64 + (my & 7) * 8 + (mx & 7)) * 2 + 1], cc = cgram[q * 2] | cgram[q * 2 + 1] << 8; mb.SetPixel(mx, my, q == 0 ? System.Drawing.Color.Transparent : System.Drawing.Color.FromArgb((cc & 31) * 255 / 31, (cc >> 5 & 31) * 255 / 31, (cc >> 10 & 31) * 255 / 31)); }
                mb.Save(c[1]); break; }
            // foes: the enemies the bottom screen would show. book: the demons met so far. takes a b: resistances of demons a to b
            case "foes": for (i = 0; i < foeCount; i++) { var sb = new System.Text.StringBuilder("foe " + foeId[i].ToString("X2") + " " + Name(foeId[i]) + " met " + foeMet[i] + ":"); for (int q = 0; q < 16; q++) sb.Append(" " + demonTakes(foeId[i], q)); Console.WriteLine(sb); } if (foeCount == 0) Console.WriteLine("no foes"); break;
            case "book": { var sb = new System.Text.StringBuilder("book:"); for (i = 0; i < 512; i++) if (bookBit(0, i) != 0) sb.Append(" " + i.ToString("X") + "=" + Name(i)); Console.WriteLine(sb); foreach (int y in new int[]{ 100, 116, 117, 119, 122, 125, 130, 134, 138, 145 }) Console.Write(" {0}:{1:X} {2:X} {3:X} {4:X}/{5:X},{6:X},{7:X}", y, planes[y * 256 + 20], planes[65536 + y * 256 + 20], planes[131072 + y * 256 + 20], planes[196608 + y * 256 + 20], lineState[y * 16], lineState[y * 16 + 2], lineState[y * 16 + 3]); Console.WriteLine(); break; }
            case "takes": for (int d = Hex(c[1]); d <= Hex(c[2]); d++) { var sb = new System.Text.StringBuilder(d.ToString("X3") + " " + Name(d).PadRight(18) + demonLevel(d).ToString().PadLeft(4)); for (int q = 0; q < 16; q++) sb.Append(demonTakes(d, q).ToString().PadLeft(4)); Console.WriteLine(sb); } break;
            // fuse a b: what the two make. fuseall max: every pair, and checks that the game's state is untouched
            case "fuselog": fuseLog = true; if (c.Length > 2) { fuseLo = Hex(c[1]); fuseHi = Hex(c[2]); } break;
            case "fusefor": { int want = Hex(c[1]), n0 = 0; for (int a0 = 0; a0 < 255; a0++) for (int b0 = 0; b0 < 255; b0++) if (fuse(a0, b0) == want) { if (n0++ < 12) Console.WriteLine("  {0:X2} {1} {2} + {3:X2} {4} {5}", a0, Name(a0), demonLevel(a0), b0, Name(b0), demonLevel(b0)); } Console.WriteLine("{0}: {1} pairs", Name(want), n0); break; }
            case "fuse": { int r = fuse(Hex(c[1]), Hex(c[2])); Console.WriteLine("fuse {0} + {1} = {2}{3}  ({4} blocks)", Name(Hex(c[1])), Name(Hex(c[2])), r < 0 ? "nothing" : Name(r) + " " + demonLevel(r), fuseRandom != 0 ? " (dice)" : "", fuseSteps); break; }
            case "fuseall": { int top = Hex(c[1]), none = 0, dice = 0, most = 0; long sum = 0; var made = new int[512]; var w0 = (u8[])wram.Clone(); var v0 = (u8[])vram.Clone(); var p0 = (u8[])ppu.Clone(); var s0 = (u8[])sram.Clone(); int[] g0 = { A, X, Y, S, D, DB, PC, MX, E, T, mulA, divA, quot, prod, mpy, vmAddr, frameNo, lastT, sBad, miss, wmAddr, picGen };
                var log = new System.IO.StreamWriter(c[2]); for (int a = 0; a <= top; a++) for (int b = 0; b <= top; b++) { int r = fuse(a, b); if (r < 0) none++; else made[r]++; if (fuseRandom != 0) dice++; if (fuseSteps > most) most = fuseSteps; sum += fuseSteps; log.WriteLine("{0:X2} {1:X2} {2:X3} {3}", a, b, r & 0xFFF, fuseRandom); } log.Close();
                int[] g1 = { A, X, Y, S, D, DB, PC, MX, E, T, mulA, divA, quot, prod, mpy, vmAddr, frameNo, lastT, sBad, miss, wmAddr, picGen }; int bad = 0; for (i = 0; i < g0.Length; i++) if (g0[i] != g1[i]) { bad++; Console.WriteLine("register " + i + " changed"); }
                for (i = 0; i < 131072; i++) if (w0[i] != wram[i]) bad++; for (i = 0; i < 65536; i++) if (v0[i] != vram[i]) bad++; for (i = 0; i < 64; i++) if (p0[i] != ppu[i]) bad++; for (i = 0; i < 8192; i++) if (s0[i] != sram[i]) bad++;
                int kinds = 0; for (i = 0; i < 512; i++) if (made[i] > 0) kinds++; Console.WriteLine("fuseall: {0} pairs give nothing, {1} use dice, {2} different results, blocks {3} on average, {4} at most, state differences {5}", none, dice, kinds, sum / ((top + 1) * (top + 1)), most, bad); break; }
            // fuseif log: each of the SMT if... demons with every other, both ways round
            case "fuseif": { var log = new System.IO.StreamWriter(c[1]); int none = 0, swap = 0; var made = new int[512]; for (int a = 0x147; a < 0x15E; a++) for (int b = 1; b < 0x15E; b++) { if (b == 0xFF) b = 0x147; int r = fuse(a, b), q = fuse(b, a); if (r != q) swap++; if (r < 0) none++; else made[r]++; log.WriteLine("{0:X3} {1:X3} {2:X3} {3} + {4} = {5}", a, b, r & 0xFFF, Name(a), Name(b), r < 0 ? "-" : Name(r)); } log.Close(); int kinds = 0; for (i = 0; i < 512; i++) if (made[i] > 0) kinds++; Console.WriteLine("fuseif: {0} nothing, {1} depend on the order, {2} different results", none, swap, kinds); break; }
            // buy id: from the compendium. reg id: puts a demon in it. race id
            case "buy": Console.WriteLine("buy {0} for {1}: {2}, money {3}, slot {4:X}", Name(Hex(c[1])), demonPrice(Hex(c[1])), demonBuy(Hex(c[1])), purse(), ownSlot(Hex(c[1]))); break;
            case "hall": Console.WriteLine("hall asked {0}, menu {1:X6}", hallAsk, hallFrom); if (c.Length > 1) hallAsk = Hex(c[1]); break;
            case "pic": picId = Hex(c[1]); if (c.Length > 2) picAt = Hex(c[2]); break;
            case "option": optBook = Hex(c[1]); break;
            case "copy": for (i = 0; i < int.Parse(c[3]); i++) wram[Hex(c[2]) + i] = wram[Hex(c[1]) + i]; break;
            case "chips": chipsAdd(int.Parse(c[1])); Console.WriteLine("chips " + chips()); break;
            case "may": for (i = 0x135; i < 0x147; i++) Console.WriteLine("{0:X} {1,-15} L{2} chips {3} fee {4} old {5:X} way {6} may {7}", i, Name(i), demonLevel(i), extraNeeds(i, 0), extraFee(i), extraNeeds(i, 3), extraWay(i), extraMay(i)); break;
            case "make": Console.WriteLine("make {0}: {1}, chips {2}, money {3}, slot {4:X}", Name(Hex(c[1])), extraMake(Hex(c[1])), chips(), purse(), ownSlot(Hex(c[1]))); break;
            case "reduce": Console.WriteLine("reduce {0}: {1}, chips {2}, money {3}, slot {4:X}", Name(Hex(c[1])), extraReduce(Hex(c[1])), chips(), purse(), ownSlot(Hex(c[1]))); break;
            case "script": scriptAt = Hex(c[1]); callTo = 0x0096BF; callA = 0; for (i = 0; i < 6; i++) if (!Frame(0)) return false; break;   // game 2: one of its scripts, as a place would start it
            case "passed": Console.WriteLine("passed {0:X2} {1:X2} {2:X2} {3:X2} {4:X2} {5:X2} found {6:X2} {7:X2} {8:X2} {9:X2} {10:X2} {11:X2}", visPassed(0), visPassed(1), visPassed(2), visPassed(3), visPassed(4), visPassed(5), memSide[24], memSide[25], memSide[26], memSide[27], memSide[28], memSide[29]); break;
            case "bars": { var hy = new System.Collections.Generic.HashSet<string>(); for (n = int.Parse(c[1]); n > 0; n--) { if (!Frame(Monkey())) return false; if ((n & 7) == 0 && oam[48 * 4 + 2] == 1 && oam[48 * 4 + 1] < 224) { string ky = "x" + oam[192] + " y" + oam[193]; if (hy.Add(ky)) { Console.WriteLine("bar " + ky + " frame " + frameNo + " main " + ppu[0x2C].ToString("X2") + " math " + ppu[0x31].ToString("X2") + " prio " + (oam[195] >> 4 & 3)); int hyn = hy.Count; if (hyn < 24) { var bf = new System.Runtime.Serialization.Formatters.Binary.BinaryFormatter(); using (var f = System.IO.File.Create(c[2] + hyn + ".st")) bf.Serialize(f, Snap()); Pic(c[2] + hyn + ".png"); } } } } break; }
            case "barfilm": { string bw = ""; for (n = 0; n < int.Parse(c[2]); n++) { if (!Frame(n < 4 ? Hex(c[1]) : 0)) return false; string bs = "y" + oam[193] + " tile" + oam[194] + " vofs " + (lineState[128 * 16 + 7] >> 16 & 1023) + " " + (lineState[136 * 16 + 7] >> 16 & 1023) + " " + (lineState[142 * 16 + 7] >> 16 & 1023) + " " + (lineState[150 * 16 + 7] >> 16 & 1023); if (bs != bw) Console.WriteLine("  " + n + " " + bs); bw = bs; } break; }
            case "barfix": barOpt = Hex(c[1]); break;
            case "opens": for (int ox = 1; ox < 30; ox++) for (int oy = 1; oy < 30; oy++) if ((sceneKind(ox, oy) & 128) == 0 && sceneWall(ox, oy, 0) == 0 && sceneWall(ox, oy, 2) == 0 && sceneWall(ox, oy, 1) == 1) Console.Write(ox.ToString("X") + "," + oy.ToString("X") + " "); Console.WriteLine(); break;
            case "layers": {   // layers seed frames prefix: random play; does the sharper picture's order of planes hide bright pixels (letters) the game shows?
                seed = int.Parse(c[1]); mkEnd = 0; var lyKeys = new System.Collections.Generic.HashSet<string>(); int lyN = 0, lyLook = 0, lyWide = 0;
                for (n = 0; n < int.Parse(c[2]); n++) {
                    if (!Frame(Monkey())) return false; if (n % 24 != 0) continue;
                    var lyS = Snap(); int[][] lyP = new int[2][]; bool lyOn = false; int lySkip = skipVideo, lyWas = splitOpt;
                    for (int lk = 0; lk < 2; lk++) {
                        Restore(lyS); splitOpt = 1 - lk; skipVideo = 0; drawGen++; Frame(0); drawGen++; Frame(0); if (lk == 0) lyOn = splitOn != 0; int[] o = new int[256 * 224];
                        for (int yy = 0; yy < 224; yy++) for (int xx = 0; xx < 256; xx++) { int v = 0; for (int pp = 0; pp < 4; pp++) { int q = lk == 0 && splitOn != 0 && yy < 119 && pp < 2 ? pp ^ 1 : pp; int w = planes[q * 65536 + yy * 256 + xx]; if (w != 0) v = w; } o[yy * 256 + xx] = v; }
                        lyP[lk] = o; if (!lyOn) break;
                    }
                    Restore(lyS); splitOpt = lyWas; skipVideo = lySkip; drawGen++; if (!lyOn) continue; lyLook++;
                    int lost = 0, x0 = 256, y0 = 224, x1 = 0, y1 = 0;
                    for (i = 0; i < 256 * 224; i++) { int a = lyP[0][i], b = lyP[1][i]; bool wa = (a >> 11 & 31) > 18 && (a >> 6 & 31) > 18, wb = (b >> 11 & 31) > 18 && (b >> 6 & 31) > 18; if (wb && !wa) { lost++; x0 = Math.Min(x0, i & 255); x1 = Math.Max(x1, i & 255); y0 = Math.Min(y0, i >> 8); y1 = Math.Max(y1, i >> 8); } }
                    if (lost < 4) continue; string ky = x0 / 8 + "," + y0 / 8 + "," + x1 / 8 + "," + y1 / 8; if (!lyKeys.Add(ky) || lyN > 11) continue;
                    lyN++; Console.WriteLine("  lost " + lost + " at " + x0 + "," + y0 + " to " + x1 + "," + y1 + " frame " + frameNo + (sceneOn != 0 ? " 3D" : ""));
                    if (c.Length > 3) { var bf = new System.Runtime.Serialization.Formatters.Binary.BinaryFormatter(); using (var f = System.IO.File.Create(c[3] + lyN + ".st")) bf.Serialize(f, lyS); Pic(c[3] + lyN + ".png"); Restore(lyS); }
                }
                Console.WriteLine("  layers: " + lyLook + " split pictures compared, kinds of loss " + lyKeys.Count); break; }
            case "rooms": {
                int rmEvery = int.Parse(c[1]), rmFrom = int.Parse(c[2]), rmK = 0; var rmS = Snap(); var rmC = new System.Collections.Generic.SortedDictionary<string,int>();
                int rx0 = twoGame ? 0x418 : 0x70C, rd0 = twoGame ? 0xFB : 0x40D; int[] rdx = { 0, 1, 0, -1 }, rdy = { -1, 0, 1, 0 };
                for (int ry = 0; ry < 64; ry++) for (int rx = 0; rx < 128; rx++) for (int rd = 0; rd < 4; rd++) {
                    int nx = rx + rdx[rd], ny = ry + rdy[rd]; if (sceneDoes(nx, ny) == 0 || sceneWall(rx, ry, rd) == 1 || sceneDoes(rx, ry) != 0) continue; if (!twoGame && (sceneKind(rx, ry) & 128) != 0) continue;
                    if (rmK++ % rmEvery != rmFrom) continue; Restore(rmS); sceneStay = 0; sceneBuilt = 0;
                    wram[rx0] = (u8)rx; wram[rx0 + 1] = (u8)(ry | (twoGame ? wram[rx0 + 1] & 0xC0 : 0)); wram[rd0] = (u8)rd; if (!twoGame) wram[0x40E] = (u8)rd;
                    int kind = rom[(twoGame ? 0x2BDE6 : 0x20001) + ny * 256 + nx * 2] & 63, held = 0, seen = 0, back = 0, i2; bool moved = false;
                    for (i2 = 0; i2 < 400; i2++) { if (!Frame(i2 < 14 ? 0x0800 : 0)) { Console.WriteLine("stop"); return false; }
                        bool there = (wram[rx0] != rx || (wram[rx0 + 1] & 63) != ry); if (there) moved = true;
                        if (sceneStay > 1) held++; else if (moved && sceneOn != 0 && bright[60] > 0 && (ppu[0] & 15) > 3 && sceneX() == nx && sceneY() == ny) seen++; if (moved && i2 > 60 && sceneStay == 0 && held == 0) break; }
                    string key = "kind " + kind.ToString("X2") + (!moved ? " no step" : held == 0 ? " NEVER HELD" : sceneStay > 1 ? (sceneOn == 0 ? " held, another picture" : (ppu[0] & 15) < 4 || (ppu[0] & 128) != 0 ? " held, dark" : " held, view stays") : seen > 0 ? " then walks in" : " then elsewhere");
                    if (!rmC.ContainsKey(key)) { rmC[key] = 0; Console.WriteLine("  first " + key + " at " + rx + "," + ry + "/" + rd + " held " + held + " seen " + seen); if (c.Length > 3) Pic(c[3] + key.Replace(" ", "_").Replace(",", "") + ".png"); } rmC[key]++;
                }
                foreach (var kv in rmC) Console.WriteLine("  " + kv.Key + ": " + kv.Value); break; }
            case "classes": for (i = 0; i < 0x162; i++) { if (i >= demonCount() && extraAt(i) == 0) continue; Console.Write(i.ToString("X") + ":" + demonRace(i) + ":" + Name(i) + " "); } Console.WriteLine(); break;
            case "bought": visBuyA = Hex(c[1]); visBuyB = Hex(c[2]); break;
            case "coinopt": optCoin = Hex(c[1]); break;
            case "casino": Console.WriteLine("casino: ask {0} kind {1} at {2:X} coins {3}, adding {4}: {5}", hallAsk, casinoKind(), casinoAt(), casinoCoins(), c[1], casinoAdd(int.Parse(c[1]))); Console.WriteLine("  slots {0} {1} {2}", w2(0x3B0), w2(0x3B4), w2(0x3B8)); hallAsk = 0; break;
            case "visopt": optVis = Hex(c[1]); garageScript(); break;
            case "uses": { sceneNumbers(); var cn = new int[128]; for (i = 0; i < 196608; i++) cn[sceneNum[i] & 127]++; var ps = ""; foreach (var ci in new int[]{ 0x2A, 0x2C, 0x2D, 0x2F, 0x3B, 0x3C, 0x3D, 0x3F }) ps += " " + ci.ToString("X2") + ":" + cn[ci]; Console.WriteLine("uses" + ps);
                var op = (int[])pal.Clone(); var oi = (int[])sceneInk.Clone(); int og = picGen; for (int fr = 0; fr < 12; fr++) { if (!Frame(0)) return false; string dd = ""; for (i = 16; i < 128; i++) if (pal[i] != op[i]) dd += " " + i.ToString("X2") + (cn[i] > 0 ? "!" : ""); int di = 0; for (i = 0; i < 112; i++) if (sceneInk[i] != oi[i]) di++; Console.WriteLine("frame " + fr + " on " + sceneOn + " ink " + di + " pic " + (picGen - og) + " pal" + dd); op = (int[])pal.Clone(); oi = (int[])sceneInk.Clone(); } break; }
            case "anim": {   // anim n: which tiles change from frame to frame, and how many of the lines drawn anew for it look any different
                skipVideo = 0; if (c.Length < 3) { if (!Frame(0)) return false; if (!Frame(0)) return false; } Console.WriteLine("anim state mode {0:X2} scene {1} roll {2} wild {3} view {4} free {5} win {6:X2} {7:X2} mos {8:X2} main {9:X2} sub {10:X2} math {11:X2} sel {12:X2}", ppu[5], sceneOn, roll, wildPic, viewMode, mathFree(100), ppu[0x2E], ppu[0x2F], ppu[6], ppu[0x2C], ppu[0x2D], ppu[0x31], ppu[0x30]); Console.WriteLine("anim window layers " + hidden(0, 0) + hidden(0, 100) + hidden(0, 128) + hidden(0, 255));
                for (n = 0; n < int.Parse(c[1]); n++) { var ov = (byte[])vram.Clone(); var rt = (int[])ringTag.Clone(); var rp = (int[])ringPal.Clone(); var ra = (int[])ringAt.Clone(); var op = (ushort[])planes.Clone(); var ln = (int[])lineNew.Clone(); int ld = lineDraws; if (!Frame(0)) return false;
                    var pg = new System.Collections.Generic.SortedDictionary<int, int>(); for (i = 0; i < 65536; i++) if (ov[i] != vram[i]) { int q = i >> 5; int w; pg.TryGetValue(q, out w); pg[q] = w + 1; }
                    int nw = 0, df = 0, px = 0; for (int y = 0; y < 224; y++) { if (ln[y] == lineNew[y]) continue; nw++; int d = 0; for (int pl = 0; pl < 4; pl++) for (i = 0; i < 256; i++) if (op[pl * 65536 + y * 256 + i] != planes[pl * 65536 + y * 256 + i]) d++; if (d > 0) df++; px += d; }
                    var sb = new System.Text.StringBuilder(); int cnt = 0; foreach (var kv in pg) { if (cnt++ < 40) sb.Append(" " + (kv.Key * 32).ToString("X4")); }
                    int r1 = 0, r2 = 0, r3 = 0; for (i = 0; i < 6144; i++) if (rt[i] != ringTag[i]) r1++; else if (rp[i] != ringPal[i]) r2++; else if (ra[i] != ringAt[i]) r3++; Console.WriteLine("ring new " + r1 + " colours " + r2 + " pictures " + r3 + " scroll " + hofs[0] + " " + vofs[0] + " " + hofs[1] + " " + vofs[1]);
                    Console.WriteLine("anim " + n + ": drawn " + (lineDraws - ld) + ", new " + nw + ", differ " + df + ", points " + px + ", 32-byte tiles changed " + pg.Count + ":" + sb); } break; }
            case "gather": {   // gather seed frames prefix [new]: random play; a state for the 3DS app of every screen whose letters stand elsewhere than in those before
                seed = int.Parse(c[1]); mkEnd = 0; int gaNew = c.Length > 4 ? int.Parse(c[4]) : 40, gaMine = 0; bool[] gaLast = null; int gaStill = 0;
                for (n = 0; n < int.Parse(c[2]) && gaMine < 12; n++) { skipVideo = 0; if (!Frame(Monkey())) break; if (n % 4 != 0) continue; if ((bright[60] & 31) != 15 || (bright[170] & 31) != 15) { gaStill = 0; continue; }
                    var ga = new bool[896]; for (int yy = 0; yy < 224; yy++) for (int xx = 0; xx < 256; xx++) { int v = 0; for (int pp = 3; pp >= 0 && v == 0; pp--) v = planes[(splitOn != 0 && yy < 119 && pp < 2 ? pp ^ 1 : pp) * 65536 + yy * 256 + xx]; if ((v >> 11 & 31) > 20 && (v >> 6 & 31) > 20 && (v >> 1 & 31) > 20) ga[yy / 8 * 32 + xx / 8] = true; }
                    int df = gaLast == null ? 99 : 0; if (gaLast != null) for (i = 0; i < 896; i++) if (ga[i] != gaLast[i]) df++; gaLast = ga; gaStill = df == 0 ? gaStill + 1 : 0; if (gaStill != 1) continue;
                    bool old = false; foreach (var kn in gaKnown) { df = 0; for (i = 0; i < 896 && df < gaNew; i++) if (ga[i] != kn[i]) df++; if (df < gaNew) { old = true; break; } } if (old) continue;
                    gaKnown.Add(ga); gaMine++; ExportTo(c[3] + (gaOut++).ToString("D3") + ".bin"); }
                Console.WriteLine("gather " + gaOut); break; }
            case "peep": {   // peep seed frames [prefix]: random play; full pages where letters covered on a lower plane would show beside the cover when the planes move apart for 3D
                seed = int.Parse(c[1]); mkEnd = 0; var unKeys = new System.Collections.Generic.HashSet<string>(); int unN = 0, unLook = 0;
                for (n = 0; n < int.Parse(c[2]); n++) {
                    if (!Frame(Monkey())) return false; if (n % 12 != 0) continue; if (splitOn != 0 || sceneOn != 0 || (lineState[60 * 16 + 1] >> 8 & 7) != 1 || bright[60] != 15) continue; unLook++;
                    for (int side = -1; side < 2; side += 2) { int lit = 0, x0 = 256, y0 = 224, x1 = 0, y1 = 0;
                        for (int yy = 1; yy < 223; yy++) for (int xx = 8; xx < 248; xx++) {
                            int was = 0, top = 0; for (int pp = 3; pp >= 0 && top == 0; pp--) { int sx = xx - side * (int)((3 - pp) * 1.5 + 0.5); int w = planes[pp * 65536 + yy * 256 + sx]; if (w != 0) { top = w; for (int q = 3; q > pp && was == 0; q--) if (planes[q * 65536 + yy * 256 + sx] != 0) was = 1; } }
                            if (was != 0 && (top >> 11 & 31) > 18 && (top >> 6 & 31) > 18) { lit++; x0 = Math.Min(x0, xx); x1 = Math.Max(x1, xx); y0 = Math.Min(y0, yy); y1 = Math.Max(y1, yy); } }
                        if (lit < 4) continue; string ky = x0 / 16 + "," + y0 / 16 + "," + x1 / 16 + "," + y1 / 16; if (!unKeys.Add(ky) || unN > 7) continue;
                        unN++; Console.WriteLine("  shows " + lit + " at " + x0 + "," + y0 + " to " + x1 + "," + y1 + " frame " + frameNo); if (c.Length > 3) Pic(c[3] + unN + ".png"); }
                }
                Console.WriteLine("  peep: " + unLook + " full pages looked at, kinds " + unKeys.Count); break; }
            case "psum": {   // psum n [buttons]: a checksum of every picture, to compare two versions of the renderer
                ulong ps = 14695981039346656037; int[] bt = { 0, 0x0400, 0, 0x0100, 0x0800, 0, 0x0200, 0x0080, 0, 0x8000 };
                for (n = 0; n < int.Parse(c[1]); n++) { skipVideo = 0; if (!Frame(c.Length > 2 && n % 40 < 24 ? bt[n / 40 % 10] : 0)) return false; for (int p = 0; p < 4; p++) for (i = p * 65536; i < p * 65536 + 256 * 256; i++) ps = (ps ^ planes[i]) * 1099511628211; for (i = 0; i < 224; i++) ps = (ps ^ bright[i]) * 1099511628211; if (n % 40 == 39) Console.WriteLine("psum {0} {1:x}", n, ps); } break; }
            case "own": memSide[31] = (u8)Hex(c[1]); break;   // the Special items found
            case "wild": optWild = Hex(c[1]); break;
            case "art": { byte[] d = System.IO.File.ReadAllBytes(c[1]); bool skip = !twoGame; for (i = 4; ; ) { int to = BitConverter.ToInt32(d, i); if (to < 0) { if (!skip) break; skip = false; i += 8; continue; } n = BitConverter.ToInt32(d, i + 4); if (!skip) System.Array.Copy(d, i + 8, rom, to, n); i += 8 + n; } wildArt = 1; break; }
            case "if": optIf = Hex(c[1]); break;
            case "gba": { if (c.Length > 2) optIf = 1; else optGba = 1; byte[] d = System.IO.File.ReadAllBytes(c[1]); bool skip = !twoGame; for (i = 4; ; ) { int to = BitConverter.ToInt32(d, i); if (to < 0) { if (!skip || i + 8 > d.Length) break; skip = false; i += 8; continue; } n = BitConverter.ToInt32(d, i + 4); if (!skip) System.Array.Copy(d, i + 8, rom, to, n); i += 8 + n; } break; }
            case "skills": if (c.Length > 1) optSkill = Hex(c[1]); { var sb = new System.Text.StringBuilder("skills: ask " + skillAsk + " for " + skillNew.ToString("X")); for (i = 0; i < skillCount; i++) sb.Append(string.Format(" {0}{1}:{2}({3},{4})", skillOn[i] != 0 ? "*" : "", skillFrom[i], SkillName(skillPool[i]), skillPool[i].ToString("X"), skillCost(skillPool[i]))); Console.WriteLine(sb); } break;
            case "labels": labWatch = true; break;
            // mem: the conversations kept so far
            case "vision": { string vs = ""; for (i = 0; visKey(i) >= 0; i++) if ((memSide[24 + i / 8] >> i % 8 & 1) != 0) vs += " " + (i + 1); Console.WriteLine("vision items:" + vs + ", new " + visNew.ToString("X") + "/" + visNewB.ToString("X")); break; }
            case "mem": Console.WriteLine("mem " + memUsed + " bytes"); for (i = 0; sideKey(i) >= 0; i++) if (memSide[i] != 0) Console.WriteLine("side " + i + (sideDone(i) != 0 ? " done" : " open")); for (int mp = 0; mp < memUsed; mp += memW(mp)) { var sb = new System.Text.StringBuilder(); for (i = 5; i < memW(mp); i++) { int q = mem[mp + i]; sb.Append(q == 10 ? "/" : q == 12 ? " || " : q == 1 ? "> " : ((char)q).ToString()); } Console.WriteLine("[{0:X4} at {1:X2}] {2}", memW(mp + 2), mem[mp + 4], sb); } break;
            case "cancel": if (skillAsk == 1) skillAsk = 4; Console.WriteLine("cancel " + skillAsk); break;
            case "pick": if (skillAsk == 1) { for (i = 0; i < 24; i++) skillOn[i] = 0; for (i = 1; i < c.Length; i++) skillOn[int.Parse(c[i])] = 1; skillDone(); } Console.WriteLine("pick " + skillAsk); break;
            case "skillnames": for (i = 0; i < Hex(c[1]); i++) Console.Write(i.ToString("X") + "=" + SkillName(i) + " "); Console.WriteLine(); break;
            case "names": for (i = 0; i < Hex(c[1]); i++) Console.Write(i.ToString("X") + "=" + Name(i) + " "); Console.WriteLine(); break;
            case "reg": bookSet(64, Hex(c[1])); break;
            case "races": for (int r = 0, last = -1; r < 60 && raceFirst(r) < 255; r++) { var sb = new System.Text.StringBuilder(); for (int p = raceName(r); rom[p] != 0xFF; p++) sb.Append(rom[p] > 36 && rom[p] < 63 ? (char)(60 + rom[p]) : rom[p] > 10 && rom[p] < 37 ? (char)(54 + rom[p]) : '?'); Console.Write(r + " " + sb + " " + raceFirst(r).ToString("X") + "; "); last = r; } Console.WriteLine(); break;
            case "export": ExportTo(c[1]); break;
            // path n: the blocks of the last n steps, in order, without the interrupt and sound code
            case "path": { var sb = new System.Text.StringBuilder("path"); for (i = int.Parse(c[1]); i > 0; i--) { int p = lastPC[(lastN - i) & 262143]; sb.Append(" ").Append(p.ToString("X6")); } Console.WriteLine(sb); foreach (int y in new int[]{ 100, 116, 117, 119, 122, 125, 130, 134, 138, 145 }) Console.Write(" {0}:{1:X} {2:X} {3:X} {4:X}/{5:X},{6:X},{7:X}", y, planes[y * 256 + 20], planes[65536 + y * 256 + 20], planes[131072 + y * 256 + 20], planes[196608 + y * 256 + 20], lineState[y * 16], lineState[y * 16 + 2], lineState[y * 16 + 3]); Console.WriteLine(); break; }
            case "newhits": Console.WriteLine("frame {0}: {1} new blocks", frameNo, newCount); newCount = 0; break;
            // dark: says whether the dungeon view (upper window) is black
            case "dark": { int sv = skipVideo, lit = 0; skipVideo = 0; Frame(0); Frame(0); skipVideo = sv; for (int y = 16; y < 108; y++) for (int x = 90; x < 230; x++) { int q = 0; for (int p = 0; p < 4; p++) { int z = planes[p * 262144 + y * 256 + x]; if (z != 0) q = z; } if (q > 1 && bright[y] > 0) lit++; } Console.WriteLine(lit < 1300 ? "DARK " + lit : "lit"); break; }
            // save slot: calls the game's own save routine at the next step. sramout file: writes the cartridge RAM.
            case "reload": memSaved(Hex(c[1]), 0); break;   // the memories of a slot, as loading it does
            case "late": if (c.Length > 1) { memSaved(1, 1); memClear(); Console.WriteLine("cleared {0}", mem[16321]); memSaved(1, 0); } Console.Write("late:"); for (i = 16320; mem[i + 1] != 0; i += 2) Console.Write(" {0:X2}x{1}", mem[i], mem[i + 1]); Console.WriteLine(" maybe {0:X2}", mem[16382]); break;
            case "save": saveSlot = Hex(c[1]); for (i = 0; i < 40; i++) if (!Frame(i < 4 ? 0x0200 : 0)) return false; break;
            case "srampoke": for (i = 2; i < c.Length; i++) sram[Hex(c[1]) + i - 2] = (u8)Hex(c[i]); break;
            case "sramout": System.IO.File.WriteAllBytes(c[1], sram); break;
            case "modes": { var sb = new System.Text.StringBuilder("modes"); for (i = 0; i < 256; i++) if (modeSeen[i]) sb.Append(" ").Append(i.ToString("X2")); Console.WriteLine(sb); foreach (int y in new int[]{ 100, 116, 117, 119, 122, 125, 130, 134, 138, 145 }) Console.Write(" {0}:{1:X} {2:X} {3:X} {4:X}/{5:X},{6:X},{7:X}", y, planes[y * 256 + 20], planes[65536 + y * 256 + 20], planes[131072 + y * 256 + 20], planes[196608 + y * 256 + 20], lineState[y * 16], lineState[y * 16 + 2], lineState[y * 16 + 3]); Console.WriteLine(); break; }
            // roam seed n: walks about, backs out of prompts, and plays randomly through the battles it meets
            case "roam": { seed = int.Parse(c[1]); mkEnd = 0; int rb = 0, ru = 0; battles = 0; steps = 0; inBattle = false;
                for (n = int.Parse(c[2]); n > 0; n--) { int b; if (inBattle) b = Monkey(); else { if (ru-- <= 0) { int k = Rnd(100); rb = k < 60 ? 0x0800 : k < 72 ? 0x0100 : k < 84 ? 0x0200 : 0x8000; ru = 14; } b = ru > 5 ? rb : 0; } if (!Frame(b)) return false; }
                Console.WriteLine("roam steps {0} battles {1} pos {2:X2}{3:X2} area {4:X2}", steps, battles, wram[twoGame ? 0x419 : 0x70D], wram[twoGame ? 0x418 : 0x70C], wram[twoGame ? 0x304 : 0x710]); break; }
            // wwatch lo hi: prints every change to that memory and the code that made it. wwatch 0 0 stops. mark / changes lo hi: what differs since the mark
            case "wwatch": wwLo = Hex(c[1]); wwHi = Hex(c[2]); wram.CopyTo(wwOld, 0); break;
            case "mark": marked = (byte[])wram.Clone(); break;
            case "changes": for (i = Hex(c[1]); i < Hex(c[2]); i += 2) { int m0 = marked[i] | marked[i + 1] << 8, m1 = wram[i] | wram[i + 1] << 8; if (m0 != m1) Console.Write("{0:X4}:{1:X}>{2:X} ", i, m0, m1); } Console.WriteLine(); break;
            case "sum": Console.WriteLine("sum {0} {1:x} {2:x} {3:x} {4:x}", frameNo, H(wram), H(vram), H(sram), H(aram)); break;
            // call addr a: game 2 only, calls a routine with A set, from the dungeon idle loop
            case "call": callTo = Hex(c[1]); callA = Hex(c[2]); for (i = 0; i < 6; i++) if (!Frame(0)) return false; break;
            case "include": foreach (string s in System.IO.File.ReadAllLines(c[1])) if (!Exec(s)) return false; break;
            case "say": Console.WriteLine(line.Substring(4)); break;
            default: Console.WriteLine("unknown " + c[0]); return false;
        }
        return true;
    }
    static void Main(string[] a) { var mainOne = System.Threading.Thread.CurrentThread; var dog = new System.Threading.Thread(delegate() { int was = -1, same = 0; while (true) { System.Threading.Thread.Sleep(1000); if (frameNo != was) { was = frameNo; same = 0; } else if (++same == 8) { Console.WriteLine("SPINS in one frame " + frameNo + " PC " + PC.ToString("X6") + " S " + S.ToString("X4")); 
#pragma warning disable 618
 mainOne.Suspend(); var how = new System.Diagnostics.StackTrace(mainOne, false); mainOne.Resume(); 
#pragma warning restore 618
 var sb = how.ToString().Split((char)10); for (int q = 0; q < sb.Length && q < 14; q++) Console.WriteLine("   " + sb[q].Trim()); } } }); dog.IsBackground = true; dog.Start();
        Open(a[0], "0", a[1] + ".log"); quiet = true; Fields(); LoadLeaders(a[2]);
        bool dead = false; foreach (string s in System.IO.File.ReadAllLines(a[1])) { if (dead && !s.StartsWith("back") && !s.StartsWith("cover") && !s.StartsWith("peek")) continue; if (s.StartsWith("back")) { dead = false; miss = 0; sBad = 0; } if (!Exec(s)) dead = true; }   // after a stop, goes on with the next saved state
        if (lineTest != 0) Console.WriteLine("skipped lines drawn again {0}, different {1}", lineTests, lineBad);
        log.Close();
    }
