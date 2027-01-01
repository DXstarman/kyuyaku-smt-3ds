# usage: build_arm.sh   Compiles the core, generated/smt1.inc and generated/smt2.inc for the 3DS in parallel into build/arm/games.o.
# Deletes nothing: every output is overwritten, and only the files listed here are linked.
cd "$(dirname "$0")/../.."
N=10; O=build/arm; B=/opt/devkitpro/devkitARM/bin/arm-none-eabi; mkdir -p $O
{ echo '#pragma once'; echo 'typedef unsigned char u8; typedef unsigned short u16;'
  grep -E '^static ' core/core.inc | sed -E 's/^static ([^{]*\)) \{.*$/extern \1;/; s/^static /extern /; s/\(\);/(void);/'
  grep -E '^static u8 wram' core/platform_c.h | sed 's/^static /extern /'; } > $O/core_decl.h
parts=chunk_dispatch
# Block names get the game's number in front (g1_, g2_), because both games have code at the same addresses.
for g in 1 2; do
  for i in $(seq 0 $((N-1))); do parts="$parts g${g}_chunk$i"; done
  awk -v n=$N -v o=$O -v g=$g 'BEGIN{for(i=0;i<n;i++)print "#include \"core_decl.h\"" > (o "/g" g "_chunk" i ".c")} /^static void dispatch/{exit} /^static void b_/{f=o "/g" g "_chunk" (c++ % n) ".c"; sub(/^static void b_/,"void g" g "_")} f{print > f}' generated/smt$g.inc
  for i in $(seq 0 $((N-1))); do cat $O/g${g}_chunk$i.c; done | grep -oE '^void g[12]_[0-9A-F]+_[0-3]' | sed 's/^void //' | sort > $O/names$g.txt
done
{ echo '#include "core_decl.h"'; echo 'typedef void (*Block)(void); typedef struct { int key; Block run; } Entry;'
  for g in 1 2; do
    sed 's/.*/void &(void);/' $O/names$g.txt; echo "static const Entry all$g[] = {"; sed -E 's/g[12]_([0-9A-F]+)_([0-3])/{ 0x\1 << 2 | \2, & },/' $O/names$g.txt; echo '};'
  done
  cat <<'C'
// Open-addressed hash from (address, register widths) to block. Mostly empty, so lookups are short.
enum { SIZE = 1 << 16, SHIFT = 16 };
static int keys[SIZE]; static Block runs[SIZE];
static inline unsigned slot(int key) { return (unsigned)key * 2654435769u >> SHIFT; }
void buildTable(int game) {
    const Entry *all = game == 2 ? all2 : all1;
    unsigned count = game == 2 ? sizeof all2 / sizeof all2[0] : sizeof all1 / sizeof all1[0];
    for (unsigned i = 0; i < SIZE; i++) keys[i] = -1;
    for (unsigned i = 0; i < count; i++) {
        unsigned h = slot(all[i].key);
        while (keys[h] != -1) h = (h + 1) & (SIZE - 1);
        keys[h] = all[i].key; runs[h] = all[i].run;
    }
}
static inline Block find(int key) {
    for (unsigned h = slot(key); ; h = (h + 1) & (SIZE - 1)) { if (keys[h] == key) return runs[h]; if (keys[h] == -1) return 0; }
}
int isLeader(int key) { return find(key) != 0; }
void dispatch(void) { Block b = find(PC << 2 | MX); if (b) b(); else miss = 1; }
C
} > $O/chunk_dispatch.c
CC="$B-gcc -O2 -fwrapv -Wall -Wno-unused -Wno-parentheses -Wno-misleading-indentation -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft -I$O -Icore"
pids=; objs=; logs=
for p in $parts core_unit; do
  src=$O/$p.c; [ $p = core_unit ] && src=core/core_unit.c
  $CC -c $src -o $O/$p.o 2> $O/$p.log & pids="$pids $!"; objs="$objs $O/$p.o"; logs="$logs $O/$p.log"
