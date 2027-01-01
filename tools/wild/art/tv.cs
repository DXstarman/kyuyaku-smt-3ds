// The two TVs of SMT I's broadcasts: a set on its cabinet for the hero's home, a screen on the wall for the Kichijoji mall.
// Each with four pictures, to go with what is being said: weather, talk show, news, an advert.
using System; using System.Drawing;
static partial class Draw {
    static readonly string[] shows = { "14286C 2C50A0 5C88D0 2C7844 58A860 A8B0C0 E8ECF4 F0D050", "301848 583078 8C4C98 C08048 E8B880 202028 F0E8D8 D8B030", "102050 20407C 4878B8 B01820 F0F0F0 E8B880 382820 505868", "904818 D88028 F8C858 F8F0D0 405060 7C90A4 202830 B02820" };
    static readonly string[] font = { "10001 11001 11101 10111 10011 10001 10001", "11111 10000 10000 11110 10000 10000 11111", "10001 10001 10001 10101 10101 11011 10001", "01111 10000 10000 01110 00001 00001 11110" };   // N E W S
    static void Word(Pic p, string c, float x, float y, float s) { for (int l = 0; l < 4; l++) { string[] r = font[l].Split(' '); for (int j = 0; j < 7; j++) for (int i = 0; i < 5; i++) if (r[j][i] == '1') p.Box(c, x + (l * 6 + i) * s, y + j * s, s, s); } }
    static void Shown(Pic p, int k, int x, int y, int w, int h) {
        string[] c = shows[k].Split(' '); Func<float, float> X = v => x + v * w, Y = v => y + v * h; p.g.SetClip(new RectangleF(x, y, w, h)); float u = h / 30f;
        if (k == 0) { p.Box(c[0], x, y, w, h); p.Box(c[1], x, Y(.5f), w, h);   // a map with fog rolling over it
            p.Blob(c[3], Pt(X(.16f), Y(.84f)) + Pt(X(.3f), Y(.62f)) + Pt(X(.48f), Y(.58f)) + Pt(X(.6f), Y(.36f)) + Pt(X(.66f), Y(.1f)) + Pt(X(.8f), Y(.12f)) + Pt(X(.76f), Y(.4f)) + Pt(X(.62f), Y(.7f)) + Pt(X(.42f), Y(.78f)) + Pt(X(.24f), Y(.96f)));
            p.Blob(c[4], Pt(X(.34f), Y(.64f)) + Pt(X(.5f), Y(.61f)) + Pt(X(.64f), Y(.4f)) + Pt(X(.69f), Y(.18f)) + Pt(X(.75f), Y(.2f)) + Pt(X(.7f), Y(.42f)) + Pt(X(.58f), Y(.64f)));
            foreach (float a in new[] { .3f, .44f, .58f }) { p.Line(c[5], 2.2f * u, Pt(X(a), Y(a + .02f)) + Pt(X(a + .36f), Y(a + .02f))); p.Line(c[6], 1.1f * u, Pt(X(a + .03f), Y(a)) + Pt(X(a + .28f), Y(a))); }
            p.Oval(c[7], X(.17f), Y(.24f), 3.4f * u, 3.4f * u); p.Oval(c[5], X(.23f), Y(.34f), 4.4f * u, 2.4f * u); p.Oval(c[6], X(.2f), Y(.31f), 3 * u, 2.4f * u); p.Oval(c[6], X(.27f), Y(.32f), 2.4f * u, 1.8f * u); }
        if (k == 1) { p.Box(c[0], x, y, w, h); for (int i = 0; i < 6; i++) p.Box(c[1], X(i / 6f), y, w / 14f, h * .66f); p.Box(c[2], x, Y(.68f), w, h);   // a host and a guest, late at night
            p.Oval(c[7], X(.5f), Y(.23f), 4 * u, 4 * u); p.Oval(c[0], X(.5f) + 1.8f * u, Y(.23f) - u, 3.4f * u, 3.4f * u);
            foreach (int s in new[] { -1, 1 }) { float m = X(.5f + s * .28f); string suit = s < 0 ? c[5] : c[3], hair = s < 0 ? c[5] : c[3]; p.Blob(suit, Pt(m - 5 * u, Y(.92f)) + Pt(m - 5 * u, Y(.62f)) + Pt(m, Y(.54f)) + Pt(m + 5 * u, Y(.62f)) + Pt(m + 5 * u, Y(.92f))); p.Oval(hair, m, Y(.41f), 3.6f * u, 4.2f * u); p.Oval(c[4], m - s * .5f * u, Y(.45f), 2.7f * u, 3.4f * u); p.Poly(c[6], Pt(m - 1.4f * u, Y(.56f)) + Pt(m + 1.4f * u, Y(.56f)) + Pt(m, Y(.72f))); }
            p.Box(c[6], X(.4f), Y(.76f), w * .2f, u * 1.4f); p.Box(c[5], X(.48f), Y(.8f), w * .04f, h * .2f); }
        if (k == 2) { p.Box(c[0], x, y, w, h); for (int i = 0; i < 4; i++) p.Box(c[1], X(.04f + i * .25f), Y(.06f), w * .19f, h * .5f); p.Box(c[2], X(.04f), Y(.06f), w * .36f, h * .46f); p.Poly(c[1], Pt(X(.06f), Y(.5f)) + Pt(X(.14f), Y(.24f)) + Pt(X(.2f), Y(.38f)) + Pt(X(.28f), Y(.14f)) + Pt(X(.38f), Y(.5f)));
            float m = X(.66f); p.Blob(c[7], Pt(m - 7 * u, Y(.74f)) + Pt(m - 6 * u, Y(.54f)) + Pt(m, Y(.48f)) + Pt(m + 6 * u, Y(.54f)) + Pt(m + 7 * u, Y(.74f))); p.Oval(c[6], m, Y(.27f), 4 * u, 4.6f * u); p.Oval(c[5], m, Y(.32f), 3 * u, 3.8f * u); p.Poly(c[4], Pt(m - 2 * u, Y(.49f)) + Pt(m + 2 * u, Y(.49f)) + Pt(m, Y(.68f))); p.Line(c[3], 1.1f * u, Pt(m, Y(.52f)) + Pt(m, Y(.66f)));
            p.Box(c[3], x, Y(.68f), w, h * .32f); p.Box(c[4], x, Y(.68f), w, 1); int z = h > 36 ? 2 : 1; Word(p, c[4], x + (w - 23 * z) / 2, (int)(Y(.68f) + (h * .32f - 7 * z) / 2 + 1.4f), z); }
        if (k == 3) { p.Box(c[0], x, y, w, h); for (int i = 0; i < 12; i++) { double a = i * Math.PI / 6, b = a + .26; p.Poly(c[1], Pt(X(.5f), Y(.6f)) + Pt(X(.5f) + w * (float)Math.Cos(a), Y(.6f) + w * (float)Math.Sin(a)) + Pt(X(.5f) + w * (float)Math.Cos(b), Y(.6f) + w * (float)Math.Sin(b))); }   // a shelter under the ground, shining
            p.Oval(c[2], X(.5f), Y(.58f), 12 * u, 11 * u); p.Oval(c[4], X(.5f), Y(.72f), 10 * u, 11.4f * u); p.Oval(c[5], X(.47f), Y(.68f), 7 * u, 8.6f * u); p.Box(c[6], x, Y(.76f), w, h * .3f); p.Box(c[6], X(.5f) - 3 * u, Y(.54f), 6 * u, 8 * u); p.Box(c[3], X(.5f) - 1.8f * u, Y(.58f), 3.6f * u, 6 * u);
            p.Box(c[7], X(.08f), Y(.82f), w * .84f, h * .12f); for (int i = 0; i < 7; i++) p.Box(c[3], X(.14f + i * .105f), Y(.85f), w * .07f, h * .06f); }
        p.g.ResetClip();
    }
    static Pic Tv(int k) {   // black set, wood cabinet
        Pic p = new Pic("tv" + k, 72, 62, "101014 34343C 585864 3C2010 683C20 906038 " + shows[k]); p.Space(1, 0, 0);
        p.Line("585864", 1, "35,8 25,1"); p.Line("585864", 1, "37,8 48,1");
        p.Box("101014", 9, 7, 54, 38); p.Box("34343C", 10, 8, 52, 36); p.Box("585864", 10, 8, 52, 1); p.Box("585864", 10, 8, 1, 36); p.Box("101014", 12, 10, 42, 32); Shown(p, k, 13, 11, 40, 30);
        p.Box("101014", 56, 12, 4, 4); p.Box("585864", 57, 13, 2, 2); p.Box("101014", 56, 18, 4, 4); p.Box("585864", 57, 19, 2, 2); for (int i = 0; i < 6; i++) p.Box("101014", 56, 26 + i * 2, 4, 1);
        p.Box("3C2010", 1, 45, 70, 16); p.Box("906038", 1, 45, 70, 2); p.Box("683C20", 3, 48, 32, 10); p.Box("683C20", 37, 48, 32, 10); p.Box("906038", 3, 48, 32, 1); p.Box("906038", 37, 48, 32, 1); p.Box("101014", 31, 52, 2, 2); p.Box("101014", 39, 52, 2, 2); p.Box("101014", 3, 60, 5, 2); p.Box("101014", 64, 60, 5, 2);
        p.Done(false); return p;
    }
    static Pic Screen(int k) {   // hangs from the ceiling of the mall
        Pic p = new Pic("news" + k, 96, 60, "101014 34343C 585864 84848C " + shows[k]); p.Space(1, 0, 0);
        foreach (int x in new[] { 20, 73 }) { p.Box("34343C", x, 0, 3, 6); p.Box("84848C", x + 1, 0, 1, 6); }
        p.Box("101014", 0, 5, 96, 55); p.Box("34343C", 1, 6, 94, 53); p.Box("84848C", 1, 6, 94, 1); p.Box("585864", 1, 6, 1, 53); p.Box("101014", 4, 9, 88, 46); Shown(p, k, 5, 10, 86, 44); p.Box(k == 2 ? "B01820" : "84848C", 88, 56, 3, 1);
        p.Done(false); return p;
    }
}
