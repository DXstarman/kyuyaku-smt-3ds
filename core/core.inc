// Shared machine core. This file is deliberately written in the common subset of C and C#,
// so the same text runs on the 3DS and in the PC checker. Arrays are declared by each host.
// Time unit T: one 65816 instruction (approximate timing, not cycle accurate).
static int A, X, Y, S, D, DB, PC, MX, E;
static int fN, fZ, fC, fV, fI, fD;
static int T, miss;
static int frameNo, lastT, lineNo, nmiEn, nmiFlag, nmiPend, irqFlag, vtime, htime;
static int vmAddr, vmInc, vmLatch, cgAddr, cgLatch, oamAddr, oamLatch, wmAddr;
static int mulA, divA, quot, prod, m7a, m7latch, mpy, romSize;
static int sA, sX, sY, sS, sPC, sN, sZ, sC, sV, sH, sPg, sI, sB, sRun, sBad, sDebt;
static int picGen;   // counts changes to video memory and sprites
static int wrapFlow, wrapLess;                                                                              // wrap.inc: a line was broken, its sentence flows on
static int wildWas, wildSay, wildStay, wildSeen, wildAsk, wildShown, wildPic, wildArt;            // wild.inc: the last square + 1, the text to open with, a find is on, the ones shown once, a question, the last broadcast + 1, the picture that is up, the pictures are there
static int drawGen, oamGen, objSeen, objSel, vramEpoch, vramNew, lineTest, lineTests, lineBad, lineDraws, palOnly, recolClock;   // which lines need redrawing: see sameLine in video.inc
static int palClock; // counts colour changes; palStamp holds its value at the last change of each group of 16 colours
// State of story.inc
static int storyOn;     // 0 = both games exactly as they were
static int handoff;     // 1 = the game has ended and its music is fading, 2 = finished
static int bridge;      // 1 = game 2 begins after game 1: its opening, then a new game by itself. 0 = game 2 by itself, or already playing
static int hold;        // frames the title has been showing
static int fadeVol;     // music volume during the last fade, 256 = full
static int roll;        // game 2 credits: 0 not started, 1 game waits, 2 game's own list follows, 3 over
static int rollPos, rollCount, rollChars, rollEnd;
// State of shared.inc
static int quick;       // game 1: the menu was opened only for 1 = the map, 2 = healing
static int keyWait;     // 1 until L and X are let go, so one press does one thing
static int boxY, boxH;  // game 1: resting place of the box behind the moon phase
static int healStep, healMsg;
static int optEnc, optExp, optMoney, optMag;   // difficulty, see modern.inc
static int dbgDo, dbgPos, dbgMap, dbgDir, dbgFoe, dbgFree, dbgOver, dbgBack, dbgMX, dbgSet;   // debug.inc
static int ifBox, ifWas, ifWas0, ifWas1, ifWas2, ifIs0, ifIs1, ifIs2, ifKin0, ifKin1, ifKin2;   // demons of SMT if... as parents (extra.inc)
static int optCoin, visBuyA, visBuyB;   // 3DS Play Coins: 1 the casinos take them, 2 passed Visionary Items cost them; the items bought (visBuyA the first 24)
static int optVis;   // the Visionary Items: game 2's Repair Garage is there to mend them
static int optWild, optIf, ifMade, ifFor, ifMade1, ifFor1, ifMade2, ifFor2, ifStep, ifJoin;   // the demons of SMT if... can be had; the one a fusion makes and whose place it takes; a step brought enemies
static int optGba, joinBig;   // extra.inc: the demons of the GBA version can be had; the number above FF of a demon that joins
static int optBook, hallAsk, hallFrom, hallLines;   // hall.inc: the compendium is on, it was asked for at a fusion master, the menu it was slipped into
static int optSkill, skillAsk, skillNew, skillCount;   // skill.inc: the option is on, how far the question is, the demon being made, skills to choose from
static int again, topMenu, rolled;             // battle: repeating, first menu open, second throw used
static int walkFrame;                           // last frame the player could walk about
static int inFight, foeCount;                 // book.inc: game 1 is in a battle, kinds of enemies seen in it
static int memUsed, memOpen, memId, memPlace, memLen, memCmd, memTalk, memStamp;   // memory.inc: bytes used, a talk is being kept, its number and place, its length, the command being run, when the last one ended, changes so far
static int visNew, visNewB, visWait;   // memory.inc: the Visionary Items just found, frames since the hero was there
static int flatRow, viewMode;   // video.inc: this line belongs to the panel under a view, the mode of the view
static int barOpt, splitOpt, splitOn, splitRow;   // sharp.inc: the option; the pieces of the view go to planes of their own; and in this row
static int sceneFlash, sceneFlashLeft, sceneSteps, sceneStay, sceneCut, sceneStayX, sceneStayY, sceneOpt, sceneOn, sceneBusy, sceneBuilt, sceneOdd, sceneRow;   // scene.inc: the option (2: every area), the corridor is left out for the 3D view (2: all of it), frames left of a picture in between, the game drew a view, frames something has been over it, the line being drawn is part of it
static int lineLeft;   // time units until the next scanline
static int vramOk, wasObj, objOnly;   // video.inc, flip: the line's tiles are as they were, the sum of its sprites before, nothing but sprites or colours has changed
static int spcOwe, dspOwe;   // time the sound chip and samples the mixer are behind: see spcCatch and dspFlush
static int idleDirty, idleOn, idleCy, idleA, idleX, idleY, idleS, idleP, idleN;   // the sound program's waiting round: see spcIdle
static int spcExtra, spcHold, portNew;   // spcHold: driver address that must not run before the game writes port 0
static int hdmaEn, bgLatch, idlePC, idleVar, sramDirty, smpT;
static int iplState, iplAddr, iplIdx, iplPend, dspAddr;

