    // PC host: storage, trace logging, frame checksums, screenshots, sound capture and scripted input.
    // Environment: PADTEST=1 cycles buttons; INPUT=file has lines "frame hexbuttons [frames held]";
    // SHOTS=dir with EVERY=n or AT=f1,f2 saves pictures; WAV=file saves sound; SRAM=file loads and saves cartridge RAM.
    static u8[] rom1, rollText = new u8[2048], hookAt = new u8[256]; static int[] rollY = new int[128], rollFrom = new int[128], rollTo = new int[128], rollKind = new int[128];
    static int[] lastCmd = new int[64];
    static u8[] fuseKeep = new u8[8192], newDemon = new u8[96]; static int fuseSteps; static int[] skillPool = new int[24], skillFrom = new int[24], skillOn = new int[24], skillPick = new int[6];
    static int[] sceneBend = new int[256], sceneView = new int[7168], sceneInk = new int[112]; static ushort[] sceneMist = new ushort[28672];
    static u8[] mem = new u8[16384], memSlot = new u8[33280], memText = new u8[2048], memSide = new u8[32], sceneMap = new u8[4096], sceneNum = new u8[196608], sceneLine = new u8[512], book = new u8[128], bookSlot = new u8[256]; static int[] foeId = new int[4], foeMet = new int[4];
    static readonly u8[] titleText = { 0x1D,0x2C,0x2D,0x32,0, 0x17,0x29,0x2B,0x25,0x31,0x2D,0, 0x1E,0x29,0x32,0x37,0x29,0x2D, 0,0x0D,0x36,0x29,0x28,0x2D,0x38,0x37 };
    static readonly u8[] healText = { 0xFA,0x21,0x2D,0x30,0x30,0xCF,0x3D,0x33,0x39,0xF9,0x25,0x39,0x38,0x33,0x5A,0x36,0x29,0x27,0x33,0x3A,0x29,0x36,0x95,0xF8,0x1E,0xFF,0xFA,0x18,0x33,0xCF,0x33,0x32,0x29,0xCF,0x32,0x29,0x29,0x28,0x37,0xF9,0x2C,0x29,0x25,0x30,0x2D,0x32,0x2B,0x9B,0xFC,0xFF,0xFA,0x1E,0x2C,0x29,0xCF,0x34,0x25,0x36,0x38,0x3D,0xCF,0x3B,0x25,0x37,0xCF,0x2C,0x29,0x25,0x30,0x29,0x28,0x9B,0xFC,0xFF,0xFA,0x18,0x33,0x38,0xCF,0x29,0x32,0x33,0x39,0x2B,0x2C,0xCF,0x31,0x25,0x2B,0x2D,0x27,0xF9,0x38,0x33,0xCF,0x2C,0x29,0x25,0x30,0xCF,0x29,0x3A,0x29,0x36,0x3D,0x33,0x32,0x29,0x9B,0xFC,0xFF,0xFA,0x18,0x33,0xCF,0x33,0x32,0x29,0xCF,0x27,0x25,0x32,0xCF,0x27,0x25,0x37,0x38,0xF9,0x25,0xCF,0x2C,0x29,0x25,0x30,0x2D,0x32,0x2B,0xCF,0x37,0x34,0x29,0x30,0x30,0x9B,0xFC,0xFF };
    static ushort[] underRow = new ushort[256]; static u8[] tileKept = new u8[2048], rom, wram = new u8[131072], vram = new u8[65536], cgram = new u8[512], oam = new u8[544], sram = new u8[8192], aram = new u8[65536], dma = new u8[128], ppu = new u8[64], dsp = new u8[128], bright = new u8[256];
    static int[] toSpc = new int[4], toCpu = new int[4], tDiv = new int[3], tCnt = new int[3], tOut = new int[3], tPre = new int[3];
    static int[] lineFew = new int[256], hofs = new int[4], vramFine = new int[2048], ringTag = new int[6144], ringPal = new int[6144], ringAt = new int[6144], ringKey = new int[288], ringDep = new int[768], ringAny = new int[96], lineClean = new int[256], lineBack = new int[256], ringHas = new int[384], winKey = new int[15], cellKey = new int[16], cellSeen = new int[4], vofs = new int[4], m7r = new int[8], pal = new int[256], fixedCol = new int[1], spread = new int[512], subLine = new int[256], fxLine = new int[256], objLine = new int[256], lineState = new int[4096], linePlanes = new int[256], linePal = new int[256], lineStamp = new int[256], palStamp = new int[16], palHash = new int[16], lineHash = new int[4096], palKeep = new int[256], idxGood = new int[256], prioSeen = new int[4], now = new int[16], objSig = new int[256], lineObj = new int[256], pageHit = new int[8], lineDep = new int[2048], lineEpoch = new int[256], vramMask = new int[256], lineOld = new int[2304];
    static int[] hdAddr = new int[8], hdInd = new int[8], hdCount = new int[8], hdDo = new int[8], hdLive = new int[8];
    static int[] vAddr = new int[8], vPos = new int[8], vOld = new int[8], vNew = new int[8], vOlder = new int[8], vOldest = new int[8], vFrac = new int[8], vEnv = new int[8], vState = new int[8], firL = new int[8], firR = new int[8], firPos = new int[1];
    static u16[] altPix = new u16[262144], altMist = new u16[28672]; static int[] lineNew = new int[256], altState = new int[4096], altHash = new int[4096], altDep = new int[2048], altObj = new int[256], altPal = new int[256], altPlanes = new int[256], altEpoch = new int[256], altGood = new int[256], mixL = new int[64], mixR = new int[64], mixEL = new int[64], mixER = new int[64], mixN = new int[64], mixP = new int[64];
    static readonly int[] spcCyc = { 2,8,4,5,3,4,3,6,2,6,5,4,5,4,6,8, 2,8,4,5,4,5,5,6,5,5,6,5,2,2,4,6, 2,8,4,5,3,4,3,6,2,6,5,4,5,4,5,2, 2,8,4,5,4,5,5,6,5,5,6,5,2,2,3,8, 2,8,4,5,3,4,3,6,2,6,4,4,5,4,6,6, 2,8,4,5,4,5,5,6,5,5,4,5,2,2,4,3, 2,8,4,5,3,4,3,6,2,6,4,4,5,4,5,5, 2,8,4,5,4,5,5,6,5,5,5,5,2,2,3,6, 2,8,4,5,3,4,3,6,2,6,5,4,5,2,4,5, 2,8,4,5,4,5,5,6,5,5,5,5,2,2,12,5, 3,8,4,5,3,4,3,6,2,6,4,4,5,2,4,4, 2,8,4,5,4,5,5,6,5,5,5,5,2,2,3,4, 3,8,4,5,4,5,4,7,2,5,6,4,5,2,4,9, 2,8,4,5,5,6,6,7,4,5,5,5,2,2,6,3, 2,8,4,5,3,4,3,6,2,4,5,3,4,3,4,3, 2,8,4,5,4,5,5,6,3,4,5,4,2,2,4,3 };
    static readonly int[] gauss = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 6, 7, 7, 7, 8, 8, 8, 9, 9, 9, 10, 10, 10, 11, 11, 11, 12, 12, 13, 13, 14, 14, 15, 15, 15, 16, 16, 17, 17, 18, 19, 19, 20, 20, 21, 21, 22, 23, 23, 24, 24, 25, 26, 27, 27, 28, 29, 29, 30, 31, 32, 32, 33, 34, 35, 36, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 58, 59, 60, 61, 62, 64, 65, 66, 67, 69, 70, 71, 73, 74, 76, 77, 78, 80, 81, 83, 84, 86, 87, 89, 90, 92, 94, 95, 97, 99, 100, 102, 104, 106, 107, 109, 111, 113, 115, 117, 118, 120, 122, 124, 126, 128, 130, 132, 134, 137, 139, 141, 143, 145, 147, 150, 152, 154, 156, 159, 161, 163, 166, 168, 171, 173, 175, 178, 180, 183, 186, 188, 191, 193, 196, 199, 201, 204, 207, 210, 212, 215, 218, 221, 224, 227, 230, 233, 236, 239, 242, 245, 248, 251, 254, 257, 260, 263, 267, 270, 273, 276, 280, 283, 286, 290, 293, 297, 300, 304, 307, 311, 314, 318, 321, 325, 328, 332, 336, 339, 343, 347, 351, 354, 358, 362, 366, 370, 374, 378, 381, 385, 389, 393, 397, 401, 405, 410, 414, 418, 422, 426, 430, 434, 439, 443, 447, 451, 456, 460, 464, 469, 473, 477, 482, 486, 491, 495, 499, 504, 508, 513, 517, 522, 527, 531, 536, 540, 545, 550, 554, 559, 563, 568, 573, 577, 582, 587, 592, 596, 601, 606, 611, 615, 620, 625, 630, 635, 640, 644, 649, 654, 659, 664, 669, 674, 678, 683, 688, 693, 698, 703, 708, 713, 718, 723, 728, 732, 737, 742, 747, 752, 757, 762, 767, 772, 777, 782, 787, 792, 797, 802, 806, 811, 816, 821, 826, 831, 836, 841, 846, 851, 855, 860, 865, 870, 875, 880, 884, 889, 894, 899, 904, 908, 913, 918, 923, 927, 932, 937, 941, 946, 951, 955, 960, 965, 969, 974, 978, 983, 988, 992, 997, 1001, 1005, 1010, 1014, 1019, 1023, 1027, 1032, 1036, 1040, 1045, 1049, 1053, 1057, 1061, 1066, 1070, 1074, 1078, 1082, 1086, 1090, 1094, 1098, 1102, 1106, 1109, 1113, 1117, 1121, 1125, 1128, 1132, 1136, 1139, 1143, 1146, 1150, 1153, 1157, 1160, 1164, 1167, 1170, 1174, 1177, 1180, 1183, 1186, 1190, 1193, 1196, 1199, 1202, 1205, 1207, 1210, 1213, 1216, 1219, 1221, 1224, 1227, 1229, 1232, 1234, 1237, 1239, 1241, 1244, 1246, 1248, 1251, 1253, 1255, 1257, 1259, 1261, 1263, 1265, 1267, 1269, 1270, 1272, 1274, 1275, 1277, 1279, 1280, 1282, 1283, 1284, 1286, 1287, 1288, 1290, 1291, 1292, 1293, 1294, 1295, 1296, 1297, 1297, 1298, 1299, 1300, 1300, 1301, 1302, 1302, 1303, 1303, 1303, 1304, 1304, 1304, 1304, 1304, 1305, 1305 };
    static readonly int[] rates = { 1, 2048, 1536, 1280, 1024, 768, 640, 512, 384, 320, 256, 192, 160, 128, 96, 80, 64, 48, 40, 32, 24, 20, 16, 12, 10, 8, 6, 5, 4, 3, 2, 1 };
    static u16[] planes = new u16[4 * 65536], recol = new u16[256]; static u8[] lineIdx = new u8[262144]; static short[] sound = new short[8192];
    static bool keepPad;   // lab: the buttons stay as given
    static int tCtl, pad, limit, wavTail;
    static ulong trace = 14695981039346656037UL; static long blocks, from = -1, to = -1; static System.IO.StreamWriter log;
    static System.Collections.Generic.HashSet<int> leaders = new System.Collections.Generic.HashSet<int>(), at = new System.Collections.Generic.HashSet<int>();
    static System.Collections.Generic.SortedDictionary<int, int[]> input = new System.Collections.Generic.SortedDictionary<int, int[]>();
    static System.IO.MemoryStream wav; static int every, held, heldUntil; static string shots;
    static int seed, mkBtn, mkEnd;
    // PADLOG=file writes the random player's buttons as a script for the 3DS test mode.
    static int lastPad; static System.IO.StreamWriter padLog = Environment.GetEnvironmentVariable("PADLOG") == null ? null : new System.IO.StreamWriter(Environment.GetEnvironmentVariable("PADLOG"));
    // MONKEY=n: seeded random player. Mostly confirms and walks, sometimes cancels or opens menus.
    static int Rnd(int n) { seed = (int)((seed * 1103515245L + 12345) & 0x7FFFFFFF); return (seed >> 8) % n; }
    static bool walk = Env("WALK") == "1";
    static int Walk() {
        if (frameNo >= mkEnd + 6) {
            int k = Rnd(100); mkBtn = k < 50 ? 0x0800 : k < 64 ? 0x0100 : k < 78 ? 0x0200 : k < 92 ? 0x0080 : k < 95 ? 0x0400 : 0x8000;
            mkEnd = frameNo + (k < 50 ? 10 + Rnd(50) : 5);
        }
        int b = frameNo < mkEnd ? mkBtn : 0; if (padLog != null && b != lastPad) { padLog.WriteLine(frameNo + " " + b.ToString("X4") + " 99999"); padLog.Flush(); } lastPad = b; return b;
    }
    static int Monkey() {
        if (frameNo >= mkEnd + 4) {
            int k = Rnd(100); int[] dir = { 0x0800, 0x0800, 0x0800, 0x0400, 0x0200, 0x0100 };
            mkBtn = k < 45 ? 0x0080 : k < 85 ? dir[Rnd(6)] : k < 91 ? 0x8000 : k < 96 ? 0x1000 : k < 98 ? 0x0040 : 0x4000; mkEnd = frameNo + (k >= 45 && k < 85 ? 4 + Rnd(20) : 4);
        }
        int b = frameNo < mkEnd ? mkBtn : 0; if (padLog != null && b != lastPad) { padLog.WriteLine(frameNo + " " + b.ToString("X4") + " 99999"); padLog.Flush(); } lastPad = b; return b;
    }
    static bool quiet;   // the lab tool turns the per-frame checksums off
    static bool drawAll = Environment.GetEnvironmentVariable("DRAWALL") != null;   // draw every frame, not only the saved ones
    // PICS=file draws every frame and writes a checksum of every picture and how many lines had to be drawn for it.
    static System.IO.StreamWriter pics = Environment.GetEnvironmentVariable("PICS") == null ? null : new System.IO.StreamWriter(Environment.GetEnvironmentVariable("PICS")); static int linesDrawn;
    static ulong PicSum() { ulong h = 14695981039346656037; for (int p = 0; p < 4; p++) for (int i = p * 65536; i < p * 65536 + 224 * 256; i++) h = (h ^ planes[i]) * 1099511628211; for (int y = 0; y < 224; y++) h = (h ^ bright[y]) * 1099511628211; return h; }
    static void clearPlanes(int y, int but) { linesDrawn++; for (int p = 0; p < 4; p++) if ((but >> p & 1) == 0) Array.Clear(planes, p * 65536 + y * 256, 256); }
    static void vramBlock(int to, int kind, int from, int n) { u8[] s = kind != 0 ? rom : wram; for (int e = to + n; to < e; ) { int k = Math.Min(32 - (to & 31), e - to), i = 0; while (i < k && vram[to + i] == s[from + i]) i++; if (i < k) { Array.Copy(s, from, vram, to, k); vramSaw(to); } to += k; from += k; } }
    static void cellIdx(int to, int px, int pb) { for (int i = 0; i < 8; i++) { int k = px >> (28 - i * 4) & 15; if (k != 0) lineIdx[to + i] = (u8)(pb + k); } }
    static void idxClear(int y, int p) { for (int i = 0; i < 4; i++) { Array.Clear(lineIdx, i * 65536 + y * 256, 256); if (y < 32) Array.Clear(lineIdx, i * 65536 + (224 + y) * 256, 256); } for (int i = 0; i < 256; i++) lineIdx[p + i] = 16; }
    static void rowRecol(int at) { for (int i = 0; i < 256; i++) planes[at + i] = recol[lineIdx[at + i]]; }
    static int tileRow(int to, int px, int pb) { int c = 0; for (int i = 0; i < 8; i++) { int k = px >> (28 - i * 4) & 15; if (k != 0) { ringPix[to + i] = (u16)pal[pb + k]; c++; } else ringPix[to + i] = 0; } return c == 0 ? 0 : c == 8 ? 2 : 1; }
    static void cellBlend(int to, int from, int x) { for (int j = 0; j < 8; j++) { int c = ringPix[from + j], s = subLine[x + j]; if (c != 0) planes[to + j] = (u16)(s == 0 ? c : (c & s) + (((c ^ s) & 0xF7BC) >> 1) | 1); } }
    static void rowCopy(int to, int from) { Array.Copy(planes, from, planes, to, 256); }
    static ushort[] ringPix = new ushort[393216]; static byte[] ringFull = new byte[6144], ringRow = new byte[49152];
    static void rowFill(int to, int c) { for (int i = 0; i < 256; i++) planes[to + i] = (ushort)c; }
    static void cellCopy(int to, int from, int n) { Array.Copy(ringPix, from, planes, to, n); }
    static void cellOver(int to, int from) { for (int i = 0; i < 8; i++) if (ringPix[from + i] != 0) planes[to + i] = ringPix[from + i]; }
    static void rowFlip(u16[] a, int i, u16[] b, int j, int load, int keep) { var t = new u16[256]; Array.Copy(a, i, t, 0, 256); if (load != 0) Array.Copy(b, j, a, i, 256); if (keep != 0) Array.Copy(t, 0, b, j, 256); }
    static void rowsFlip(int y, int rows, int load, int keep, int mist) {
        int used = altPlanes[y] | linePlanes[y];
        for (int r = 0; r < rows; r++) for (int p = 0; p < 4; p++) if (r != 0 || (used >> p & 1) != 0) { int at = p * 65536 + (y + r * 224) * 256; rowFlip(planes, at, altPix, at, load, keep); }
        if (mist != 0) rowFlip(sceneMist, (y - 7) * 256, altMist, (y - 7) * 256, load, keep);
    }
    static string Env(string n) { return Environment.GetEnvironmentVariable(n); }
    static System.IO.StreamWriter checks = Env("CHECKS") == null ? null : new System.IO.StreamWriter(Env("CHECKS"));   // same checksums as the 3DS test mode
    static bool script = Env("PADTEST") == "1";
    static readonly int[] buttons = { 0x1000, 0x0080, 0x0080, 0x0400, 0x0080, 0x0800, 0x0080, 0x0100 };   // Start, A, A, Down, A, Up, A, Right
    static ulong H(u8[] d) { ulong h = 14695981039346656037UL; foreach (u8 b in d) h = (h ^ b) * 1099511628211UL; return h; }
    static void Open(string r, string n, string l) {
        rom = System.IO.File.ReadAllBytes(r); romSize = rom.Length; System.Array.Resize(ref rom, romSize + 0x30000); limit = int.Parse(n); log = new System.IO.StreamWriter(l); gameFacts();
        shots = Env("SHOTS"); if (shots != null) System.IO.Directory.CreateDirectory(shots); int.TryParse(Env("EVERY"), out every);
        if (Env("AT") != null) foreach (string s in Env("AT").Split(',')) at.Add(int.Parse(s));
        if (Env("WAV") != null) wav = new System.IO.MemoryStream();
        if (Env("SRAM") != null && System.IO.File.Exists(Env("SRAM"))) System.IO.File.ReadAllBytes(Env("SRAM")).CopyTo(sram, 0);
        if (Env("INPUT") != null) foreach (string s in System.IO.File.ReadAllLines(Env("INPUT"))) { string[] t = s.Split('#')[0].Split(new char[]{' '}, StringSplitOptions.RemoveEmptyEntries); if (t.Length > 1) input[int.Parse(t[0])] = new int[] { Convert.ToInt32(t[1], 16), t.Length > 2 ? int.Parse(t[2]) : 4 }; }
        if (Env("MONKEY") != null) seed = int.Parse(Env("MONKEY"));
        storyOn = Env("STORY") == "0" ? 0 : 1; bridge = Env("BRIDGE") == "1" ? 1 : 0; if (Env("ROM1") != null) rom1 = System.IO.File.ReadAllBytes(Env("ROM1")); storyInit(); if (Env("OPT") != null) { string[] o = Env("OPT").Split(','); optEnc = int.Parse(o[0]); optExp = int.Parse(o[1]); optMoney = int.Parse(o[2]); optMag = int.Parse(o[3]); }   // OPT=enc,exp,money,mag: difficulty. STORY=0: unchanged games. ROM1=file: game 1, for the credits. BRIDGE=1: game 2 as after an ending
        if (Env("SCENE") != null) sceneOpt = int.Parse(Env("SCENE")); if (Env("SPLIT") != null) splitOpt = int.Parse(Env("SPLIT")); lineTest = Env("LINETEST") == null ? 0 : 1;
        skipVideo = shots == null && pics == null ? 1 : 0; videoInit(); coreReset();
    }
    static void LoadLeaders(string f) { foreach (string s in System.IO.File.ReadAllLines(f)) leaders.Add(Convert.ToInt32(s, 16)); }
    static bool Want(int f) { return shots != null && (every > 0 && f % every == 0 || at.Contains(f)); }
    static void frameHook() {
        if (Want(frameNo)) Shot();
        if (pics != null) skipVideo = 0; else if (shots != null) skipVideo = drawAll || Want(frameNo + 1) ? 0 : 1;
        int[] ev; if (input.TryGetValue(frameNo, out ev)) { held = ev[0]; heldUntil = frameNo + ev[1]; }
        if (!keepPad) pad = walk && frameNo > 2700 ? Walk() : seed != 0 && !walk ? Monkey() : input.Count > 0 ? (frameNo < heldUntil ? held : 0) : script && frameNo % 40 < 6 ? buttons[frameNo / 40 % buttons.Length] : 0;
        while (wavTail != outHead) { for (int c = 0; c < 2; c++) if (wav != null) { short s = sound[wavTail * 2 + c]; wav.WriteByte((u8)s); wav.WriteByte((u8)(s >> 8)); } wavTail = wavTail + 1 & 4095; }
        if (checks != null && frameNo % 100 == 0) { checks.WriteLine("F{0} w{1:x} v{2:x}", frameNo, H(wram), H(vram)); checks.Flush(); }
        if (pics != null) { pics.WriteLine("{0} {1:x} {2}", frameNo, PicSum(), linesDrawn); linesDrawn = 0; pics.Flush(); }
        if (!quiet) log.WriteLine("F{0} T{1} w{2:x} v{3:x} c{4:x} o{5:x} p{6:x} a{7:x} s{8:x}", frameNo, lastT, H(wram), H(vram), H(cgram), H(oam), H(ppu), H(aram), H(sram));
    }
    static int shotPlanes = 15;
    static void Shot() {   // 512 pixels wide if any line is
        int k = 1; for (int y = 0; y < 224; y++) if (bright[y] > 15) k = 2;
        var b = new System.Drawing.Bitmap(256 * k, 224);
        for (int y = 0; y < 224; y++) for (int x = 0; x < 256 * k; x++) {
            int c = 0; if (bright[y] > 15) c = planes[(x >> 8) * 65536 + y * 256 + (x & 255)]; else for (int p = 0; p < 4; p++) { int q = (shotPlanes >> p & 1) == 0 ? 0 : planes[p * 65536 + y * 256 + x / k]; if (q != 0) c = q; }
            int l = bright[y] & 15; b.SetPixel(x, y, System.Drawing.Color.FromArgb((c >> 11 & 31) * l * 255 / 465, (c >> 6 & 31) * l * 255 / 465, (c >> 1 & 31) * l * 255 / 465));
        }
        b.Save(shots + "/f" + frameNo.ToString("D6") + ".png");
    }
    static void note() {
        int[] s = { PC, A, X, Y, S, D, DB, getP(), E, T };
        foreach (int v in s) trace = (trace ^ (uint)v) * 1099511628211UL;
        if (blocks >= from && blocks < to) log.WriteLine("B{0} PC{1:X6} A{2:X4} X{3:X4} Y{4:X4} S{5:X4} D{6:X4} DB{7:X2} P{8:X2} T{10}", blocks, s[0], s[1], s[2], s[3], s[4], s[5], s[6], s[7], s[8], s[9]);
        if (blocks++ % 5000 == 0) log.WriteLine("#{0} PC{1:X6} T{2} {3:x}", blocks - 1, PC, T, trace);
    }
    static void Finish(string why) {
        if (lineTest != 0) Console.WriteLine("skipped lines drawn again {0}, different {1}", lineTests, lineBad);
        log.WriteLine("END {0} PC{1:X6} mx{2} T{3} frames{4} blocks{5} trace{6:x} spc{7}@{8:X4} bad{9:X} miss{10}", why, PC, MX, T, frameNo, blocks, trace, sRun, sPC, sBad, miss); log.Close();
        if (Env("SRAM") != null) System.IO.File.WriteAllBytes(Env("SRAM"), sram);
        if (wav != null) { var w = new System.IO.BinaryWriter(System.IO.File.Create(Env("WAV"))); int n = (int)wav.Length; w.Write(0x46464952); w.Write(n + 36); w.Write(0x45564157); w.Write(0x20746D66); w.Write(16); w.Write((short)1); w.Write((short)2); w.Write(32000); w.Write(128000); w.Write((short)4); w.Write((short)16); w.Write(0x61746164); w.Write(n); w.Write(wav.ToArray()); w.Close(); }
    }
