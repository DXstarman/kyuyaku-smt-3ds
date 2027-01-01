// 65816 interpreter in the C/C# common subset. Reference for tests, and fallback for code the recompiler did not find.
static int F1() { int v = r8(PC); PC = PC & 0xFF0000 | PC + 1 & 0xFFFF; return v; }
static int F2() { int v = F1(); return v | F1() << 8; }
static int F3() { int v = F2(); return v | F1() << 16; }
static int Dw(int a) { a &= 0xFFFF; return r8(a) | r8(a + 1 & 0xFFFF) << 8; }
static int EA(int op) {
    int bank = DB << 16, v;
    if (op == 0x9C || op == 0x1C) return bank | F2();   // STZ abs and TRB abs sit in an indexed column but are not indexed
    if (op == 0x14) return D + F1() & 0xFFFF;            // likewise TRB dp
    switch (op & 0x1F) {
        case 0x01: return bank | Dw(D + F1() + X);
        case 0x03: return S + F1() & 0xFFFF;
        case 0x04: case 0x05: case 0x06: return D + F1() & 0xFFFF;
        case 0x07: v = D + F1() & 0xFFFF; return Dw(v) | r8(v + 2 & 0xFFFF) << 16;
        case 0x0C: case 0x0D: case 0x0E: return bank | F2();
        case 0x0F: return F3();
        case 0x11: return (bank | Dw(D + F1())) + Y & 0xFFFFFF;
        case 0x12: return bank | Dw(D + F1());
        case 0x13: return (bank | Dw(S + F1())) + Y & 0xFFFFFF;
        case 0x14: case 0x15: case 0x16: return D + F1() + (op == 0x96 || op == 0xB6 ? Y : X) & 0xFFFF;
        case 0x17: v = D + F1() & 0xFFFF; return (Dw(v) | r8(v + 2 & 0xFFFF) << 16) + Y & 0xFFFFFF;
        case 0x19: return (bank | F2()) + Y & 0xFFFFFF;
        case 0x1C: case 0x1D: case 0x1E: return (bank | F2()) + (op == 0xBE ? Y : X) & 0xFFFFFF;
        case 0x1F: return F3() + X & 0xFFFFFF;
    }
    miss = 3; return 0;
}
static int Ld(int a, bool b) { return b ? r8(a) : r16(a); }
static void St(int a, int v, bool b) { if (b) w8(a, v & 255); else w16(a, v & 0xFFFF); }
static void NZ(int v, bool b) { fN = (v & (b ? 0x80 : 0x8000)) != 0 ? 1 : 0; fZ = (v & (b ? 0xFF : 0xFFFF)) == 0 ? 1 : 0; }
static void SetA(int v) { A = ((MX & 2) != 0) ? A & 0xFF00 | v & 255 : v & 0xFFFF; NZ(v, ((MX & 2) != 0)); }
static void Add(int b, bool sub) {
    int w = ((MX & 2) != 0) ? 8 : 16, mask = (1 << w) - 1, a = A & mask, sign = 1 << w - 1; long r;
    if (sub) b = ~b & mask;
    if (fD == 0) { r = (long)a + b + fC; fV = ((a & sign) == (b & sign) && ((int)r & sign) != (a & sign)) ? 1 : 0; fC = r > mask ? 1 : 0; SetA((int)r & mask); return; }
    int bin = a + b + fC & mask; fV = ((a & sign) == (b & sign) && (bin & sign) != (a & sign)) ? 1 : 0;
    int o = sub ? ~b & mask : b, da = 0, db = 0, p = 1, res = 0;
    for (int i = 0; i < w; i += 4) { da += (a >> i & 15) * p; db += (o >> i & 15) * p; p *= 10; }
    int t = sub ? da - db - (1 - fC) : da + db + fC; fC = sub ? (t >= 0 ? 1 : 0) : (t >= p ? 1 : 0); t = (t % p + p) % p;
    for (int i = 0; i < w; i += 4) { res |= t % 10 << i; t /= 10; }
    if (!sub) fV = ((a & sign) == (b & sign) && (res & sign) != (a & sign)) ? 1 : 0;
    SetA(res);
}
static void Cp(int r, int v, bool b) { int m = b ? 255 : 0xFFFF; r &= m; fC = r >= v ? 1 : 0; NZ(r - v & m, b); }
static int Rmw(int k, int v, bool b) {
    int m = b ? 255 : 0xFFFF, hi = b ? 128 : 32768, old = fC;
    switch (k) {
        case 0: fC = (v & hi) != 0 ? 1 : 0; v = v * 2 & m; break;
        case 1: fC = (v & hi) != 0 ? 1 : 0; v = v * 2 + old & m; break;
        case 2: fC = v % 2; v /= 2; break;
        case 3: fC = v % 2; v = v / 2 + old * hi; break;
        case 6: v = v + m & m; break;
        default: v = v + 1 & m; break;
    }
    NZ(v, b); return v;
}
static void Ph(int v, bool b) { if (!b) { wram[S] = (u8)(v >> 8); S = S - 1 & 0xFFFF; } wram[S] = (u8)v; S = S - 1 & 0xFFFF; }
static int Pl(bool b) { S = S + 1 & 0xFFFF; int v = wram[S]; if (!b) { S = S + 1 & 0xFFFF; v |= wram[S] << 8; } return v; }
static void Flags(int m, bool set) { int p = getP(); setP(set ? p | m : p & ~m); }
// Returns true when the instruction transferred control.
static bool Step() {
    if (PC == 0x3B000F) PC = 0x3BCA2C;   // SMT II crashes here when a spell is cast from an empty row of the list: make it a spell without effect
    T++;
    int op = F1(), v, a; bool b;
    if ((op & 0x1F) == 0x10 || op == 0x80) {
        int off = (sbyte)F1(); bool take = true;
        switch (op) { case 0x10: take = fN == 0; break; case 0x30: take = fN == 1; break; case 0x50: take = fV == 0; break; case 0x70: take = fV == 1; break; case 0x90: take = fC == 0; break; case 0xB0: take = fC == 1; break; case 0xD0: take = fZ == 0; break; case 0xF0: take = fZ == 1; break; }
        if (take) PC = PC & 0xFF0000 | PC + off & 0xFFFF; return true;
    }
    int xm = ((MX & 1) != 0) ? 255 : 0xFFFF;
    switch (op) {
        case 0x18: fC = 0; return false; case 0x38: fC = 1; return false; case 0x58: fI = 0; return false; case 0x78: fI = 1; return false;
        case 0xB8: fV = 0; return false; case 0xD8: fD = 0; return false; case 0xF8: fD = 1; return false; case 0xEA: return false;
        case 0xFB: v = fC; fC = E; E = v; if (E == 1) { MX = 3; X &= 255; Y &= 255; S = 0x100 | S & 255; } return false;
        case 0xC2: Flags(F1(), false); return false; case 0xE2: Flags(F1(), true); return false;
        case 0x08: Ph(getP(), true); return false; case 0x28: setP(Pl(true)); return true;
        case 0x48: Ph(A, ((MX & 2) != 0)); return false; case 0x68: SetA(Pl(((MX & 2) != 0))); return false;
        case 0xDA: Ph(X, ((MX & 1) != 0)); return false; case 0x5A: Ph(Y, ((MX & 1) != 0)); return false;
        case 0xFA: X = Pl(((MX & 1) != 0)); NZ(X, ((MX & 1) != 0)); return false; case 0x7A: Y = Pl(((MX & 1) != 0)); NZ(Y, ((MX & 1) != 0)); return false;
        case 0x8B: Ph(DB, true); return false; case 0x4B: Ph(PC >> 16, true); return false; case 0x0B: Ph(D, false); return false;
        case 0xAB: DB = Pl(true); NZ(DB, true); return false; case 0x2B: D = Pl(false); NZ(D, false); return false;
        case 0xF4: Ph(F2(), false); return false; case 0xD4: Ph(Dw(D + F1()), false); return false;
        case 0x62: v = F2(); Ph(PC + v & 0xFFFF, false); return false;
        case 0xAA: X = A & xm; NZ(X, ((MX & 1) != 0)); return false; case 0xA8: Y = A & xm; NZ(Y, ((MX & 1) != 0)); return false;
        case 0x8A: SetA(X); return false; case 0x98: SetA(Y); return false;
        case 0x9B: Y = X; NZ(Y, ((MX & 1) != 0)); return false; case 0xBB: X = Y; NZ(X, ((MX & 1) != 0)); return false;
        case 0x9A: S = X; return false; case 0xBA: X = S & xm; NZ(X, ((MX & 1) != 0)); return false;
        case 0x1B: S = A; return false; case 0x3B: A = S; NZ(A, false); return false;
        case 0x5B: D = A; NZ(D, false); return false; case 0x7B: A = D; NZ(A, false); return false;
        case 0xEB: A = A >> 8 | (A & 255) << 8; NZ(A, true); return false;
        case 0xE8: X = X + 1 & xm; NZ(X, ((MX & 1) != 0)); return false; case 0xC8: Y = Y + 1 & xm; NZ(Y, ((MX & 1) != 0)); return false;
        case 0xCA: X = X - 1 & xm; NZ(X, ((MX & 1) != 0)); return false; case 0x88: Y = Y - 1 & xm; NZ(Y, ((MX & 1) != 0)); return false;
        case 0x1A: SetA((((MX & 2) != 0) ? A & 255 : A) + 1); return false; case 0x3A: SetA((((MX & 2) != 0) ? A & 255 : A) - 1); return false;
        case 0x0A: case 0x2A: case 0x4A: case 0x6A: SetA(Rmw(op >> 5, ((MX & 2) != 0) ? A & 255 : A, ((MX & 2) != 0))); return false;
        case 0x4C: v = F2(); PC = PC & 0xFF0000 | v; return true; case 0x5C: PC = F3(); return true;
        case 0x82: v = F2(); PC = PC & 0xFF0000 | PC + v & 0xFFFF; return true;
        case 0x6C: PC = PC & 0xFF0000 | r16(F2()); return true; case 0xDC: PC = r24(F2()); return true;
        case 0x7C: v = F2(); PC = PC & 0xFF0000 | r16(PC & 0xFF0000 | v + X & 0xFFFF); return true;
        case 0x20: v = F2(); Ph(PC - 1, false); PC = PC & 0xFF0000 | v; return true;
        case 0xFC: v = F2(); Ph(PC - 1, false); PC = PC & 0xFF0000 | r16(PC & 0xFF0000 | v + X & 0xFFFF); return true;
        case 0x22: v = F3(); Ph(PC >> 16, true); Ph(PC - 1, false); PC = v; return true;
        case 0x60: v = Pl(false); PC = PC & 0xFF0000 | v + 1 & 0xFFFF; return true;
        case 0x6B: v = Pl(false) + 1 & 0xFFFF; PC = Pl(true) << 16 | v; return true;
        case 0x40: setP(Pl(true)); v = Pl(false); PC = Pl(true) << 16 | v; return true;
        case 0x44: case 0x54:
            DB = F1(); v = F1(); int st = op == 0x54 ? 1 : -1;
            do { if ((nmiEn & 48) != 0) copyIrq(); T += 2; w8(DB << 16 | Y, r8(v << 16 | X)); X = X + st & xm; Y = Y + st & xm; A = A - 1 & 0xFFFF; } while (A != 0xFFFF); return false;
        case 0x00: case 0x02: case 0x42: case 0xCB: case 0xDB: PC = PC & 0xFF0000 | PC - 1 & 0xFFFF; miss = 3; return true;
        case 0x89: v = ((MX & 2) != 0) ? F1() : F2(); fZ = (A & v) == 0 ? 1 : 0; return false;
        case 0xA0: Y = ((MX & 1) != 0) ? F1() : F2(); NZ(Y, ((MX & 1) != 0)); return false; case 0xA2: X = ((MX & 1) != 0) ? F1() : F2(); NZ(X, ((MX & 1) != 0)); return false;
        case 0xC0: Cp(Y, ((MX & 1) != 0) ? F1() : F2(), ((MX & 1) != 0)); return false; case 0xE0: Cp(X, ((MX & 1) != 0) ? F1() : F2(), ((MX & 1) != 0)); return false;
    }
    int lo = op & 0x1F, k = op >> 5; b = ((MX & 2) != 0);
    if ((op & 1) != 0 || lo == 0x12) {
        if (k == 4) { St(EA(op), A, b); return false; }
        v = lo == 9 ? (b ? F1() : F2()) : Ld(EA(op), b);
        switch (k) { case 0: SetA(A | v); break; case 1: SetA(A & v); break; case 2: SetA(A ^ v); break; case 3: Add(v, false); break; case 5: SetA(v); break; case 6: Cp(A, v, b); break; default: Add(v, true); break; }
        return false;
    }
    a = EA(op);
    switch (op) {
        case 0x04: case 0x0C: v = Ld(a, b); fZ = (v & A & (b ? 255 : 0xFFFF)) == 0 ? 1 : 0; St(a, v | A, b); return false;
        case 0x14: case 0x1C: v = Ld(a, b); fZ = (v & A & (b ? 255 : 0xFFFF)) == 0 ? 1 : 0; St(a, v & ~A, b); return false;
        case 0x24: case 0x2C: case 0x34: case 0x3C: v = Ld(a, b); NZ(v, b); fV = (v & (b ? 64 : 16384)) != 0 ? 1 : 0; fZ = (v & A) == 0 ? 1 : 0; return false;
        case 0x64: case 0x74: case 0x9C: case 0x9E: St(a, 0, b); return false;
        case 0x84: case 0x8C: case 0x94: St(a, Y, ((MX & 1) != 0)); return false; case 0x86: case 0x8E: case 0x96: St(a, X, ((MX & 1) != 0)); return false;
        case 0xA4: case 0xAC: case 0xB4: case 0xBC: Y = Ld(a, ((MX & 1) != 0)); NZ(Y, ((MX & 1) != 0)); return false;
        case 0xA6: case 0xAE: case 0xB6: case 0xBE: X = Ld(a, ((MX & 1) != 0)); NZ(X, ((MX & 1) != 0)); return false;
        case 0xC4: case 0xCC: Cp(Y, Ld(a, ((MX & 1) != 0)), ((MX & 1) != 0)); return false; case 0xE4: case 0xEC: Cp(X, Ld(a, ((MX & 1) != 0)), ((MX & 1) != 0)); return false;
    }
    if ((op & 7) == 6) { St(a, Rmw(k, Ld(a, b), b), b); return false; }
    miss = 3; return true;
}
