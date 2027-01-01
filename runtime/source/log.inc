// twinrun.log on the SD card: what the app was doing, for faults nobody can watch. One file only: each run goes on under the one before, and what is oldest is cut off.
// Lines are collected in memory and saved by a thread of their own, which also notices when the main thread stops. That thread comes before
// the main one, or it would never get a turn during a freeze; it sleeps nearly all the time, and waits while the card is written.
// Nothing personal goes in: no names from the games, no contents of saves. Times are whole numbers because printing a float takes memory,
// which must not be needed after a crash. How to read it: README.md, "The log".
#include <malloc.h>
#include <stdarg.h>
#include <errno.h>
enum { LOG_RING = 65536 }; static u32 logMost = 4 << 20, logKeep = 1 << 20;   // at 4 MB (some 20 minutes) only the start of the run and the last megabyte are kept; at the start of the app the last megabyte
enum { AT_START, AT_LOAD, AT_INPUT, AT_GAME, AT_SOUND, AT_SAVE, AT_LOOK, AT_SCENE, AT_DRAW, AT_LOWER, AT_WAIT, AT_SEND, LOG_PARTS };
static const char *const partNames[LOG_PARTS] = { "start", "load", "input", "game", "sound", "save", "look", "3D", "draw", "lower", "wait", "send" };
static char logRing[LOG_RING], logOut[LOG_RING], logHead[160], logFirst[4096], crashText[3000];
static volatile u32 logIn, logDone, logDropped; static volatile bool logOn, logQuit, logAway, crashReady, crashDone;
static volatile int logAt; static volatile u32 logBeats;
static LightLock logLock; static LightEvent logWake; static Thread logThread; static Handle logFile; static FS_Archive logCard; static u32 logSize, logErrors, firstSize;
static u64 logStart, partSince, partSum[LOG_PARTS]; static u32 mainTop, mainKeys; static bool logDetail = true, logPlaying;   // the detail is always on, the user's wish; tests can turn it off
static u32 countFrames, countPictures, countLate, countLost, countDry, countFull, countFails; static u32 worstPass;   // counted since the start, except worstPass

static bool crashTest;
extern void _start(void); extern char __exidx_start;
static u32 logClock(void) { return (u32)((svcGetSystemTick() - logStart) / (SYSCLOCK_ARM11 / 100)); }   // hundredths of a second
static bool logTake(bool main) {   // the thread must get on even if the main one stopped while holding the lock
    if (main) { LightLock_Lock(&logLock); return true; }
    for (int i = 0; i < 50; i++) { if (LightLock_TryLock(&logLock) == 0) return true; svcSleepThread(1000000); }
    return false;
}
static int logStamp(char *to, int size) { u32 t = logClock(); return snprintf(to, size, "%5lu.%02lu f%-6d ", t / 100, t % 100, logPlaying ? game_frame() : 0); }
static void logPut(bool main, const char *s, u32 n) {
    bool held = logTake(main);
    if (logIn - logDone + n > LOG_RING) logDropped++;
    else { for (u32 i = 0; i < n; i++) logRing[(logIn + i) % LOG_RING] = s[i]; logIn += n; }
    if (held) LightLock_Unlock(&logLock);
}
static void logText(bool main, const char *format, va_list a) {
    if (!logOn) return;
    char s[420]; int n = logStamp(s, 40), m = vsnprintf(s + n, sizeof s - n - 1, format, a);
    if (m < 0) return;
    n += m; if (n > (int)sizeof s - 2) n = sizeof s - 2;
    s[n++] = '\n'; logPut(main, s, n);
}
__attribute__((format(printf, 1, 2))) static void logLine(const char *format, ...) { va_list a; va_start(a, format); logText(true, format, a); va_end(a); }
static void logNow(void) { if (logOn) LightEvent_Signal(&logWake); }   // save at once
__attribute__((format(printf, 1, 2))) static void logFail(const char *format, ...) { countFails++; va_list a; va_start(a, format); logText(true, format, a); va_end(a); logNow(); }
__attribute__((format(printf, 1, 2))) static void logSide(const char *format, ...) { va_list a; va_start(a, format); logText(false, format, a); va_end(a); }   // from the log's own thread
static int logPart(int part) {   // the main thread goes on to another part of its work; returns the one before
    u64 now = svcGetSystemTick(); int was = logAt;
    partSum[was] += now - partSince; partSince = now; logAt = part; return was;
}