// ---- SPC700 ----
static int sr(int a) {
    a = a & 0xFFFF;
    if (a >= 0xF0 && a < 0x100) {
        if (a == 0xF2) return dspAddr;
        if (a == 0xF3) { dspFlush(); idleDirty = 1; return dsp[dspAddr & 127]; }
        if (a >= 0xF4 && a <= 0xF7) return toSpc[a - 0xF4];
        if (a >= 0xFD) { int v = tOut[a - 0xFD]; tOut[a - 0xFD] = 0; if (v != 0) idleDirty = 1; return v; }
        if (a == 0xF0 || a == 0xF1 || a >= 0xFA) return 0;
    }
    return aram[a];
}
static void sw(int a, int v) {
    a = a & 0xFFFF; v = v & 255;
    if (a >= 0xF0 && a < 0x100) {
        if (a == 0xF1) {
            for (int i = 0; i < 3; i++) if ((v >> i & 1) != 0 && (tCtl >> i & 1) == 0) { tCnt[i] = 0; tOut[i] = 0; }
            if (tCtl != v) idleDirty = 1; tCtl = v;
            if (((v & 16) != 0 && (toSpc[0] | toSpc[1]) != 0) || ((v & 32) != 0 && (toSpc[2] | toSpc[3]) != 0)) idleDirty = 1;
            if ((v & 16) != 0) { toSpc[0] = 0; toSpc[1] = 0; }
            if ((v & 32) != 0) { toSpc[2] = 0; toSpc[3] = 0; }
        }
        else if (a == 0xF2) { if (dspAddr != v) idleDirty = 1; dspAddr = v; }
        else if (a == 0xF3) { if (dspAddr < 128) dspWrite(dspAddr, v); }
        else if (a >= 0xF4 && a <= 0xF7) { if (a == 0xF5 && v == 0xEE) portNew = 0; toCpu[a - 0xF4] = v; return; }
        else if (a >= 0xFA && a <= 0xFC) tDiv[a - 0xFA] = v;
    }
    if (aram[a] == v) return;
    if (a >= 0x200) dspFlush();   // sounds and the echo are never below that
    if (a != 0xBD) idleDirty = 1;
    aram[a] = (u8)v;
}
static int sFetch() { int v = aram[sPC]; sPC = (sPC + 1) & 0xFFFF; return v; }
static int sFetch16() { int v = sFetch(); return v | sFetch() << 8; }
static int sDp(int a) { return sPg << 8 | (a & 255); }
static int sDp16(int a) { return sr(sDp(a)) | sr(sDp(a + 1)) << 8; }
static void sNZ(int v) { sN = v >> 7 & 1; sZ = (v & 255) == 0 ? 1 : 0; }
static void sPush(int v) { aram[0x100 + sS] = (u8)v; sS = (sS - 1) & 255; }
static int sPop() { sS = (sS + 1) & 255; return aram[0x100 + sS]; }
static int sPsw() { return sN << 7 | sV << 6 | sPg << 5 | sB << 4 | sH << 3 | sI << 2 | sZ << 1 | sC; }
static void sSetPsw(int v) { sN = v >> 7 & 1; sV = v >> 6 & 1; sPg = v >> 5 & 1; sB = v >> 4 & 1; sH = v >> 3 & 1; sI = v >> 2 & 1; sZ = v >> 1 & 1; sC = v & 1; }
static int sAdc(int a, int b) {
    int r = a + b + sC; sH = ((a ^ b ^ r) >> 4) & 1; sV = ((~(a ^ b) & (a ^ r)) >> 7) & 1; sC = r > 255 ? 1 : 0; r = r & 255; sNZ(r); return r;
}
static void sCmp(int a, int b) { int r = a - b; sC = r >= 0 ? 1 : 0; sNZ(r & 255); }
static int sAlu(int k, int a, int b) {
    if (k == 0) { a = a | b; sNZ(a); return a; }
    if (k == 1) { a = a & b; sNZ(a); return a; }
    if (k == 2) { a = a ^ b; sNZ(a); return a; }
    if (k == 3) { sCmp(a, b); return a; }
    if (k == 4) return sAdc(a, b);
    return sAdc(a, b ^ 255);
}
static int sShift(int k, int v) {
    int c = sC;
    if (k == 0) { sC = v >> 7; v = v << 1 & 255; }
    else if (k == 1) { sC = v >> 7; v = (v << 1 | c) & 255; }
    else if (k == 2) { sC = v & 1; v = v >> 1; }
    else if (k == 3) { sC = v & 1; v = v >> 1 | c << 7; }
    else if (k == 4) v = (v - 1) & 255;
    else v = (v + 1) & 255;
    sNZ(v); return v;
}
static void sBr(int take) { int o = sFetch(); if (o > 127) o -= 256; if (take != 0) { sPC = (sPC + o) & 0xFFFF; spcExtra = 2; } }
static int sEa(int op) {
    int c = op & 0x1F;
    if (c == 0x04) return sDp(sFetch());
    if (c == 0x05) return sFetch16();
    if (c == 0x06) return sDp(sX);
    if (c == 0x07) return sDp16(sFetch() + sX);
    if (c == 0x14) return sDp(sFetch() + sX);
    if (c == 0x15) return (sFetch16() + sX) & 0xFFFF;
    if (c == 0x16) return (sFetch16() + sY) & 0xFFFF;
    return (sDp16(sFetch()) + sY) & 0xFFFF;
}
static void spcOp() {
    int op = sFetch(), lo = op & 15, hi = op >> 4, odd = hi & 1, k = op >> 5, a, b, v, w;
    if (lo == 0) {
        if (odd == 1) {
            v = k == 0 || k == 1 ? sN : k == 2 || k == 3 ? sV : k == 4 || k == 5 ? sC : sZ;
            sBr(v == (k == 6 || (k < 6 && (k & 1) == 0) ? 0 : 1) ? 1 : 0); return;
        }
        if (op == 0x20) sPg = 0; else if (op == 0x40) sPg = 1; else if (op == 0x60) sC = 0; else if (op == 0x80) sC = 1;
        else if (op == 0xA0) sI = 1; else if (op == 0xC0) sI = 0; else if (op == 0xE0) { sV = 0; sH = 0; }
        return;
    }
    if (lo == 1) { sPush(sPC >> 8); sPush(sPC & 255); a = 0xFFDE - hi * 2; sPC = sr(a) | sr(a + 1) << 8; return; }
    if (lo == 2) { a = sDp(sFetch()); v = sr(a); sw(a, odd == 0 ? v | 1 << k : v & ~(1 << k)); return; }
    if (lo == 3) { v = sr(sDp(sFetch())) >> k & 1; sBr(v != odd ? 1 : 0); return; }
    if (lo >= 4 && lo <= 7) {
        a = sEa(op);
        if (hi < 12) sA = sAlu(k, sA, sr(a)); else if (hi < 14) sw(a, sA); else { sA = sr(a); sNZ(sA); }
        return;
    }
    if (hi < 12 && lo == 8) {
        if (odd == 0) { sA = sAlu(k, sA, sFetch()); return; }
        b = sFetch(); a = sDp(sFetch()); v = sAlu(k, sr(a), b); if (k != 3) sw(a, v); return;
    }
    if (hi < 12 && lo == 9) {
        if (odd == 0) { b = sr(sDp(sFetch())); a = sDp(sFetch()); } else { b = sr(sDp(sY)); a = sDp(sX); }
        v = sAlu(k, sr(a), b); if (k != 3) sw(a, v); return;
    }
    if (lo == 10 && odd == 0) {
        a = sFetch16(); b = a >> 13; a = a & 0x1FFF; v = sr(a); w = v >> b & 1;
        if (k == 0) sC = sC | w; else if (k == 1) sC = sC | (w ^ 1); else if (k == 2) sC = sC & w; else if (k == 3) sC = sC & (w ^ 1);
        else if (k == 4) sC = sC ^ w; else if (k == 5) sC = w; else if (k == 6) sw(a, (v & ~(1 << b)) | sC << b); else sw(a, v ^ 1 << b);
        return;
    }
    if ((lo == 11 || lo == 12) && hi < 12) {
        if (lo == 12 && odd == 1) { sA = sShift(k, sA); return; }
        a = lo == 12 ? sFetch16() : odd == 1 ? sDp(sFetch() + sX) : sDp(sFetch());
        sw(a, sShift(k, sr(a))); return;
    }
    switch (op) {
        case 0x1A: case 0x3A: a = sFetch(); v = (sDp16(a) + (op == 0x1A ? -1 : 1)) & 0xFFFF; sw(sDp(a), v); sw(sDp(a + 1), v >> 8); sN = v >> 15; sZ = v == 0 ? 1 : 0; break;
        case 0x5A: v = (sY << 8 | sA) - sDp16(sFetch()); sC = v >= 0 ? 1 : 0; v = v & 0xFFFF; sN = v >> 15; sZ = v == 0 ? 1 : 0; break;
        case 0x7A: case 0x9A: v = sDp16(sFetch()); if (op == 0x9A) { v = v ^ 0xFFFF; sC = 1; } else sC = 0; sA = sAdc(sA, v & 255); sY = sAdc(sY, v >> 8); sZ = (sA | sY) == 0 ? 1 : 0; break;
        case 0xBA: v = sDp16(sFetch()); sA = v & 255; sY = v >> 8; sN = v >> 15; sZ = v == 0 ? 1 : 0; break;
        case 0xDA: a = sFetch(); sw(sDp(a), sA); sw(sDp(a + 1), sY); break;
        case 0xFA: b = sr(sDp(sFetch())); sw(sDp(sFetch()), b); break;
        case 0xCB: sw(sDp(sFetch()), sY); break;
        case 0xDB: sw(sDp(sFetch() + sX), sY); break;
        case 0xEB: sY = sr(sDp(sFetch())); sNZ(sY); break;
        case 0xFB: sY = sr(sDp(sFetch() + sX)); sNZ(sY); break;
        case 0xCC: sw(sFetch16(), sY); break;
        case 0xEC: sY = sr(sFetch16()); sNZ(sY); break;
        case 0xDC: sY = (sY - 1) & 255; sNZ(sY); break;
        case 0xFC: sY = (sY + 1) & 255; sNZ(sY); break;
        case 0x1D: sX = (sX - 1) & 255; sNZ(sX); break;
        case 0x3D: sX = (sX + 1) & 255; sNZ(sX); break;
        case 0x0D: sPush(sPsw()); break;
        case 0x2D: sPush(sA); break;
        case 0x4D: sPush(sX); break;
        case 0x6D: sPush(sY); break;
        case 0x8E: sSetPsw(sPop()); break;
        case 0xAE: sA = sPop(); break;
        case 0xCE: sX = sPop(); break;
        case 0xEE: sY = sPop(); break;
        case 0x5D: sX = sA; sNZ(sX); break;
        case 0x7D: sA = sX; sNZ(sA); break;
        case 0x9D: sX = sS; sNZ(sX); break;
        case 0xBD: sS = sX; break;
        case 0xDD: sA = sY; sNZ(sA); break;
        case 0xFD: sY = sA; sNZ(sY); break;
        case 0x8D: sY = sFetch(); sNZ(sY); break;
        case 0xCD: sX = sFetch(); sNZ(sX); break;
        case 0xAD: sCmp(sY, sFetch()); break;
        case 0xC8: sCmp(sX, sFetch()); break;
        case 0x1E: sCmp(sX, sr(sFetch16())); break;
        case 0x3E: sCmp(sX, sr(sDp(sFetch()))); break;
        case 0x5E: sCmp(sY, sr(sFetch16())); break;
        case 0x7E: sCmp(sY, sr(sDp(sFetch()))); break;
        case 0xED: sC = sC ^ 1; break;
        case 0x0E: case 0x4E: a = sFetch16(); v = sr(a); sNZ((sA - v) & 255); sw(a, op == 0x0E ? v | sA : v & ~sA); break;
        case 0x2E: v = sr(sDp(sFetch())); sBr(v != sA ? 1 : 0); break;
        case 0xDE: v = sr(sDp(sFetch() + sX)); sBr(v != sA ? 1 : 0); break;
        case 0x6E: a = sDp(sFetch()); v = (sr(a) - 1) & 255; sw(a, v); sBr(v != 0 ? 1 : 0); break;
        case 0xFE: sY = (sY - 1) & 255; sBr(sY != 0 ? 1 : 0); break;
        case 0x9E:
            v = sY << 8 | sA; sV = sY >= sX ? 1 : 0; sH = (sY & 15) >= (sX & 15) ? 1 : 0;
            if (sY < sX << 1) { sA = v / sX; sY = v % sX; }
            else { w = v - (sX << 9); sA = 255 - w / (256 - sX); sY = sX + w % (256 - sX); }
            sA = sA & 255; sY = sY & 255; sNZ(sA); break;
        case 0xCF: v = sY * sA; sA = v & 255; sY = v >> 8; sNZ(sY); break;
        case 0x9F: sA = (sA >> 4 | sA << 4) & 255; sNZ(sA); break;
        case 0xDF: if (sC != 0 || sA > 0x99) { sA += 0x60; sC = 1; } if (sH != 0 || (sA & 15) > 9) sA += 6; sA = sA & 255; sNZ(sA); break;
        case 0xBE: if (sC == 0 || sA > 0x99) { sA -= 0x60; sC = 0; } if (sH == 0 || (sA & 15) > 9) sA -= 6; sA = sA & 255; sNZ(sA); break;
        case 0x2F: sBr(1); break;
        case 0x5F: sPC = sFetch16(); break;
        case 0x1F: a = sFetch16() + sX; sPC = sr(a) | sr(a + 1) << 8; break;
        case 0x3F: a = sFetch16(); sPush(sPC >> 8); sPush(sPC & 255); sPC = a; break;
        case 0x4F: a = sFetch(); sPush(sPC >> 8); sPush(sPC & 255); sPC = 0xFF00 | a; break;
        case 0x6F: v = sPop(); sPC = v | sPop() << 8; break;
        case 0x7F: sSetPsw(sPop()); v = sPop(); sPC = v | sPop() << 8; break;
        case 0x8F: b = sFetch(); sw(sDp(sFetch()), b); break;
        case 0xAF: sw(sDp(sX), sA); sX = (sX + 1) & 255; break;
        case 0xBF: sA = sr(sDp(sX)); sX = (sX + 1) & 255; sNZ(sA); break;
        case 0xC9: sw(sFetch16(), sX); break;
        case 0xD8: sw(sDp(sFetch()), sX); break;
        case 0xD9: sw(sDp(sFetch() + sY), sX); break;
        case 0xE8: sA = sFetch(); sNZ(sA); break;
        case 0xE9: sX = sr(sFetch16()); sNZ(sX); break;
        case 0xF8: sX = sr(sDp(sFetch())); sNZ(sX); break;
        case 0xF9: sX = sr(sDp(sFetch() + sY)); sNZ(sX); break;
        default: sBad = op | 0x100; sRun = 0; break;
    }
}
// Stand-in for the console's boot program: accepts uploads through the ports, then starts the driver.
static void iplStep() {
    if (iplPend == 0 || iplState == 2) return;
    iplPend = 0;
    int p = toSpc[0];
    if (iplState == 0) { if (p != 0xCC) return; }
    else if (p == (iplIdx & 255)) { aram[(iplAddr + iplIdx) & 0xFFFF] = (u8)toSpc[1]; iplIdx++; toCpu[0] = p; return; }
    iplAddr = toSpc[2] | toSpc[3] << 8; iplIdx = 0; iplState = 1; toCpu[0] = p;
    if (toSpc[1] == 0) { iplState = 2; sRun = 1; sPC = iplAddr; sS = 0xEF; sA = 0; sX = 0; sY = 0; sPg = 0; }
}
// The sound program waits for commands in a round that begins with INC $BD, MOV A,$BD and posts that number in port 0. When a round has
// left everything else as it was, the next ones will too, until a timer ticks: as many as fit are done at once.
static void spcIdle() {
    int p = sPsw(), i, n, cy = idleCy, same = idleOn != 0 && idleDirty == 0 && sA == idleA && sX == idleX && sY == idleY && sS == idleS && p == idleP && sPC == idleOn && aram[0xBD] == ((idleN + 1) & 255) && toCpu[0] == aram[0xBD] && cy > 0 ? 1 : 0;
    if (same != 0 && (tOut[0] | tOut[1] | tOut[2]) == 0) {
        n = sDebt / (cy * 1000);
        for (i = 0; i < 3; i++) if ((tCtl >> i & 1) != 0) {
            int per = i == 2 ? 16 : 128, left = (tDiv[i] == 0 ? 256 : tDiv[i]) - tCnt[i] - 1, k = ((left < 0 ? 0 : left) * per + per - tPre[i] - 1) / cy;
            if (k < n) n = k;
        }
        if (n > 0) {
            int all = n * cy; sDebt -= all * 1000; smpT += all; dspOwe += smpT >> 5; smpT = smpT & 31;
            for (i = 0; i < 3; i++) { int t = tPre[i] + all, sh = i == 2 ? 4 : 7; tPre[i] = t & ((1 << sh) - 1); if ((tCtl >> i & 1) != 0) tCnt[i] += t >> sh; }
            aram[0xBD] = (u8)(aram[0xBD] + n); toCpu[0] = aram[0xBD];
        }
    }
    idleOn = sPC; idleDirty = 0; idleCy = 0; idleA = sA; idleX = sX; idleY = sY; idleS = sS; idleP = p; idleN = aram[0xBD];
}
static void spcRun(int dt) {
    if (sRun == 0) { iplStep(); return; }
    sDebt += dt * 2326; idleOn = 0;
    while (sDebt > 0 && sRun != 0) {
        int cy = 4, op = aram[sPC];
        if (op == 0xAB && sPg == 0 && aram[sPC + 1 & 65535] == 0xBD && aram[sPC + 2 & 65535] == 0xE4) { spcIdle(); if (sDebt <= 0) break; }
        if (sPC != spcHold || portNew != 0 || op != 0xE5) { spcExtra = 0; cy = spcCyc[op]; spcOp(); cy += spcExtra; }
        sDebt -= cy * 1000; idleCy += cy; smpT += cy; if (smpT >= 32) { smpT -= 32; dspOwe++; if (dsp[0x6D] < 2 && (dsp[0x6C] & 32) == 0) dspFlush(); }
        tPre[0] += cy; tPre[1] += cy; tPre[2] += cy;   // all three run from the same clock, so nothing can be due between two ticks of the third
        if (tPre[2] >= 16) for (int i = 0; i < 3; i++) {
            int per = i == 2 ? 16 : 128;
            if (tPre[i] >= per) {
                tPre[i] -= per;
                if ((tCtl >> i & 1) != 0) { tCnt[i]++; if (tCnt[i] >= (tDiv[i] == 0 ? 256 : tDiv[i])) { tCnt[i] = 0; tOut[i] = (tOut[i] + 1) & 15; } }
            }
        }
    }
}
// Nobody sees what the sound chip does between two looks at its ports, so it runs in long stretches: up to each look, and to the end of each frame.
static void spcCatch() { int n = spcOwe; spcOwe = 0; if (n > 0) spcRun(n); }

