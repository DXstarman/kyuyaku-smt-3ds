// recomp: static 65816 -> C translator. Output uses the C/C# common subset, driven by core/core.inc.
// usage: recomp rom.sfc rules.txt out.inc leaders.txt [dyn.txt [useDyn]]
// Subroutine calls keep the game's own stack and return to a dispatcher, because the game switches
// stacks between cooperative tasks. Nested C calls could not survive that.
using System;
using System.Collections.Generic;
using System.IO;
using System.Text;

static class Recomp {
    static byte[] d;
    static HashSet<int> leaders = new HashSet<int>(), preserve = new HashSet<int>();
    static Dictionary<int, int> opAt = new Dictionary<int, int>();       // rom offset -> insn length
    class Fn { public int Key; public int Exits; public List<object[]> Callers = new List<object[]>(); public bool Assumed; public List<int[]> Drops = new List<int[]>(); }
    static Dictionary<int, Fn> fns = new Dictionary<int, Fn>();
    static HashSet<string> seen = new HashSet<string>();
    static Stack<object[]> work = new Stack<object[]>();
    static SortedDictionary<int, string> unresolved = new SortedDictionary<int, string>();
    static SortedDictionary<int, int> tables = new SortedDictionary<int, int>();
    static int bad, plpUnknown;
    static Dictionary<int, int[]> calls = new Dictionary<int, int[]>();   // returns used as table calls: table address, code bank, where the routine comes back
    static HashSet<int> inline = new HashSet<int>();                      // calls to these are followed by their own jump table
    static Dictionary<int, int[]> targets = new Dictionary<int, int[]>();  // targets listed in the rules, by jump address or by code bank and pointer address

    static int Off(int a) { int p = a & 0xFFFF, b = a >> 16 & 0xFF; if (p < 0x8000 || b == 0x7E || b == 0x7F) return -1; int o = (b & 0x7F) << 15 | p & 0x7FFF; return o < d.Length - 4 ? o : -1; }
    static int B(int a) { int o = Off(a); return o < 0 ? 0 : d[o]; }
    static int W(int a) { return B(a) | B(a & 0xFF0000 | a + 1 & 0xFFFF) << 8; }
    static readonly int[] Len = MakeLen();
    static int[] MakeLen() {
        int[] e = {0,1,1,1,1,1,1,1,0,4,0,0,2,2,2,3}, o = {1,1,1,1,1,1,1,1,0,2,0,0,2,2,2,3}, L = new int[256];
        for (int i = 0; i < 256; i++) L[i] = (i & 16) == 0 ? e[i & 15] : o[i & 15];
        foreach (int z in new int[] {0x20,0x44,0x54,0x62,0x82,0xF4}) L[z] = 2;
        L[0x80] = 1; L[0x22] = L[0x5C] = 3; L[0x40] = L[0x60] = 0; foreach (int z in new int[] {0xA0,0xA2,0xC0,0xE0}) L[z] = 5;
        return L;
    }
    static int Ln(int op, int mx) { int n = Len[op]; return n == 4 ? ((mx & 2) != 0 ? 1 : 2) : n == 5 ? ((mx & 1) != 0 ? 1 : 2) : n; }