// ---- The thread. ----
static FS_Path logPath(const char *s) { return fsMakePath(PATH_ASCII, s); }
static const char *const logName = "/3ds/twinrun/twinrun.log", *const logNew = "/3ds/twinrun/twinrun.new";
static bool logOpenFile(void) {   // to write on at its end
    u64 size = 0; if (R_FAILED(FSUSER_OpenFile(&logFile, logCard, logPath(logName), FS_OPEN_WRITE | FS_OPEN_CREATE, 0))) return false;
    if (R_FAILED(FSFILE_GetSize(logFile, &size))) size = 0;
    logSize = size; return true;
}
static void logCut(const char *head, u32 headSize) {   // the file, while it is closed: only head and the last megabyte stay
    static char some[16384]; Handle from, to; u64 size = 0; u32 at = 0, n = 0, done;
    if (R_FAILED(FSUSER_OpenFile(&from, logCard, logPath(logName), FS_OPEN_READ, 0))) return;
    FSUSER_DeleteFile(logCard, logPath(logNew));
    if (R_FAILED(FSUSER_OpenFile(&to, logCard, logPath(logNew), FS_OPEN_WRITE | FS_OPEN_CREATE, 0))) { FSFILE_Close(from); return; }
    bool ok = true; FSFILE_GetSize(from, &size);
    if (headSize) { ok = R_SUCCEEDED(FSFILE_Write(to, &done, 0, head, headSize, 0)); at = headSize; }
    static const char gap[] = "\n    (older lines were cut off here)\n"; if (R_FAILED(FSFILE_Write(to, &done, at, gap, sizeof gap - 1, 0))) ok = false; at += sizeof gap - 1;
    bool first = true;
    for (u64 pos = size > logKeep ? size - logKeep : 0; ok && pos < size; pos += n) {
        if (R_FAILED(FSFILE_Read(from, &n, pos, some, sizeof some)) || n == 0) { ok = false; break; }
        u32 skip = 0; if (first) { while (skip < n && some[skip] != '\n') skip++; if (skip < n) skip++; first = false; }   // from a whole line on
        ok = R_SUCCEEDED(FSFILE_Write(to, &done, at, some + skip, n - skip, 0)) && done == n - skip; at += n - skip;
    }
    FSFILE_Flush(to); FSFILE_Close(to); FSFILE_Close(from);
    if (ok) { FSUSER_DeleteFile(logCard, logPath(logName)); FSUSER_RenameFile(logCard, logPath(logNew), logCard, logPath(logName)); } else FSUSER_DeleteFile(logCard, logPath(logNew));
}
static void logWrite(const char *s, u32 n) {
    u32 done = 0;
    if (n == 0) return;
    if (R_FAILED(FSFILE_Write(logFile, &done, logSize, s, n, FS_WRITE_FLUSH | FS_WRITE_UPDATE_TIME))) logErrors++;
    logSize += done;
}
static u32 logBase;   // how much there was when it was opened or could not be cut
static void logSave(void) {
    u32 n = logIn - logDone;
    for (u32 i = 0; i < n; i++) logOut[i] = logRing[(logDone + i) % LOG_RING];
    for (u32 i = 0; i < n && firstSize < sizeof logFirst; i++) logFirst[firstSize++] = logOut[i];   // the start of the run, which always stays
    logWrite(logOut, n); logDone += n;
    if (logSize - logBase > logMost) {
        FSFILE_Close(logFile); logCut(logFirst, firstSize);
        if (logOpenFile()) logBase = logSize < logMost ? 0 : logSize; else logOn = false;   // it could not be cut: try again 4 MB further on
    }
}
static bool isCall(u32 at) {   // is this a place a function returns to?
    if ((at & 3) || at < (u32)_start + 4 || at >= (u32)&__exidx_start) return false;
    u32 op = *(u32 *)(at - 4); return (op & 0x0F000000) == 0x0B000000 || (op & 0xFE000000) == 0xFA000000 || (op & 0x0FFFFFF0) == 0x012FFF30;
}
static int stackWords(char *to, int size, u32 from, u32 end) {   // return addresses found on a stack, for addr2line; some are left over from earlier calls
    int n = 0;
    for (int k = 0; from < end && k < 40 && n < size - 12; from += 4) if (isCall(*(u32 *)from)) { n += snprintf(to + n, size - n, " %08lx", *(u32 *)from - 4); k++; }
    return n;
}
static void logCounters(void) { logSide("so far: late %lu, lost %lu, sound dry %lu, sound full %lu, failures %lu, interpreted %d", countLate, countLost, countDry, countFull, countFails, logPlaying ? game_fallbacks() : 0); }
static void logWatch(void) {   // has the main thread stopped?
    static u32 beat, since; static int told; u32 now = logClock();
    if (beat != logBeats || logAway) { if (told && !logAway) logSide("the main thread goes on after %lu s", (now - since) / 100); beat = logBeats; since = now; told = 0; return; }
    u32 limit = logAt == AT_START || logAt == AT_LOAD ? 3000 : 400;
    if (told >= 2 || now - since < limit * (told + 1)) return;
    told++;
    int pc[6]; for (int i = 0; i < 6; i++) { pc[i] = logPlaying ? game_pc() : 0; svcSleepThread(15000000); }
    if (beat != logBeats) return;
    logSide("FROZEN for %lu s in part \"%s\", buttons %lx", (now - since) / 100, partNames[logAt], mainKeys);
    logSide("game places %06X %06X %06X %06X %06X %06X (all the same: the game itself stands still)", pc[0], pc[1], pc[2], pc[3], pc[4], pc[5]);
    static char s[400]; s[0] = 0; stackWords(s, sizeof s, mainTop - 6144, mainTop); logSide("calls on the stack, some old:%s", s);
    logCounters();
}
static void logCrash(ERRF_ExceptionInfo *e, CpuRegisters *r);
static u8 crashStack[8192] __attribute__((aligned(8))); static ERRF_ExceptionData crashData;
static void logMain(void *unused) {
    while (!logQuit) {
        LightEvent_WaitTimeout(&logWake, 500000000);
        if (crashReady && !crashDone) { logSave(); logWrite(crashText, strlen(crashText)); crashDone = true; continue; }
        if (crashDone) continue;
        logWatch();
        if (logDropped) { u32 n = logDropped; logDropped = 0; logSide("%lu lines did not fit in memory and are missing", n); }
        logSave();
    }
    logSave();
}
// The console calls this when the main thread did something impossible. The thread writes; then the system's own error screen appears.
static void logCrash(ERRF_ExceptionInfo *e, CpuRegisters *r) {
    static const char *const kinds[4] = { "prefetch abort", "data abort", "undefined instruction", "floating point" };
    static char s[420]; u32 end = r->sp + 6144; int n = logStamp(crashText, 40), size = sizeof crashText;
    if (r->sp < mainTop && end > mainTop) end = mainTop;
    if (r->sp >= mainTop - 32768 + 2048 && r->sp < mainTop) stackWords(s, sizeof s, r->sp & ~3, end); else strcpy(s, " (the stack itself is broken)");
    n += snprintf(crashText + n, size - n, "CRASH %s in part \"%s\", address %08lx, status %08lx, buttons %lx\n    pc %08lx lr %08lx sp %08lx cpsr %08lx\n   ", kinds[e->type & 3], partNames[logAt], e->far, e->fsr, mainKeys, r->pc, r->lr, r->sp, r->cpsr);
    for (int i = 0; i < 13; i++) n += snprintf(crashText + n, size - n, " r%d %08lx", i, r->r[i]);
    n += snprintf(crashText + n, size - n, "\n    calls on the stack:%s\n    game at %06X, late %lu, lost %lu, sound dry %lu, failures %lu, interpreted %d\n", s, logPlaying ? game_pc() : 0, countLate, countLost, countDry, countFails, logPlaying ? game_fallbacks() : 0);
    crashReady = true; __dsb();
    for (int i = 0; i < 300 && !crashDone && logOn; i++) { LightEvent_Signal(&logWake); svcSleepThread(10000000); }
    if (!crashTest) ERRF_ExceptionHandler(e, r);
}

