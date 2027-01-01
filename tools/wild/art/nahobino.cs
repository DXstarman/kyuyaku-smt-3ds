// The mural of the Nahobino (SMT V): his close-up on the stone of SMT II's own man in the wall. Official art was only looked at.
using System; using System.Collections.Generic; using System.Drawing;
static partial class Draw {
    static Art Nahobino() {
        const int W = 128, H = 100; Art stone = Art.Load(V2 + "pB3.png"), a = new Art(W, H); Random r = new Random(5);
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int sx = x % 64; if (sx > 31) sx = 63 - sx; int e = sx % 4, c = stone[e, 2 + (y + x / 8 * 13) % 70]; if (c < 0) c = 0x83A4A4; a[x, y] = Art.Snap((c >> 16) * .62, (c >> 8 & 255) * .62, (c & 255) * .6); }
        Pic p = new Pic("n", W, H, "05050C 1C1C2C 383848 0C1450 1C2C8C 2C4CC4 5080F0 94C0FF E8F4FF E4E4E4 8C8C9C A08040"); p.Space(.3f, 66 - 258 * .3f, 1);
        p.Ring("A08040", 7, 258, 62, 104, 104); for (int i = 0; i < 24; i++) { double t = i * Math.PI / 12; p.Line("A08040", 5, Pt(258 + 114 * (float)Math.Cos(t), 62 + 114 * (float)Math.Sin(t)) + Pt(258 + (i % 2 == 0 ? 138 : 126) * (float)Math.Cos(t), 62 + (i % 2 == 0 ? 138 : 126) * (float)Math.Sin(t))); }
        // the long hair behind him, ending in curls
        string[] back = { "214,50 196,120 176,200 164,270 178,345", "206,60 184,150 146,226 130,290 100,318", "302,50 322,120 346,200 352,270 340,345", "310,60 338,140 384,206 412,262 456,276", "314,70 350,160 400,250 418,310 452,322", "300,90 330,190 372,276 384,345" };
        foreach (string s in back) p.Taper("0C1450", 50, 8, s); foreach (string s in back) p.Taper("1C2C8C", 34, 5, s); foreach (string s in back) p.Taper("2C4CC4", 15, 4, s);
        p.Line("5080F0", 5, "204,70 184,150 152,222"); p.Line("5080F0", 5, "314,70 340,142 384,212 414,258"); p.Line("5080F0", 4, "346,164 396,252 414,300");
        p.Line("1C2C8C", 9, "440,276 456,268 454,254 444,256"); p.Line("1C2C8C", 9, "110,316 90,314 90,298 102,300");
        // body
        p.Poly("05050C", "192,132 326,132 326,170 312,216 304,256 322,300 330,345 188,345 196,300 214,256 208,216 190,170"); p.Poly("1C1C2C", "216,170 302,170 296,216 288,256 298,300 304,345 212,345 220,300 230,256 222,216");
        p.Line("383848", 5, "226,196 244,204 258,198 272,204 292,196"); p.Line("383848", 4, "240,236 242,280"); p.Line("383848", 4, "244,214 258,222 272,214");
        // blue trim on his right side, white on his left with the spiral
        p.Line("5080F0", 9, "214,164 228,190 230,226 218,256 226,292 262,316 300,330"); p.Line("94C0FF", 4, "214,164 228,190 230,226 219,254");
        p.Line("E4E4E4", 10, "314,158 292,184 290,208"); p.Line("E4E4E4", 7, "310,176 298,192"); p.Oval("05050C", 275, 226, 27, 27); p.Line("E4E4E4", 10, "256,238 244,262 254,286 276,312 284,345"); p.Line("8C8C9C", 4, "262,244 252,264 262,286 284,312");
        // the arm on the hip
        p.Taper("05050C", 42, 34, "336,150 366,196 392,238"); p.Taper("05050C", 34, 24, "392,238 360,272 312,296"); p.Taper("1C1C2C", 18, 14, "334,156 360,200 380,232"); p.Line("E4E4E4", 9, "346,134 352,168 384,200 402,240 372,270 336,288"); p.Line("8C8C9C", 4, "354,176 380,206 394,238");
        p.Blob("5080F0", "270,286 292,282 318,286 318,302 296,308 268,302"); p.Line("94C0FF", 5, "270,290 298,290"); p.Line("0C1450", 3, "270,297 300,299"); p.Poly("E4E4E4", "314,280 330,274 334,298 318,306");
        // the arm with the blade
        p.Taper("05050C", 42, 32, "184,150 152,190 124,212"); p.Taper("05050C", 32, 24, "124,212 108,176 106,140"); p.Taper("1C1C2C", 16, 12, "180,154 152,186 128,204"); p.Line("5080F0", 8, "172,146 146,176 130,196"); p.Line("E4E4E4", 9, "128,226 104,206 94,174 96,150"); p.Line("8C8C9C", 4, "118,206 108,176");
        p.Poly("5080F0", "90,142 122,136 128,108 114,100 88,108"); p.Poly("94C0FF", "80,104 74,44 92,4 106,44 104,104"); p.Poly("E8F4FF", "87,104 84,46 92,16 97,46 96,104"); p.Poly("5080F0", "104,104 106,44 92,4 100,46 99,104"); p.Blob("94C0FF", "88,118 96,104 118,104 122,122 110,132 92,132"); p.Line("1C2C8C", 3, "94,120 118,116");
        // collar with its two points
        p.Poly("05050C", "176,112 208,120 236,104 280,104 308,120 342,110 334,146 298,160 258,190 220,160 184,148"); p.Poly("0C1450", "184,120 212,128 238,110 278,110 304,128 334,118 328,142 294,154 258,180 224,154 190,142"); p.Poly("1C2C8C", "236,112 280,112 284,140 258,168 232,140");
        p.Line("5080F0", 8, "184,122 214,132 240,132 258,142 276,132 302,132 334,120"); p.Line("5080F0", 5, "190,144 226,156 258,182 292,156 328,142"); p.Poly("E8F4FF", "258,124 266,138 280,142 264,150 258,166 252,150 236,142 250,138");
        // neck, head
        p.Poly("05050C", "226,40 290,40 288,122 228,122"); p.Blob("0C1450", "214,70 212,34 226,8 258,-1 290,8 304,34 302,70 296,96 220,96");
        p.Blob("1C2C8C", "216,62 215,34 228,10 258,1 288,10 301,34 300,62 290,50 226,50"); p.Poly("2C4CC4", "220,44 224,22 242,8 274,8 292,22 296,44 288,52 280,49 272,54 264,49 256,54 248,49 240,54 232,49 226,54");
        p.Line("5080F0", 6, "226,30 242,22 274,22 290,30"); p.Line("94C0FF", 3.4f, "236,20 256,15 276,19"); foreach (float x in new float[] { 240, 252, 264, 277 }) p.Line("1C2C8C", 2.6f, Pt(x, 28) + Pt(x + (x - 258) * .1f, 51));
        // side locks and the metal over his ears
        p.Poly("1C2C8C", "216,48 230,52 230,84 224,108 214,112"); p.Poly("1C2C8C", "300,48 286,52 286,84 292,108 302,112"); p.Line("5080F0", 4, "221,60 220,100"); p.Line("5080F0", 4, "295,60 296,100");
        Art o = Art.Of(p.Done(false), new Rectangle(0, 0, W, H), false);
        // the face and the metal over his ears, point by point
        string[] face = { ".hbbbbnbbbbbbbnbbbbh.", ".hbbnfbbbfbbbfbnfbbh.", ".hbfffnbfffffbnfffbh.", ".hskkkkfffffffkkkksh.", ".hskwggkfffffkggwksh.", ".hsfkGGsfffffsGGkfsh.", ".hsffkksfffsfskkffsh.", ".hsfffffffsffffffsdh.", "..hsffffffsssfffsdh..", "..hsffffffffffffsdh..",
            "..hksfffmmmmmfffdkh..", "...hksffffsfffsdkh...", "...hkWsffffffsdWkh...", "....hkWsffffsdWkh....", ".....hkWWsfsWWkh.....", "......kkWWWWWkk......", "........kWWWk........", ".........kkk........." };
        string[] ear = { "kk....", "kWWk..", ".kWWk.", ".kWAWk", "..kWAk", "..kWkk", ".kWWAk", ".kWkWk", ".kWkAk", "..kWWk", "..kkAk", "....kk" };
        var ink = new Dictionary<char, int> { { 'h', 0x20206A }, { 'b', 0x2041C5 }, { 'n', 0x202083 }, { 'f', 0xE6C5A4 }, { 's', 0xC5A483 }, { 'd', 0x836262 }, { 'k', 0 }, { 'w', 0xE6E6E6 }, { 'g', 0xE6A400 }, { 'G', 0xE6E641 }, { 'm', 0x834141 }, { 'W', 0xC5C5E6 }, { 'A', 0x626283 } };
        for (int y = 0; y < face.Length; y++) { if (face[y].Length != 21) throw new Exception("face " + y); for (int x = 0; x < 21; x++) if (face[y][x] != '.') o[56 + x, 16 + y] = ink[face[y][x]]; }
        for (int y = 0; y < ear.Length; y++) for (int x = 0; x < 6; x++) if (ear[y][x] != '.') { o[51 + x, 16 + y] = ink[ear[y][x]]; o[81 - x, 16 + y] = ink[ear[y][x]]; }
        string[] curl = { "..WWWWWWW..", ".WWkkkkkWW.", "WWkkkkkkkWW", "WkkkWWWkkkW", "WkkWkkkWkkW", "WkkWkWkWkkW", "WkkWkWWkkkW", "WkkWkkkkkWW", "WWkkWWWWWW.", ".WWkkkkk...", "..WWk......" };
        for (int y = 0; y < curl.Length; y++) for (int x = 0; x < 11; x++) if (curl[y][x] != '.') o[66 + x, 63 + y] = curl[y][x] == 'W' ? 0xE4E4E4 : 0x05050C;
        foreach (int fx in new[] { 18, 21, 24 }) for (int y = 32; y < 36; y++) o[fx, y] = 0x4162C5; for (int x = 16; x < 25; x++) o[x, 36] = 0x20418A;
        // laid on the wall: a little faded, flaked off here and there
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
            int c = o[x, y]; if (c < 0) continue; bool head = (x > 48 && x < 84 && y < 36) || (x > 64 && x < 78 && y > 61 && y < 75); int h = (x * 7 + y * 13 + x * y % 11) % 41; if (!head && (h == 0 || (h < 5 && (y / 9 + x / 13) % 3 == 0))) continue;
            int b = a[x, y]; double k = head || Art.Lum(c) < 40 ? 0 : .13; a[x, y] = Art.Snap((c >> 16) * (1 - k) + (b >> 16) * k, (c >> 8 & 255) * (1 - k) + (b >> 8 & 255) * k, (c & 255) * (1 - k) + (b & 255) * k); }
        int cx = 98; for (int y = 0; y < 62; y++) { cx += r.Next(3) - 1; a[cx, y] = 0x002020; if (y % 3 == 0) a[cx + 1, y] = 0x414141; } int cy = 84; for (int x = 0; x < 40; x++) { cy += r.Next(3) - 1; if (cy > 98) cy = 98; a[x, cy] = 0x002020; }
        for (int i = 0; i < 60; i++) { int x = W - 1 - r.Next(20), y = H - 1 - r.Next(14); if (W - x + (H - y) < 18) a[x, y] = 0x202020; }
        for (int x = 0; x < W; x++) { a[x, 0] = 0x83A4A4; a[x, H - 1] = 0x202020; } for (int y = 0; y < H; y++) { a[0, y] = 0x83A4A4; a[W - 1, y] = 0x202020; } return a;
    }
}