    static Fn Get(int pc, int mx) { int k = pc << 2 | mx; Fn f; if (!fns.TryGetValue(k, out f)) { fns[k] = f = new Fn { Key = k }; Go(f, pc, mx, ""); } return f; }
    static void Go(Fn f, int pc, int mx, string st) {
        if (Off(pc) < 0) { bad++; return; }
        leaders.Add(pc << 2 | mx);
        int keep = d.Length == 0x280000 ? 48 : 6; if (st.Length > keep) st = st.Substring(st.Length - keep);   // game 1 needs little, and with more the search never ends
        if (seen.Add(f.Key + ":" + (pc << 2 | mx) + ":" + st)) work.Push(new object[] { f, pc, mx, st });
    }
    static void Call(Fn f, int target, int mx, int ret, string st) {
        if (Off(target) < 0) { if ((target & 0x40FFFF) < 0x2000 || target >> 17 == 0x3F) Go(f, ret, mx, st); else bad++; return; }   // a routine the game builds in RAM is interpreted, and assumed to keep register widths
        if (preserve.Contains(target)) { Get(target, mx); Go(f, ret, mx, st); return; }
        Fn c = Get(target, mx); object[] site = { f, ret, st };
        c.Callers.Add(site);
        foreach (int[] p in c.Drops) Go(f, p[0], p[1], st);
        for (int m = 0; m < 4; m++) if ((c.Exits >> m & 1) != 0) Go(f, ret, m, st);
        if (c.Assumed && c.Exits == 0) Go(f, ret, mx, st);
    }
    static void Exit(Fn f, int mx, int at) {
        if ((f.Exits >> mx & 1) != 0) return;
        if (f.Exits != 0 && Environment.GetEnvironmentVariable("PLP") != null) Console.WriteLine("EXIT {0:X6}/{1} mx{2} at {3:X6}", f.Key >> 2, f.Key & 3, mx, at);
        f.Exits |= 1 << mx;
        foreach (object[] c in f.Callers.ToArray()) Go((Fn)c[0], (int)c[1], mx, (string)c[2]);
    }
    // Entries run until the lowest target that lies after the table start: code follows its own table.
    static List<int> Table(int at) {
        List<int> r = new List<int>(); int end = 0x10000, bank = at & 0xFF0000, p = at & 0xFFFF;
        while (p + 1 < end && r.Count < 256) { int t = W(bank | p); if (t < 0x8000) break; if (t > (at & 0xFFFF) && t < end) end = t; r.Add(bank | t); p += 2; }
        tables[at] = r.Count; return r;
    }
    static void Trace() {
        while (work.Count > 0) {
            object[] w = work.Pop(); Fn f = (Fn)w[0]; int pc = (int)w[1], mx = (int)w[2]; string st = (string)w[3];
            while (true) {
                int o = Off(pc); if (o < 0) { bad++; break; }
                int op = d[o], n = Ln(op, mx), bank = pc & 0xFF0000, next = bank | pc + n + 1 & 0xFFFF;
                int v = n > 0 ? d[o + 1] : 0; if (n > 1) v |= d[o + 2] << 8; if (n > 2) v |= d[o + 3] << 16;
                if (op == 0x00 || op == 0x02 || op == 0x42 || op == 0xDB || op == 0xCB) { bad++; if (!unresolved.ContainsKey(pc)) unresolved[pc] = "stop opcode"; break; }
                opAt[o] = n + 1;
                // Pulling two bytes that this routine never pushed drops its return address: the rest runs in the caller's place.
                int pulls = 0; while (op == 0x68 && (mx & 2) != 0 && pulls < 3 && d[o + pulls] == 0x68) pulls++;   // the same done with single-byte pulls
                if (d.Length == 0x280000 && st.Length == 0 && f.Callers.Count > 0 && (pulls > 1 || op == 0x68 && (mx & 2) == 0 || (op == 0xFA || op == 0x7A) && (mx & 1) == 0)) {
                    if (pulls > 1) { next = bank | pc + pulls & 0xFFFF; for (int q = 1; q < pulls; q++) opAt[o + q] = 1; }
                    f.Drops.Add(new int[] { next, mx }); foreach (object[] c in f.Callers.ToArray()) Go((Fn)c[0], next, mx, (string)c[2]);
                    break;
                }
                if (op == 0xC2) mx &= ~(v >> 4 & 3); else if (op == 0xE2) mx |= v >> 4 & 3;
                else if (op == 0x08) st += (char)('0' + mx);
                else if (op == 0x48 || op == 0x8B || op == 0x4B) st += (op == 0x48 && (mx & 2) == 0) ? "ww" : "b";
                else if (op == 0xDA || op == 0x5A) st += (mx & 1) != 0 ? "b" : "ww";
                else if (op == 0x0B || op == 0xF4 || op == 0xD4 || op == 0x62) st += "ww";
                else if (op == 0x68) st = Pop(st, (mx & 2) != 0 ? 1 : 2); else if (op == 0xAB) st = Pop(st, 1);
                else if (op == 0xFA || op == 0x7A) st = Pop(st, (mx & 1) != 0 ? 1 : 2); else if (op == 0x2B) st = Pop(st, 2);
                else if (op == 0x28) {
                    char c = st.Length > 0 ? st[st.Length - 1] : '?'; st = Pop(st, 1);
                    if (c >= '0' && c <= '3') Go(f, next, c - '0', st);
                    else { plpUnknown++; if (Environment.GetEnvironmentVariable("PLP") != null) Console.WriteLine("PLP {0:X6} in {1:X6}", pc, f.Key >> 2); for (int m = 0; m < 4; m++) Go(f, next, m, st); }
                    break;
                }
                int[] cl; if (calls.TryGetValue(pc, out cl)) { for (int p = cl[0]; ; p += 2) { int t = W(p); if (t < 0x8000 || t == 0xFFFF) break; Call(f, cl[1] << 16 | t, mx, cl[2], Pop(st, op == 0x6B ? 5 : 4)); } break; }
                if (op == 0x60 || op == 0x6B) { Exit(f, mx, pc); break; }
                if (op == 0x40) break;
                if ((op == 0x4C || op == 0x5C) && preserve.Contains(op == 0x4C ? bank | v : v)) { Get(op == 0x4C ? bank | v : v, mx); Exit(f, mx, pc); break; }   // ends by yielding
                if (op == 0x4C) { Go(f, bank | v, mx, st); break; }
                if (op == 0x5C) { Go(f, v, mx, st); break; }
                if (op == 0x80) { Go(f, bank | next + (sbyte)v & 0xFFFF, mx, st); break; }
                if (op == 0x82) { Go(f, bank | next + (short)v & 0xFFFF, mx, st); break; }
                if ((op & 0x1F) == 0x10) { Go(f, bank | next + (sbyte)v & 0xFFFF, mx, st); Go(f, next, mx, st); break; }
                if (op == 0x20 && inline.Contains(bank | v)) { Get(bank | v, mx); foreach (int t in Table(next)) Go(f, t, 3, st); break; }
                if (op == 0x20) { Call(f, bank | v, mx, next, st); break; }
                if (op == 0x22) { Call(f, v, mx, next, st); break; }
                if (op == 0xFC) { foreach (int t in Table(bank | v)) Call(f, t, mx, next, st); break; }
                if (op == 0x6C || op == 0x7C) {
                    int at = -1, ret = -1;
                    int[] listed; if (!targets.TryGetValue(pc, out listed)) targets.TryGetValue(op == 0x6C ? bank | v : -1, out listed);
                    if (op == 0x7C) at = bank | v;
                    else for (int q = 4; q < 40 && at < 0; q++) {
                        int st1 = d[o - q + 4] == 0x8D ? d[o - q + 5] | d[o - q + 6] << 8 : -1, st2 = d[o - q + 3] == 0x8D ? d[o - q + 4] | d[o - q + 5] << 8 : d[o - q + 3] == 0x85 ? d[o - q + 4] : -1;
                        if (d[o - q] == 0xBF && st1 == v) at = d[o - q + 1] | d[o - q + 2] << 8 | d[o - q + 3] << 16;
                        else if ((d[o - q] == 0xBD || d[o - q] == 0xB9) && st2 == v && d[o - q + 2] >= 0x80) at = bank | d[o - q + 1] | d[o - q + 2] << 8;   // assumes data bank = code bank
                    }
                    int after = next - 1 & 0xFFFF;   // a pushed constant equal to the next address means "call", not "jump"
                    for (int q = 3; q < 64; q++) if ((d[o - q] == 0xF4 || d[o - q] == 0xA9 && d[o - q + 3] == 0x48) && (d[o - q + 1] | d[o - q + 2] << 8) == after) ret = after;
                    if (d[o - 1] == 0x48 && d[o - 4] == 0xA9) ret = d[o - 3] | d[o - 2] << 8; else if (d[o - 3] == 0xF4) ret = d[o - 2] | d[o - 1] << 8;
                    if (at < 0 && listed == null) { unresolved[pc] = "indirect jump"; break; }
                    foreach (int t in listed != null ? new List<int>(listed) : Table(at)) if (ret >= 0) Call(f, bank | t & 0xFFFF, mx, bank | ret + 1 & 0xFFFF, Pop(st, 2)); else Go(f, bank | t & 0xFFFF, mx, st);
                    break;
                }
                if (op == 0xDC) { if (!preserve.Contains(0)) unresolved[pc] = "task dispatch"; break; }
                pc = next;
                if (leaders.Contains(pc << 2 | mx) && !seen.Add(f.Key + ":" + (pc << 2 | mx) + ":" + st)) break;
            }
        }
    }
    static string Pop(string s, int n) { return s.Length > n ? s.Substring(0, s.Length - n) : ""; }

