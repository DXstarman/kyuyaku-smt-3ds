    // Runner for generated code. args: rom frames log leaders [from to]
    static void Main(string[] a) {
        Open(a[0], a[1], a[2]); LoadLeaders(a[3]);
        if (a.Length > 5) { from = long.Parse(a[4]); to = long.Parse(a[5]); }
        while (frameNo < limit && sBad == 0 && miss == 0 && handoff < 2) {
            if (holdOn) { lineHold = 1; boundary(); lineHold = 0; if (lineOwe != 0) { heldCount++; lineCatch(); } } else boundary();   // HOLD=1: as the app does it
            note(); int was = PC; dispatch(); if (miss != 1) came = was;
            if (miss == 0) inHole = false;
            if (miss == 1) {   // not translated: interpret up to the next known block or control transfer
                miss = 0; if (fallback.Add(PC << 2 | MX)) Console.WriteLine("fallback {0:X6}/{1} frame {2} from {3:X6}{4}", PC, MX, frameNo, came, inHole ? " (follows another)" : ""); inHole = true;
                while (!Step() && miss == 0 && !leaders.Contains(PC << 2 | MX)) { }
            }
        }
        if (holdOn) Console.WriteLine("held over {0} times", heldCount);
        Finish(handoff == 2 ? "handoff" : miss == 0 ? "limit" : "stopped");
    }
    static System.Collections.Generic.HashSet<int> fallback = new System.Collections.Generic.HashSet<int>();
    static bool holdOn = Env("HOLD") == "1"; static int heldCount;
    static int came; static bool inHole;   // where the last translated block was