done
rc=0; for p in $pids; do wait $p || rc=1; done
grep -hE 'error|warning' $logs | sed 's/^[^ ]* //' | sort | uniq -c | head -20
[ $rc = 0 ] || exit 1
# Every variable of the core, taken from the compiled file, so starting another game can never miss one.
$B-nm -S $O/core_unit.o | awk '$3 ~ /^[bBdDC]$/ { print $4, strtonum("0x" $2), $3 }' | sort > $O/vars.txt
if grep -E ' [dD]$' $O/vars.txt; then echo 'these start with a value, so clearing them would be wrong'; exit 1; fi
{ echo '#include <string.h>'; echo '#include <stdio.h>'; awk '{ print "extern char " $1 "[];" }' $O/vars.txt
  echo 'static const struct { const char *name; char *at; unsigned size; } vars[] = {'; awk '{ print "{ \"" $1 "\", " $1 ", " $2 " }," }' $O/vars.txt; echo '};'
  cat <<'C'
enum { COUNT = sizeof vars / sizeof vars[0] };
void resetCore(void) { for (int i = 0; i < COUNT; i++) memset(vars[i].at, 0, vars[i].size); }
// File: for each variable its name, a zero byte, its size (4 bytes) and its data. Returns how many were loaded.
int game_load_state(const char *path) {
    FILE *f = fopen(path, "rb"); int n = 0; if (!f) return 0;
    for (;;) {
        char name[32]; unsigned size; int c, k = 0;
        while ((c = fgetc(f)) > 0 && k < 31) name[k++] = c;
        name[k] = 0; if (c != 0 || fread(&size, 4, 1, f) != 1) break;
        for (k = 0; k < COUNT && strcmp(vars[k].name, name) != 0; k++) { }
        if (k < COUNT && vars[k].size == size) n += fread(vars[k].at, 1, size, f) == size; else fseek(f, size, SEEK_CUR);
    }
    { void game_redraw(void); game_redraw(); { void game_unhold(void); game_unhold(); } } fclose(f); return n;
}
void game_draw_anew(void); void game_redraw(void) { memset(lineState, 0xFF, 16384); game_draw_anew(); }
// Quick saves: the same format, preceded by a mark and followed by a checksum. Left out: what belongs to the app or is set up anew,
// the picture cache, and the cartridge's save memory, so that loading one never undoes a save made in the game.
static int kept(int i) {
    static const char *skip[] = { "spread", "irqAt", "lineEarly", "ownPage", "subMark", "mixHit", "idxOn", "nightFor", "nightPad", "nightOver", "lineFew", "sceneFull", "sceneGen", "sceneApart", "plainTag", "plainSeen", "plainIs", "ringHas", "objFrom", "objTo", "subLate", "subHid", "subTidy", "lineBack", "lineHold", "lineOwe", "heldOver", "cureList", "wrapFlow", "wrapLess", "gapEnd", "lateNews", "vramFine", "lineInk", "lineClean", "ringRow", "winKey", "mathFlat", "ringOff", "ringGen", "ringClock", "ringTag", "ringPal", "ringAt", "ringKey", "ringDep", "ringAny", "ringPix", "ringFull", "cellKey", "cellSeen", "cellObj", "cellObjAt", "cellObjSince", "cellObjSel", "cellNot", "cellBits", "cellSince", "cellFind", "sceneUses", "sceneSpotOf", "scenePalWas", "sceneShares", "sceneSpots", "sceneSpotCount", "sceneInkWas", "sceneFlashWas", "sceneLine", "sceneViewOne", "sceneWhole", "tileKept", "tileFrom", "splitDone", "underRow", "palHash", "lineHash", "lineDraws", "palOnly", "recolClock", "palKeep", "idxGood", "lineIdx", "recol", "drawGen", "oamGen", "objSeen", "objSel", "vramEpoch", "vramNew", "lineTest", "lineTests", "lineBad", "objSig", "lineObj", "pageHit", "lineDep", "lineEpoch", "vramMask", "lineOld", "rom", "rom1", "romSize", "planes", "bookSlot", "memSlot", "flatRow", "viewMode", "sceneOpt", "sceneNum", "sceneView", "sceneInk", "sceneMist", "sceneBend", "sceneSeen", "sceneHash", "sceneOn", "sceneRow", "splitOpt", "splitOn", "splitRow", "fuseKeep", "kA", "kX", "kY", "kS", "kD", "kDB", "kPC", "kMX", "kE", "kN", "kZ", "kC", "kV", "kI", "kDe", "kT", "kMul", "kDiv", "kQ", "kP", "newDemon", "fuseSteps", "fuseRandom", "hookAt", "storyOn", "sram", "sramDirty", "lineState", "lineStamp", "linePal", "pad", "skipVideo", "fallbacks",
        "sceneFlash", "sceneFlashLeft", "vOlder", "vOldest", "gauss", "idleDirty", "idleOn", "idleCy", "idleA", "idleX", "idleY", "idleS", "idleP", "idleN", "mixL", "mixR", "mixEL", "mixER", "mixN", "mixP", "lineNew", "vramOk", "wasObj", "objOnly", "altState", "altHash", "altDep", "altObj", "altPal", "altPlanes", "altEpoch", "altGood", "altPix", "altMist", "m7At", "m7Pal", "m7Row", "m7U", "m7A", "m7Sel", "m7Pic", "wildWas", "wildSay", "wildStay", "wildSeen", "wildAsk", "wildShown", "wildArt", "barOpt", "sceneStay", "sceneCut", "sceneStayX", "sceneStayY", "dbgDo", "dbgPos", "dbgMap", "dbgDir", "dbgFoe", "dbgFree", "dbgOver", "dbgSet", "optGba", "optIf", "optWild", "optVis", "optCoin", "visBuyA", "visBuyB", "ifMade", "ifFor", "ifMade1", "ifFor1", "ifMade2", "ifFor2", "ifBox", "ifWas", "ifWas0", "ifWas1", "ifWas2", "ifIs0", "ifIs1", "ifIs2", "ifKin0", "ifKin1", "ifKin2", "ifStep", "ifJoin", "joinBig", "optBook", "optSkill", "optEnc", "optExp", "optMoney", "optMag", "game_check_every", "game_check_frame", "game_check_video", "game_check_work", "game_plain" };
    for (unsigned k = 0; k < sizeof skip / sizeof skip[0]; k++) if (strcmp(vars[i].name, skip[k]) == 0) return 0;
    return 1;
}
static unsigned sum32(unsigned h, const unsigned char *d, unsigned n) { while (n--) h = (h ^ *d++) * 16777619u; return h; }
static const char MARK[8] = "KSMTQS1";
int game_quick_size(void) { int n = 12; for (int i = 0; i < COUNT; i++) if (kept(i)) n += strlen(vars[i].name) + 5 + vars[i].size; return n; }
void game_quick_write(unsigned char *to) {
    unsigned char *p = to; memcpy(p, MARK, 8); p += 8;
    for (int i = 0; i < COUNT; i++) if (kept(i)) { int n = strlen(vars[i].name) + 1; memcpy(p, vars[i].name, n); p += n; memcpy(p, &vars[i].size, 4); p += 4; memcpy(p, vars[i].at, vars[i].size); p += vars[i].size; }
    unsigned h = sum32(2166136261u, to, p - to); memcpy(p, &h, 4);
}
// Changes nothing and returns 0 if the data is damaged. Variables the file does not know start at zero, except the credits: their lines are
// laid out once, when a game starts, and the places of the test menu come without them.
static int laidOut(int i) {
    static const char *stay[] = { "rollText", "rollY", "rollFrom", "rollTo", "rollKind", "rollCount", "rollChars", "rollEnd" };
    for (unsigned k = 0; k < sizeof stay / sizeof stay[0]; k++) if (strcmp(vars[i].name, stay[k]) == 0) return 1;
    return 0;
}
void game_unhold(void);
int game_quick_read(const unsigned char *from, int size) {
    unsigned h; const unsigned char *p = from + 8, *end = from + size - 4;
    if (size < 12 || memcmp(from, MARK, 8) != 0) return 0;
    memcpy(&h, end, 4); if (h != sum32(2166136261u, from, end - from)) return 0;
    for (int i = 0; i < COUNT; i++) if (kept(i) && !laidOut(i)) memset(vars[i].at, 0, vars[i].size);
    while (p < end) {
        const char *name = (const char *)p; unsigned n; p += strlen(name) + 1; memcpy(&n, p, 4); p += 4;
        for (int i = 0; i < COUNT; i++) if (strcmp(vars[i].name, name) == 0 && vars[i].size == n && kept(i)) memcpy(vars[i].at, p, n);
        p += n;
    }
    game_redraw();
    game_unhold();
    { void game_hall_again(void); game_hall_again(); }
    return 1;
}
C
} > $O/reset.c
$CC -fno-builtin -c $O/reset.c -o $O/reset.o || exit 1; objs="$objs $O/reset.o"
$B-ld -r -o $O/all.o $objs && $B-objcopy --wildcard --keep-global-symbol='game_*' $O/all.o $O/games.o && $B-size $O/games.o