    // ---- C emission ----
    static StringBuilder o_ = new StringBuilder(); static int ticks;
    static void L(string f, params object[] a) { o_.Append("    ").Append(a.Length == 0 ? f : string.Format(f, a)).Append('\n'); }
    static void Flush() { if (ticks > 0) { L("T += " + ticks + ";"); ticks = 0; } }
    static string Hx(int v) { return "0x" + v.ToString("X"); }
    static string Ea(int op, int v) {
        string dp = "((D + " + Hx(v) + ") & 0xFFFF)", ab = "(DB << 16 | " + Hx(v) + ")", sp = "((S + " + Hx(v) + ") & 0xFFFF)";
        if (op == 0x9C || op == 0x1C) return ab; if (op == 0x14) return dp;
        switch (op & 0x1F) {
            case 0x01: return "(DB << 16 | r16((D + " + Hx(v) + " + X) & 0xFFFF))";
            case 0x03: return sp; case 0x04: case 0x05: case 0x06: return dp;
            case 0x07: return "r24(" + dp + ")"; case 0x0C: case 0x0D: case 0x0E: return ab; case 0x0F: return Hx(v);
            case 0x11: return "(((DB << 16 | r16(" + dp + ")) + Y) & 0xFFFFFF)"; case 0x12: return "(DB << 16 | r16(" + dp + "))";
            case 0x13: return "(((DB << 16 | r16(" + sp + ")) + Y) & 0xFFFFFF)";
            case 0x14: case 0x15: case 0x16: return "((D + " + Hx(v) + " + " + (op == 0x96 || op == 0xB6 ? "Y" : "X") + ") & 0xFFFF)";
            case 0x17: return "((r24(" + dp + ") + Y) & 0xFFFFFF)"; case 0x19: return "((" + ab + " + Y) & 0xFFFFFF)";
            case 0x1C: case 0x1D: case 0x1E: return "((" + ab + " + " + (op == 0xBE ? "Y" : "X") + ") & 0xFFFFFF)";
            default: return "((" + Hx(v) + " + X) & 0xFFFFFF)";
        }
    }
    static void SetA(string e, bool m) { if (m) { L("v = ({0}) & 255; A = (A & 0xFF00) | v; nz8(v);", e); } else L("A = ({0}) & 0xFFFF; nz16(A);", e); }
    static void SetR(string r, string e, bool x) { L("{0} = ({1}) & {2}; {3}({0});", r, e, x ? "255" : "0xFFFF", x ? "nz8" : "nz16"); }
    static int Emit(int key) {
        int pc = key >> 2, mx = key & 3, count = 0; ticks = 0; bool first = true, usesV = true;
        o_.AppendFormat("static void b_{0:X6}_{1}() {{\n    int v = 0, a = 0;\n", pc, mx);
        while (true) {
            if (!first && leaders.Contains(pc << 2 | mx)) { Flush(); L("PC = " + Hx(pc) + ";"); break; }
            first = false;
            int o = Off(pc); if (o < 0) { Flush(); L("PC = " + Hx(pc) + "; miss = 1;"); break; }
            int op = d[o], n = Ln(op, mx), bank = pc & 0xFF0000, next = bank | pc + n + 1 & 0xFFFF;
            int im = n > 0 ? d[o + 1] : 0; if (n > 1) im |= d[o + 2] << 8; if (n > 2) im |= d[o + 3] << 16;
            bool m = (mx & 2) != 0, x = (mx & 1) != 0, end = false; string s = m ? "8" : "16", xs = x ? "8" : "16", acc = m ? "(A & 255)" : "A", bits = m ? "8" : "16", xb = x ? "8" : "16";
            ticks++; count++; int lo = op & 0x1F, k = op >> 5;
            string pn = "PC = " + Hx(next) + ";";
            if (lo == 0x10) { Flush(); string[] c = { "fN == 0", "fN != 0", "fV == 0", "fV != 0", "fC == 0", "fC != 0", "fZ == 0", "fZ != 0" }; L("PC = {0} ? {1} : {2};", c[k], Hx(bank | next + (sbyte)im & 0xFFFF), Hx(next)); break; }
            switch (op) {
                case 0x18: L("fC = 0;"); break; case 0x38: L("fC = 1;"); break; case 0x58: L("fI = 0;"); break; case 0x78: L("fI = 1;"); break;
                case 0xB8: L("fV = 0;"); break; case 0xD8: L("fD = 0;"); break; case 0xF8: L("fD = 1;"); break; case 0xEA: break;
                case 0xFB: L("v = fC; fC = E; E = v; if (E != 0) miss = 2;"); break;
                case 0xC2: mx &= ~(im >> 4 & 3); L("setP(getP() & {0});", Hx(255 & ~im)); break;
                case 0xE2: mx |= im >> 4 & 3; L("setP(getP() | {0});", Hx(im)); break;
                case 0x08: L("push8(getP());"); break;
                case 0x28: Flush(); L("setP(pop8()); " + pn); end = true; break;
                case 0x48: L("push{0}(A);", s); break; case 0x68: SetA("pop" + s + "()", m); break;
                case 0xDA: L("push{0}(X);", xs); break; case 0x5A: L("push{0}(Y);", xs); break;
                case 0xFA: SetR("X", "pop" + xs + "()", x); break; case 0x7A: SetR("Y", "pop" + xs + "()", x); break;
                case 0x8B: L("push8(DB);"); break; case 0x4B: L("push8({0});", Hx(bank >> 16)); break; case 0x0B: L("push16(D);"); break;
                case 0xAB: L("DB = pop8(); nz8(DB);"); break; case 0x2B: L("D = pop16(); nz16(D);"); break;
                case 0xF4: L("push16({0});", Hx(im)); break; case 0x62: L("push16({0});", Hx(next + im & 0xFFFF)); break;
                case 0xD4: Flush(); L("push16(r16((D + {0}) & 0xFFFF));", Hx(im)); break;
                case 0xAA: SetR("X", "A", x); break; case 0xA8: SetR("Y", "A", x); break; case 0x8A: SetA("X", m); break; case 0x98: SetA("Y", m); break;
                case 0x9B: SetR("Y", "X", x); break; case 0xBB: SetR("X", "Y", x); break; case 0x9A: L("S = X;"); break; case 0xBA: SetR("X", "S", x); break;
                case 0x1B: L("S = A;"); break; case 0x3B: L("A = S; nz16(A);"); break; case 0x5B: L("D = A; nz16(D);"); break; case 0x7B: L("A = D; nz16(A);"); break;
                case 0xEB: L("A = A >> 8 | (A & 255) << 8; nz8(A);"); break;
                case 0xE8: SetR("X", "X + 1", x); break; case 0xC8: SetR("Y", "Y + 1", x); break; case 0xCA: SetR("X", "X - 1", x); break; case 0x88: SetR("Y", "Y - 1", x); break;
                case 0x1A: SetA("A + 1", m); break; case 0x3A: SetA("A - 1", m); break;
                case 0x0A: case 0x2A: case 0x4A: case 0x6A: if (m) L("A = (A & 0xFF00) | shf({0}, A & 255, 8);", k); else L("A = shf({0}, A, 16);", k); break;
                case 0x4C: Flush(); L("PC = " + Hx(bank | im) + ";"); end = true; break; case 0x5C: Flush(); L("PC = " + Hx(im) + ";"); end = true; break;
                case 0x80: Flush(); L("PC = " + Hx(bank | next + (sbyte)im & 0xFFFF) + ";"); end = true; break;
                case 0x82: Flush(); L("PC = " + Hx(bank | next + (short)im & 0xFFFF) + ";"); end = true; break;
                case 0x6C: Flush(); L("PC = {0} | r16({1});", Hx(bank), Hx(im)); end = true; break; case 0xDC: Flush(); L("PC = r24({0});", Hx(im)); end = true; break;
                case 0x7C: Flush(); L("PC = {0} | r16({0} | (({1} + X) & 0xFFFF));", Hx(bank), Hx(im)); end = true; break;
                case 0xFC: Flush(); L("push16({2}); PC = {0} | r16({0} | (({1} + X) & 0xFFFF));", Hx(bank), Hx(im), Hx(next - 1 & 0xFFFF)); end = true; break;
                case 0x20: Flush(); L("push16({0}); PC = {1};", Hx(next - 1 & 0xFFFF), Hx(bank | im)); end = true; break;
                case 0x22: Flush(); L("push8({0}); push16({1}); PC = {2};", Hx(bank >> 16), Hx(next - 1 & 0xFFFF), Hx(im)); end = true; break;
                case 0x60: Flush(); L("PC = {0} | ((pop16() + 1) & 0xFFFF);", Hx(bank)); end = true; break;
                case 0x6B: Flush(); L("v = (pop16() + 1) & 0xFFFF; PC = pop8() << 16 | v;"); end = true; break;
                case 0x40: Flush(); L("setP(pop8()); v = pop16(); PC = pop8() << 16 | v;"); end = true; break;
                case 0x44: case 0x54: Flush(); L("blockMove({0}, {1}, {2});", Hx(im & 255), Hx(im >> 8), op == 0x54 ? 1 : -1); break;
                case 0x00: case 0x02: case 0x42: case 0xCB: case 0xDB: Flush(); L("PC = " + Hx(pc) + "; miss = 3;"); end = true; break;
                case 0x89: L("fZ = (A & {0}) == 0 ? 1 : 0;", Hx(im)); break;
                case 0xA0: SetR("Y", Hx(im), x); break; case 0xA2: SetR("X", Hx(im), x); break;
                case 0xC0: L("cmpr(Y, {0}, {1});", Hx(im), xb); break; case 0xE0: L("cmpr(X, {0}, {1});", Hx(im), xb); break;
                default:
                    string ea = lo == 9 ? "" : Ea(op, im); if (lo != 9) Flush();
                    if ((op & 1) != 0 || lo == 0x12) {
                        if (k == 4) { L("w{0}({1}, A);", s, ea); break; }
                        string rd = lo == 9 ? Hx(im) : "r" + s + "(" + ea + ")";
                        if (k == 0) SetA("A | " + rd, m); else if (k == 1) SetA("A & " + rd, m); else if (k == 2) SetA("A ^ " + rd, m); else if (k == 5) SetA(rd, m);
                        else if (k == 6) L("cmpr({0}, {1}, {2});", acc, rd, bits);
                        else L(m ? "A = (A & 0xFF00) | {0}({1}, {2}, {3});" : "A = {0}({1}, {2}, {3});", k == 3 ? "adc" : "sbc", acc, rd, bits);
                        break;
                    }
                    if (op == 0x04 || op == 0x0C || op == 0x14 || op == 0x1C) { L("a = {0}; v = r{1}(a); fZ = (v & {2}) == 0 ? 1 : 0; w{1}(a, v {3});", ea, s, acc, (op & 0x10) == 0 ? "| A" : "& ~A & 0xFFFF"); break; }
                    if (op == 0x24 || op == 0x2C || op == 0x34 || op == 0x3C) { L("v = r{0}({1}); fN = v >> {2} & 1; fV = v >> {3} & 1; fZ = (v & A) == 0 ? 1 : 0;", s, ea, m ? 7 : 15, m ? 6 : 14); break; }
                    if (op == 0x64 || op == 0x74 || op == 0x9C || op == 0x9E) { L("w{0}({1}, 0);", s, ea); break; }
                    if (op == 0x84 || op == 0x8C || op == 0x94) { L("w{0}({1}, Y);", xs, ea); break; }
                    if (op == 0x86 || op == 0x8E || op == 0x96) { L("w{0}({1}, X);", xs, ea); break; }
                    if (op == 0xA4 || op == 0xAC || op == 0xB4 || op == 0xBC) { SetR("Y", "r" + xs + "(" + ea + ")", x); break; }
                    if (op == 0xA6 || op == 0xAE || op == 0xB6 || op == 0xBE) { SetR("X", "r" + xs + "(" + ea + ")", x); break; }
                    if (op == 0xC4 || op == 0xCC) { L("cmpr(Y, r{0}({1}), {2});", xs, ea, xb); break; }
                    if (op == 0xE4 || op == 0xEC) { L("cmpr(X, r{0}({1}), {2});", xs, ea, xb); break; }
                    L("a = {0}; w{1}(a, shf({2}, r{1}(a), {3}));", ea, s, k, bits); break;
            }
            if (end) break;
            pc = next;
        }
        o_.Append("}\n"); return usesV ? count : 0;
    }
    static void Main(string[] a) {
        d = File.ReadAllBytes(a[0]); List<int[]> seeds = new List<int[]>();
        foreach (string line in File.ReadAllLines(a[1])) {
            string[] t = line.Split('#')[0].Split(new char[] {' ', '\t'}, StringSplitOptions.RemoveEmptyEntries); if (t.Length < 2) continue;
            int pc = Convert.ToInt32(t[1], 16);
            if (t[0] == "preserve") preserve.Add(pc); else if (t[0] == "calls") calls[pc] = new int[] { Convert.ToInt32(t[2], 16), Convert.ToInt32(t[3], 16), Convert.ToInt32(t[4], 16) }; else if (t[0] == "inline") inline.Add(pc); else if (t[0] == "targets") targets[pc] = Array.ConvertAll(t[2].Split(','), s => Convert.ToInt32(s, 16)); else if (t[0] == "entry") seeds.Add(new int[] { pc, int.Parse(t[2]) });
            else if (t[0] == "tasks") { preserve.Add(0); for (int i = 0; i < 4; i++) { int p = W(pc + 12 + i * 2); if (p >= 0x8000) seeds.Add(new int[] { B(pc + i) << 16 | p, B(pc + 8 + i) >> 4 & 3 }); } }
        }
        int nmi = W(0xFFEA), irq = W(0xFFEE); seeds.Add(new int[] { W(0xFFFC), 3 });
        for (int m = 0; m < 4; m++) { seeds.Add(new int[] { nmi, m }); seeds.Add(new int[] { irq, m }); }
        List<int> dyn = new List<int>(); if (a.Length > 4) foreach (string s in File.ReadAllLines(a[4])) dyn.Add(Convert.ToInt32(s, 16));
        foreach (int[] s in seeds) Get(s[0], s[1]);
        int assumed = 0;
        while (true) {
            Trace(); bool any = false;
            foreach (Fn f in new List<Fn>(fns.Values)) if (f.Exits == 0 && !f.Assumed && f.Callers.Count > 0) { f.Assumed = true; any = true; assumed++; foreach (object[] c in f.Callers.ToArray()) Go((Fn)c[0], (int)c[1], f.Key & 3, (string)c[2]); }
            if (!any) break;
        }
        int hit = 0; List<int> missList = new List<int>(); foreach (int k in dyn) if (leaders.Contains(k)) hit++; else missList.Add(k);
        Console.WriteLine("static discovery: {0} entry points, {1} functions, {2} code bytes, {3} tables ({4} calls assumed to keep register widths, {5} unknown PLP, {6} dead ends)", leaders.Count, fns.Count, Sum(), tables.Count, assumed, plpUnknown, bad);
        if (dyn.Count > 0) Console.WriteLine("executed entry points found without help: {0} of {1}", hit, dyn.Count);
        foreach (int k in missList.GetRange(0, Math.Min(12, missList.Count))) Console.WriteLine("  missed {0:X6}/{1}", k >> 2, k & 3);
        foreach (var t in tables) Console.WriteLine("  table {0:X6}: {1} entries", t.Key, t.Value);
        int shown = 0; foreach (var u in unresolved) if (shown++ < 12) Console.WriteLine("  unresolved {0:X6} {1}", u.Key, u.Value);
        if (unresolved.Count > 12) Console.WriteLine("  ... {0} unresolved in total", unresolved.Count);
        if (a.Length > 5) { foreach (int k in dyn) Get(k >> 2, k & 3); Trace(); }
        List<int> keys = new List<int>(leaders); keys.Sort(); int insns = 0;
        o_.Append("// Generated from the user's own ROM. Do not distribute.\n"); foreach (int k in keys) insns += Emit(k);
        if (d.Length == 0x280000) { string all = System.Text.RegularExpressions.Regex.Replace(o_.ToString(), @"\(\(0x(19D5(?:5[2-9A-F]|6[0-9A-F]|7[01])) \+ X\) & 0xFFFFFF\)", m => "statAt(" + (Convert.ToInt32(m.Groups[1].Value, 16) - 0x19D552) + ")"); o_.Length = 0; o_.Append(all); }   // the demons' stats: core.inc
        else { string all = System.Text.RegularExpressions.Regex.Replace(o_.ToString(), @"\(\(0x7(CBFA|CC11) \+ X\) & 0xFFFFFF\)", m => "statOne(" + (Convert.ToInt32(m.Groups[1].Value, 16) - 0xCBFA) + ")");
            all = System.Text.RegularExpressions.Regex.Replace(all, @"\(\(\(DB << 16 \| 0xC1(4F|51|53|55)\) \+ Y\) & 0xFFFFFF\)", m => "picOne(" + (Convert.ToInt32(m.Groups[1].Value, 16) - 0x4F) + ", Y)").Replace("((0x7C14F + X) & 0xFFFFFF)", "picOne(0, X)"); o_.Length = 0; o_.Append(all); }
        o_.Append("static void dispatch() {\n    switch (PC << 2 | MX) {\n");
        foreach (int k in keys) o_.AppendFormat("        case 0x{0:X}: b_{1:X6}_{2}(); break;\n", k, k >> 2, k & 3);
        o_.Append("        default: miss = 1; break;\n    }\n}\n"); File.WriteAllText(a[2], o_.ToString());
        List<string> ls = new List<string>(); foreach (int k in keys) ls.Add(k.ToString("X")); File.WriteAllLines(a[3], ls.ToArray());
        Console.WriteLine("generated {0} blocks, {1} instructions", keys.Count, insns);
    }
    static int Sum() { bool[] m = new bool[d.Length + 8]; foreach (var p in opAt) for (int i = 0; i < p.Value; i++) m[p.Key + i] = true; int c = 0; foreach (bool b in m) if (b) c++; return c; }
}
