    // Reference runner: interprets everything. args: rom frames log leaders|- dynOut [from to]
    static void dispatch() { miss = 1; }   // no translated code here
    static System.Collections.Generic.HashSet<int> dyn = new System.Collections.Generic.HashSet<int>();
    static void Main(string[] a) {
        Open(a[0], a[1], a[2]); if (a[3] != "-") LoadLeaders(a[3]);
        if (a.Length > 6) { from = long.Parse(a[5]); to = long.Parse(a[6]); }
        bool xfer = true;
        while (frameNo < limit && sBad == 0 && miss == 0 && handoff < 2) {
            if (xfer || leaders.Contains(PC << 2 | MX)) { boundary(); note(); dyn.Add(PC << 2 | MX); }
            xfer = Step();
        }
        Finish(handoff == 2 ? "handoff" : miss == 0 ? "limit" : "stopped");
        var o = new System.Collections.Generic.List<string>(); foreach (int k in dyn) o.Add(k.ToString("X")); o.Sort(); System.IO.File.WriteAllLines(a[4], o.ToArray());
    }