// ---- Video timing and bus ----
static int gapEnd;     // the game has just seen the gap between two lines ($4212): what it sets now, all of it, counts from the next line on
static int irqAt;      // when the line began that the last interrupt by line was for
static void advance() {
    int line, step;
    while (lastT < T) {
        step = T - lastT; if (step > lineLeft) step = lineLeft;
        if (sRun == 0) spcRun(step); else spcOwe += step; lastT += step; lineLeft -= step;
        line = lineNo;
        if (lineLeft == 0) { lineLeft = 28; line = lineNo == 261 ? 0 : lineNo + 1; }
        if (line != lineNo) {
            lineNo = line;
            if (line == 225) { nmiFlag = 1; if ((nmiEn & 128) != 0) nmiPend = 1; }
            if (line == 0) { nmiFlag = 0; frameNo++; spcCatch(); dspFlush(); frameHook(); }
            lineHook(line);
            int m = nmiEn >> 4 & 3;
            if (m == 1 || (m >= 2 && line == vtime)) { irqFlag = 1; irqAt = lastT; if (m >= 2 && fI == 0) return; }   // the clock stops here, for lateIrq
        }
    }
}
static int romRead(int b, int p) { int o = (b & 0x7F) << 15 | (p & 0x7FFF); return o < romSize ? rom[o] : rom[o % romSize]; }
static int vmMap(int a) {
    int m = vmInc >> 2 & 3;
    if (m == 1) a = (a & 0xFF00) | (a & 0x1F) << 3 | (a >> 5 & 7);
    else if (m == 2) a = (a & 0xFE00) | (a & 0x3F) << 3 | (a >> 6 & 7);
    else if (m == 3) a = (a & 0xFC00) | (a & 0x7F) << 3 | (a >> 7 & 7);
    return (a & 0x7FFF) << 1;
}
static void vmStep(int high) { if ((vmInc >> 7 & 1) == high) vmAddr = (vmAddr + ((vmInc & 3) == 0 ? 1 : (vmInc & 3) == 1 ? 32 : 128)) & 0xFFFF; }
static void vramSaw(int a) { picGen++; vramNew = 1; vramFine[a >> 5] = vramEpoch; vramMask[(vramEpoch & 31) * 8 + (a >> 13)] |= 1 << (a >> 8 & 31); }   // to be called after every change of video memory
static void vmFill() { int a = vmMap(vmAddr); vmLatch = vram[a] | vram[a + 1] << 8; }
static int ioRead(int p) {
    int v;
    if (p >= 0x2140 && p < 0x2180) { advance(); spcCatch(); iplStep(); return toCpu[p & 3]; }
    switch (p) {
        case 0x2134: return mpy & 255;
        case 0x2135: return mpy >> 8 & 255;
        case 0x2136: return mpy >> 16 & 255;
        case 0x2138: v = oamAddr < 512 ? oam[oamAddr] : oam[512 + (oamAddr & 31)]; oamAddr = (oamAddr + 1) & 1023; return v;
        case 0x2139: v = vmLatch & 255; if (vmInc < 128) { vmFill(); vmStep(0); } return v;
        case 0x213A: v = vmLatch >> 8; if (vmInc >= 128) { vmFill(); vmStep(1); } return v;
        case 0x213B: v = cgram[cgAddr]; cgAddr = (cgAddr + 1) & 511; return v;
        case 0x213C: advance(); return (28 - lineLeft) * 9;
        case 0x213D: advance(); return lineNo & 255;
        case 0x213E: return 1;
        case 0x213F: return 2;
        case 0x2180: v = wram[wmAddr]; wmAddr = (wmAddr + 1) & 0x1FFFF; return v;
        case 0x4210: advance(); v = nmiFlag << 7 | 2; nmiFlag = 0; return v;
        case 0x4211: advance(); v = irqFlag << 7; irqFlag = 0; return v;
        case 0x4212: advance(); if (lineLeft <= 6 && lineNo < 224) gapEnd = T + 24; return (lineNo >= 225 ? 128 : 0) | (lineLeft <= 6 ? 64 : 0) | (lineNo >= 225 && lineNo < 228 ? 1 : 0);
        case 0x4214: return quot & 255;
        case 0x4215: return quot >> 8;
        case 0x4216: return prod & 255;
        case 0x4217: return prod >> 8;
        case 0x4218: return pad & 255;
        case 0x4219: return pad >> 8;
        default: break;
    }
    if (p >= 0x4300 && p < 0x4380) return dma[p & 127];
    return 0;
}
static int r8(int a) {
    int b = a >> 16 & 255, p = a & 0xFFFF;
    if (b == 0x7E || b == 0x7F) return wram[a & 0x1FFFF];
    if (p >= 0x8000) return romRead(b, p);
    if ((b & 0x40) != 0) return (b & 0x7F) >= 0x70 ? sram[p & 0x1FFF] : romRead(b, p);
    if (p < 0x2000) return wram[p];
    return ioRead(p);
}
static void scrollH(int n, int v) { hofs[n] = v << 8 | (bgLatch & 248) | (hofs[n] >> 8 & 7); bgLatch = v; }
static void palSet(int i) { int c = cgram[i * 2] | cgram[i * 2 + 1] << 8, n = (c & 31) << 11 | (c >> 5 & 31) << 6 | (c >> 10 & 31) << 1 | 1; if (n != pal[i]) { palHash[i >> 4] += (n - pal[i]) * ((i & 15) * 1640531527 | 1); pal[i] = n; palStamp[i >> 4] = ++palClock; } }
static void coldata(int v) { int l = v & 31, c = fixedCol[0]; if ((v & 32) != 0) c = (c & ~(31 << 11)) | l << 11; if ((v & 64) != 0) c = (c & ~(31 << 6)) | l << 6; if ((v & 128) != 0) c = (c & ~(31 << 1)) | l << 1; fixedCol[0] = c; }
static void ppuRaw(int p, int v) {
    int a;
    switch (p) {
        case 0x2102: oamAddr = ((ppu[3] & 1) << 8 | v) << 1; break;
        case 0x2103: oamAddr = ((v & 1) << 8 | ppu[2]) << 1; break;
        case 0x2104:
            if (oamAddr >= 512) { if (oam[512 + (oamAddr & 31)] != v) { picGen++; oamGen++; } oam[512 + (oamAddr & 31)] = (u8)v; }
            else if ((oamAddr & 1) == 0) oamLatch = v;
            else { if (oam[oamAddr - 1] != oamLatch || oam[oamAddr] != v) { picGen++; oamGen++; } oam[oamAddr - 1] = (u8)oamLatch; oam[oamAddr] = (u8)v; }
            oamAddr = (oamAddr + 1) & 1023; break;
        case 0x2115: vmInc = v; break;
        case 0x2116: vmAddr = (vmAddr & 0xFF00) | v; vmFill(); break;
        case 0x2117: vmAddr = (vmAddr & 255) | v << 8; vmFill(); break;
        case 0x2118: a = vmMap(vmAddr); if (vram[a] != v) { vram[a] = (u8)v; vramSaw(a); } vmStep(0); break;
        case 0x2119: a = vmMap(vmAddr) + 1; if (vram[a] != v) { vram[a] = (u8)v; vramSaw(a); } vmStep(1); break;
        case 0x210D: m7r[6] = v << 8 | m7latch; m7latch = v; scrollH(0, v); break;
        case 0x210F: scrollH(1, v); break;
        case 0x2111: scrollH(2, v); break;
        case 0x2113: scrollH(3, v); break;
        case 0x210E: m7r[7] = v << 8 | m7latch; m7latch = v; vofs[0] = v << 8 | bgLatch; bgLatch = v; break;
        case 0x2110: case 0x2112: case 0x2114: vofs[(p - 0x210E) >> 1] = v << 8 | bgLatch; bgLatch = v; break;
        case 0x211B: m7a = v << 8 | m7latch; m7r[0] = m7a; m7latch = v; break;
        case 0x211D: case 0x211E: case 0x211F: case 0x2120: m7r[p - 0x211B] = v << 8 | m7latch; m7latch = v; break;
        case 0x211C: a = m7a > 32767 ? m7a - 65536 : m7a; m7r[1] = v << 8 | m7latch; mpy = a * (v > 127 ? v - 256 : v); m7latch = v; break;
        case 0x2121: cgAddr = v << 1; break;
        case 0x2132: coldata(v); break;
        case 0x2122: if ((cgAddr & 1) == 0) cgLatch = v; else { cgram[cgAddr - 1] = (u8)cgLatch; cgram[cgAddr] = (u8)(v & 127); palSet(cgAddr >> 1); } cgAddr = (cgAddr + 1) & 511; break;
        case 0x2180: wram[wmAddr] = (u8)v; wmAddr = (wmAddr + 1) & 0x1FFFF; break;
        case 0x2181: wmAddr = (wmAddr & 0x1FF00) | v; break;
        case 0x2182: wmAddr = (wmAddr & 0x100FF) | v << 8; break;
        case 0x2183: wmAddr = (wmAddr & 0xFFFF) | (v & 1) << 16; break;
        default: break;
    }
    if (p < 0x2140) ppu[p & 63] = (u8)v;
    else if (p < 0x2180) { advance(); spcCatch(); if ((p & 3) == 0) iplStep(); toSpc[p & 3] = v; if ((p & 3) == 0) { iplPend = 1; portNew = 1; } }
}
static void ppuWrite(int p, int v) { if (p < 0x2134 && (gapEnd <= T || gapEnd > T + 24)) advance(); ppuRaw(p, v); }
static void dmaRun(int mask) {
    for (int c = 0; c < 8; c++) {
        if ((mask >> c & 1) == 0) continue;
        int r = c * 16, ctl = dma[r], port = dma[r + 1], src = dma[r + 2] | dma[r + 3] << 8, bank = dma[r + 4] << 16;
        int n = dma[r + 5] | dma[r + 6] << 8, mode = ctl & 7, i = 0, off;
        if (n == 0) n = 65536;
        while (n > 0) {
            if (i == 2 && n > 63 && mode == 1 && port == 0x18 && (ctl & 0x98) == 0 && vmInc == 128) {   // graphics as a block; the first two bytes have gone the long way, which has brought the time up to date
                int k = n & ~1, at = (vmAddr & 0x7FFF) << 1, b = bank >> 16, from = -1, kind = 0;
                if (src + k <= 65536 && at + k <= 65536) {
                    if (b == 0x7E || b == 0x7F) from = (bank | src) & 0x1FFFF;
                    else if (src >= 0x8000) { from = (b & 0x7F) << 15 | (src & 0x7FFF); kind = 1; if (from + k > romSize) from = -1; }
                }
                if (from >= 0) {
                    vramBlock(at, kind, from, k); ppu[0x18] = vram[at + k - 2]; ppu[0x19] = vram[at + k - 1];
                    vmAddr = (vmAddr + (k >> 1)) & 0xFFFF; src = (src + k) & 0xFFFF; i += k; n -= k; continue;
                }
            }
            off = mode == 0 || mode == 2 || mode == 6 ? 0 : mode == 1 || mode == 5 ? i & 1 : mode == 4 ? i & 3 : i >> 1 & 1;
            if ((ctl & 128) == 0) ppuWrite(0x2100 + ((port + off) & 255), r8(bank | src));
            else { int v = ioRead(0x2100 + ((port + off) & 255)); if (bank == 0x7E0000 || bank == 0x7F0000) wram[(bank | src) & 0x1FFFF] = (u8)v; else if (src < 0x2000) wram[src] = (u8)v; }
            if ((ctl & 8) == 0) src = (src + ((ctl & 16) != 0 ? -1 : 1)) & 0xFFFF;
            i++; n--;
        }
        dma[r + 2] = (u8)src; dma[r + 3] = (u8)(src >> 8); dma[r + 5] = 0; dma[r + 6] = 0;
    }
}
static void ioWrite(int p, int v) {
    if (p >= 0x2100 && p < 0x2200) { ppuWrite(p, v); return; }
    if (p >= 0x4300 && p < 0x4380) { dma[p & 127] = (u8)v; return; }
    switch (p) {
        case 0x4200: advance(); if ((v & 128) != 0 && (nmiEn & 128) == 0 && nmiFlag != 0) nmiPend = 1; nmiEn = v; if ((v & 48) == 0) irqFlag = 0; break;
        case 0x4202: mulA = v; break;
        case 0x4203: prod = mulA * v; break;
        case 0x4204: divA = (divA & 0xFF00) | v; break;
        case 0x4205: divA = (divA & 255) | v << 8; break;
        case 0x4206: if (v == 0) { quot = 0xFFFF; prod = divA; } else { quot = divA / v; prod = divA % v; } break;
        case 0x4207: htime = (htime & 256) | v; break;
        case 0x4208: htime = (htime & 255) | (v & 1) << 8; break;
        case 0x4209: vtime = (vtime & 256) | v; break;
        case 0x420A: vtime = (vtime & 255) | (v & 1) << 8; break;
        case 0x420B: dmaRun(v); break;
        case 0x420C: advance(); hdmaEn = v; break;
        default: break;
    }
}
static void w8(int a, int v) {
    int b = a >> 16 & 255, p = a & 0xFFFF;
    v = v & 255;
    if (b == 0x7E || b == 0x7F) { wram[a & 0x1FFFF] = (u8)v; return; }
    if (p >= 0x8000) return;
    if ((b & 0x40) != 0) { if ((b & 0x7F) >= 0x70) { if (sram[p & 0x1FFF] != v) sramDirty = 1; sram[p & 0x1FFF] = (u8)v; } return; }
    if (p < 0x2000) wram[p] = (u8)v; else ioWrite(p, v);
}
// Game 2's list of demon stats ends with its bank, at number 154. The rows of ours beyond that are at $4F:8900; every one of the game's 96 reads comes through here.
static int statAt(int off) { return X < 0x2AA0 || X >= 0x2BE0 ? 0x19D552 + off + X : 0x4F8900 + off + X - 0x2AA0; }
// The same for game 1: its lists of stats (24 bytes each) and of pictures (8) are followed by other things. Ours are at $3E:A900 and $3E:ABC0 (tools/smtif/pack.cs).
static int statOne(int off) { return X < 0x1EA8 || X >= 0x2130 ? 0x7CBFA + off + X : X >= 0x20D0 ? 0x3EAD80 + off + X - 0x20D0 : 0x3EA900 + off + X - 0x1EA8; }
static int picOne(int off, int i) { return i < 0xA38 || i >= 0xB10 ? 0x7C14F + off + i : 0x3EABC0 + off + i - 0xA38; }
static int r16(int a) { int v = r8(a); return v | r8((a + 1) & 0xFFFFFF) << 8; }
static void w16(int a, int v) { w8(a, v & 255); w8((a + 1) & 0xFFFFFF, v >> 8); }
static int r24(int a) { int v = r16(a); return v | r8((a + 2) & 0xFFFFFF) << 16; }