// ---- The main thread's side. ----
static aptHookCookie logCookie;
static void logApt(APT_HookType hook, void *unused) {
    static const char *const what[] = { "HOME menu opened", "back from the HOME menu", "lid closed or asleep", "awake again", "the system closes the app" };
    logAway = hook == APTHOOK_ONSUSPEND || hook == APTHOOK_ONSLEEP;
    if (hook <= APTHOOK_ONEXIT) logLine("%s", what[hook]);
    logNow();
}
static const char logRunMark[] = "\n================ the next run ================\n";
static void logOpen(void) {
    logStart = partSince = svcGetSystemTick(); mainTop = (u32)__builtin_frame_address(0);
    remove(DIR_ "twinrun.old.log"); remove(DIR_ "twinrun.1.log");   // of older builds
    char tail[64] = ""; const char *before = "no log of an earlier run"; long n = 0;
    FILE *f = fopen(DIR_ "twinrun.log", "rb"); if (!f && rename(DIR_ "twinrun.new", DIR_ "twinrun.log") == 0) f = fopen(DIR_ "twinrun.log", "rb");   // the power went at a bad moment
    if (f) { fseek(f, 0, SEEK_END); n = ftell(f); long k = n < 63 ? n : 63; fseek(f, n - k, SEEK_SET); tail[fread(tail, 1, k, f)] = 0; fclose(f); before = n == 0 ? before : strstr(tail, "closed normally") ? "the run before closed normally" : "the run before did NOT close normally: its end is just above this one"; }
    snprintf(logHead, sizeof logHead, "Kyuyaku Shin Megami Tensei, build %s, made %s %s\n", VERSION, __DATE__, __TIME__);
    LightLock_Init(&logLock); LightEvent_Init(&logWake, RESET_ONESHOT);
    if (R_FAILED(FSUSER_OpenArchive(&logCard, ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, "")))) return;
    if (n > (long)logKeep + 65536) logCut(NULL, 0);
    if (!logOpenFile()) return;
    logBase = logSize; if (logSize) logWrite(logRunMark, sizeof logRunMark - 1);
    s32 priority = 0x30; svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
    logOn = true; logPut(true, logHead, strlen(logHead)); logLine("%s", before);
    logThread = threadCreate(logMain, NULL, 16384, priority - 1, -2, false);
    if (!logThread) { logLine("the log has no thread: saved only up to here"); logSave(); logOn = false; return; }
    threadOnException(logCrash, crashStack + sizeof crashStack, &crashData);
    aptHook(&logCookie, logApt, NULL); logNow();
}
static void logClose(void) {
    if (!logOn) return;
    logLine("closed normally"); aptUnhook(&logCookie);
    logQuit = true; LightEvent_Signal(&logWake); threadJoin(logThread, 3000000000ull); logOn = false;
    FSFILE_Close(logFile); FSUSER_CloseArchive(logCard);
}
static u32 heapFree(void) { return (envGetHeapSize() - mallinfo().uordblks) / 1024; }
static void logDevice(const char *model, bool stereo) {
    u32 k = osGetKernelVersion(), f = osGetFirmVersion(); bool fast = false; char system[32] = "unknown"; FS_ArchiveResource card; static OS_VersionBin nver, cver;
    APT_CheckNew3DS(&fast); osGetSystemVersionDataString(&nver, &cver, system, sizeof system);
    logLine("console: %s, %s processor, system %s, kernel %lu.%lu-%lu, firmware %lu.%lu-%lu, 3D screen %s", model, fast ? "fast (804 MHz)" : "original (268 MHz)", system, k >> 24, k >> 16 & 255, k >> 8 & 255, f >> 24, f >> 16 & 255, f >> 8 & 255, stereo ? "yes" : "no");
    if (R_SUCCEEDED(FSUSER_GetArchiveResource(&card, SYSTEM_MEDIATYPE_SD))) logLine("SD card: %lu MB free", (u32)((u64)card.freeClusters * card.clusterSize >> 20)); else logFail("SD card: free space could not be read");
}
static void logMemory(const char *when) { logLine("memory %s: %lu KB free, %lu KB for graphics and sound, %lu KB video", when, heapFree(), (u32)linearSpaceFree() / 1024, (u32)vramSpaceFree() / 1024); }
static u32 clockSteps(void) {   // steps in a microsecond: at 268 MHz 130 to 270, at 804 MHz 400 to 800
    u32 n = 400000; u64 t = svcGetSystemTick(); __asm__ volatile("1: subs %0, %0, #1\n bne 1b" : "+r"(n) : : "cc"); t = svcGetSystemTick() - t;
    return (u32)(400000ull * (SYSCLOCK_ARM11 / 1000000) / (t ? t : 1));
}
// osSetSpeedupEnable drops the console's answer, so a refusal was never seen. This asks once more itself, measures and writes both down.
static int clockTries; static bool clockNew, clockFast;
static void clockAsk(void) {
    if (clockFast || clockTries >= 6) return;
    if (!clockTries) APT_CheckNew3DS(&clockNew);
    u32 before = clockSteps(); clockTries++;
    if (!clockNew) { clockTries = 6; logLine("processor test: %lu steps in a microsecond, original model", before); return; }
    osSetSpeedupEnable(true);   // also tells the library to switch it on again after the HOME menu
    Result a = ptmSysmInit(), b = -1; if (R_SUCCEEDED(a)) { b = PTMSYSM_ConfigureNew3DSCPU(3); ptmSysmExit(); }
    u32 after = clockSteps(); clockFast = after >= 350;
    logLine("processor try %d: %lu steps in a microsecond before, %lu after (268 MHz 130 to 270, 804 MHz 400 to 800), service %08lX, answer %08lX, %s", clockTries, before, after, a, b, clockFast ? "fast" : "STILL SLOW");
}
static u32 tenths(u64 ticks, u32 by) { return by ? (u32)(ticks * 10 / (SYSCLOCK_ARM11 / 1000) / by) : 0; }
// Once for each pass of the main loop: is it still quick enough, and every two seconds the report.
static void logBeat(float slider, int soundQueued) {
    static u64 last, sum[LOG_PARTS], before[LOG_PARTS], from; static u32 passes, frames, pictures, late, lost, dry, full;
    u64 now = svcGetSystemTick(); logPart(logAt); logBeats++;
    if (last == 0 || logAway) { last = from = now; memcpy(sum, partSum, sizeof sum); memcpy(before, partSum, sizeof before); return; }
    u32 pass = tenths(now - last, 1); int most = 0; last = now; passes++;
    char s[330]; int n = 0;
    if (pass > worstPass) worstPass = pass;
    if (pass > 420 && logPlaying) countLate++;   // more than two and a half refreshes: the picture visibly waits
    for (int i = 0; i < LOG_PARTS; i++) {
        if (partSum[i] - before[i] > partSum[most] - before[most]) most = i;
        if (logDetail) { u32 t = tenths(partSum[i] - before[i], 1); if (t) n += snprintf(s + n, sizeof s - n, " %s %lu.%lu", partNames[i], t / 10, t % 10); }
    }
    if (logDetail) logLine("- picture %lu.%lu ms:%s, buttons %lx", pass / 10, pass % 10, s, mainKeys);
    if (pass > 2500) logLine("hitch: %lu ms, mostly in \"%s\" (%lu ms)", pass / 10, partNames[most], tenths(partSum[most] - before[most], 1) / 10);
    memcpy(before, partSum, sizeof before);
    if (now - from < 2ull * SYSCLOCK_ARM11) return;
    u32 ms = (now - from) / (SYSCLOCK_ARM11 / 1000), cpu = C3D_GetProcessingTime() * 10, gpu = C3D_GetDrawingTime() * 10; n = 0;
    for (int i = AT_LOAD; i < LOG_PARTS; i++) { u32 t = tenths(partSum[i] - sum[i], passes); n += snprintf(s + n, sizeof s - n, " %s %lu.%lu", partNames[i], t / 10, t % 10); }
    logLine("health: game %lu/s, pictures %lu/s, longest %lu ms | ms each:%s | graphics chip %lu.%lu+%lu.%lu, list %d%%, 3D %d%%", (countFrames - frames) * 1000 / ms, (logPlaying ? countPictures - pictures : passes) * 1000 / ms, worstPass / 10, s, cpu / 10, cpu % 10, gpu / 10, gpu % 10, (int)(C3D_GetCmdBufUsage() * 100), (int)(slider * 100));
    logLine("health: new late %lu, lost %lu, sound dry %lu, sound full %lu; failures %lu, interpreted %d, card errors %lu | sound queued %d, memory %lu+%lu+%lu KB", countLate - late, countLost - lost, countDry - dry, countFull - full, countFails, logPlaying ? game_fallbacks() : 0, logErrors, soundQueued, heapFree(), (u32)linearSpaceFree() / 1024, (u32)vramSpaceFree() / 1024);
    memcpy(sum, partSum, sizeof sum); from = now; passes = 0; frames = countFrames; pictures = countPictures; late = countLate; lost = countLost; dry = countDry; full = countFull; worstPass = 0;
}
