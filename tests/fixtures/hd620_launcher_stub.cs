// CI-only stand-in for a GUI process. Never part of the portable download.
using System;
using System.IO;
using System.Threading;

class LauncherStub {
    static int Main(string[] args) {
        string root = Path.Combine(Environment.CurrentDirectory, "Reports");
        if (args.Length != 5 || args[0] != "--" || args[1] != "--full-height-check" ||
            args[2] != "--workers=1" || args[3] != "--directional-preparation" ||
            args[4] != "--m1-report-root=" + root || !Directory.Exists(root)) return 9;
        // Check that the wrapper waits for a GUI application and its final write.
        Thread.Sleep(300);
        string report = Directory.CreateDirectory(Path.Combine(root, "M1-sample")).FullName;
        File.WriteAllText(Path.Combine(report, "empty.jsonl"), "");
        File.WriteAllText(Path.Combine(report, "frames.csv"), "frame\r\n1\r\n");
        if (File.Exists("partial")) return 1;
        File.WriteAllText(Path.Combine(report, "report-finalization.json"), "{}");
        return 0;
    }
}