// ---- Helpers used only by recompiled code ----
static void nz8(int v) { fN = v >> 7 & 1; fZ = (v & 255) == 0 ? 1 : 0; }
static void nz16(int v) { fN = v >> 15 & 1; fZ = (v & 0xFFFF) == 0 ? 1 : 0; }
static void push8(int v) { wram[S] = (u8)v; S = (S - 1) & 0xFFFF; }
static void push16(int v) { push8(v >> 8 & 255); push8(v & 255); }
static int pop8() { S = (S + 1) & 0xFFFF; return wram[S]; }
static int pop16() { int v = pop8(); return v | pop8() << 8; }
static int getP() { return fN << 7 | fV << 6 | MX << 4 | fD << 3 | fI << 2 | fZ << 1 | fC; }
static void setP(int v) {
    fN = v >> 7 & 1; fV = v >> 6 & 1; MX = v >> 4 & 3; fD = v >> 3 & 1; fI = v >> 2 & 1; fZ = v >> 1 & 1; fC = v & 1;
    if ((MX & 1) != 0) { X = X & 255; Y = Y & 255; }
}
static int adc(int a, int b, int bits) {
    int top = 1 << bits, r, i, d, c;
    if (fD == 0) { r = a + b + fC; fC = r >= top ? 1 : 0; }
    else {
        r = 0; c = fC;
        for (i = 0; i < bits; i += 4) { d = (a >> i & 15) + (b >> i & 15) + c; c = 0; if (i == bits - 4) fV = 0; if (d > 9) { d += 6; c = 1; } r = r | (d & 15) << i; }
        fC = c;
    }
    r = r & (top - 1); fV = ((~(a ^ b) & (a ^ r)) >> (bits - 1)) & 1; fN = r >> (bits - 1); fZ = r == 0 ? 1 : 0; return r;
}
static int sbc(int a, int b, int bits) {
    int top = 1 << bits, r, i, d, c, q = a - b - (1 - fC);
    if (fD == 0) r = q;
    else { r = 0; c = 1 - fC; for (i = 0; i < bits; i += 4) { d = (a >> i & 15) - (b >> i & 15) - c; c = 0; if (d < 0) { d += 10; c = 1; } r = r | (d & 15) << i; } }
    fC = q >= 0 ? 1 : 0; r = r & (top - 1); q = q & (top - 1);
    fV = (((a ^ b) & (a ^ q)) >> (bits - 1)) & 1; fN = r >> (bits - 1); fZ = r == 0 ? 1 : 0; return r;
}
static void cmpr(int a, int b, int bits) { int r = a - b; fC = r >= 0 ? 1 : 0; fN = r >> (bits - 1) & 1; fZ = r == 0 ? 1 : 0; }
static int shf(int k, int v, int bits) {
    int c = fC, top = bits - 1, m = (1 << bits) - 1;
    if (k == 0) { fC = v >> top & 1; v = v << 1 & m; }
    else if (k == 1) { fC = v >> top & 1; v = (v << 1 | c) & m; }
    else if (k == 2) { fC = v & 1; v = v >> 1; }
    else if (k == 3) { fC = v & 1; v = v >> 1 | c << top; }
    else if (k == 6) v = (v - 1) & m;
    else v = (v + 1) & m;
    fN = v >> top & 1; fZ = v == 0 ? 1 : 0; return v;
}
// The console takes a line interrupt in the middle of a block copy; the screen is switched there, so a long copy must not hold it up.
// Its handler takes about 16 units there; counted by ours it is 25, too late for the gap at the end of the line.
static void irqEnter() { T -= 9; push8(PC >> 16); push16(PC & 0xFFFF); push8(getP()); fI = 1; fD = 0; PC = romRead(0, 0xFFEE) | romRead(0, 0xFFEF) << 8; }
static void irqWhole() {
    int s = S, back = PC;
    irqEnter();
    while ((S != s || PC != back) && sBad == 0 && (miss == 0 || miss == 1)) {
        boundary(); dispatch();
        if (miss == 1) { miss = 0; Step(); }
    }
}
static void copyIrq() {
    if (T - lastT >= lineLeft) advance();
    if (irqFlag != 0 && fI == 0) irqWhole();
}
// A long block can end a whole line after the one the interrupt was for. The console would have broken off in the middle of it, so the handler runs as if it
// had come in time, and the rest of the block's time is added after it. Without this the edge of game 2's message window blinked.
static void lateIrq() {
    int late = T - irqAt - 4;
    if (late <= 0 || lastT != irqAt) { irqEnter(); return; }
    T -= late; irqWhole(); T += late;
}
static void blockMove(int dst, int src, int step) {
    int n = A + 1;
    DB = dst;
    while (n > 0) {
        if ((nmiEn & 48) != 0) { A = n - 1; copyIrq(); DB = dst; }
        T += 2; w8(dst << 16 | Y, r8(src << 16 | X));
        X = (X + step) & ((MX & 1) != 0 ? 255 : 0xFFFF); Y = (Y + step) & ((MX & 1) != 0 ? 255 : 0xFFFF); n--;
    }
    A = 0xFFFF;
}
static void hdLoad(int c) {
    int r = c * 16, b = dma[r + 4] << 16;
    hdCount[c] = r8(b | hdAddr[c]); hdAddr[c] = (hdAddr[c] + 1) & 65535; hdDo[c] = 1;
    if ((dma[r] & 64) != 0) { hdInd[c] = r8(b | hdAddr[c]) | r8(b | ((hdAddr[c] + 1) & 65535)) << 8; hdAddr[c] = (hdAddr[c] + 2) & 65535; }
}
// Facts about each game that the machine core needs: the main wait loop, the byte it waits on, and the sound driver's upload handshake.
static void gameFacts() {
    if (romSize == 2621440) { idlePC = 0x008236; idleVar = 0x097C; spcHold = -1; }   // game 2
    else { idlePC = 0x0081FC; idleVar = 0x0F7E; spcHold = 0x0A9A; }                    // game 1
}
static void coreReset() {
    lineLeft = 28;
    toCpu[0] = 0xAA; toCpu[1] = 0xBB; S = 0x1FF; MX = 3; E = 1; fI = 1; PC = romRead(0, 0xFFFC) | romRead(0, 0xFFFD) << 8;
}
// Game 1 hands new music to the sound program two bytes at a time and asks for the answer in a round of three steps (0C:8111): the same rounds, with
// the same time for each, but without leaving here. Ends with the answer or where the line on the screen does, so that no interrupt comes late.
static void spcWait() {
    if (nmiPend != 0 || (irqFlag != 0 && fI == 0) || iplState != 2 || sRun == 0 || (MX & 2) != 0 || (DB & 0x40) != 0) return;
    int want = r16(DB << 16 | 0xF8A), n, some = 0;
    while (PC == 0x0C8111 && T + 1 - lastT < lineLeft) {
        T++; n = T - lastT; lastT = T; lineLeft -= n; n += spcOwe; spcOwe = 0; spcRun(n);
        A = toCpu[0] | toCpu[1] << 8; T += 2; some = 1; if (A == want) PC = 0x0C8119;
    }
    if (some != 0) cmpr(A, want, 16);
}
// Called at every block boundary. Interrupts are only taken here.
static void boundary() {
    int vec = 0;
    if (lastT > 0x20000000) { T -= 0x20000000; lastT -= 0x20000000; }   // 7336 units a frame: without this the clock ran over after 292735 frames (81 minutes) and the game stood still
    // The main loop only waits for the next frame, so jump to the next scanline instead of spinning.
    if (PC == 0x0C8111 && spcHold != -1) spcWait();   // -1: game 2
    if (PC == idlePC && nmiPend == 0 && wram[idleVar] < 128) T = lastT + lineLeft;
    if (T - lastT >= lineLeft) advance();
    if (nmiPend != 0) { nmiPend = 0; vec = 0xFFEA; }
    else if (irqFlag != 0 && fI == 0) lateIrq();
    if (vec != 0) { push8(PC >> 16); push16(PC & 0xFFFF); push8(getP()); fI = 1; fD = 0; PC = romRead(0, vec) | romRead(0, vec + 1) << 8; }
    if (hookAt[PC & 0xFF] != 0 && PC >> 8 != 0x2ADD && PC >> 8 != 0x2ADE) { story(); shared(); }   // not in game 2's colour loop in battles: a thousand steps in every frame, and nothing of ours is there
}
