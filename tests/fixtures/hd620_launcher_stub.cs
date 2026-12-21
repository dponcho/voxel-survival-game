// CI-only stand-in for a GUI process. Never part of the portable download.
using System;
using System.IO;
using System.Threading;

class LauncherStub {
    static int Main(string[] args) {
        File.WriteAllLines("received.txt", args);
        File.WriteAllText("working-directory.txt", Environment.CurrentDirectory);
        if (args.Length != 5 || args[0] != "--" || args[1] != "--full-height-check" ||
            args[2] != "--workers=1" || args[3] != "--directional-preparation" ||
            !args[4].StartsWith("--m1-report-root=", StringComparison.Ordinal)) return 9;
        string actual = args[4].Substring("--m1-report-root=".Length);
        if (!Path.IsPathRooted(actual) || !Directory.Exists(actual)) return 10;
        // Write via the path passed on the command line. The parent test checks
        // that this names the same Windows directory as the expected path.
        string root = actual;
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
