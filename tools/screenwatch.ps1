# Developer: watches the Windows desktop from outside while the game runs and for a while after it has gone: how long the desktop
# takes for a picture, which window is in front, and whether one of the game's still shows. Changes nothing.
#   screenwatch.ps1 -Out <file> [-Launch <game folder>] [-After 60] [-Test 0]     (-Test n: only n seconds, without the game)
param([Parameter(Mandatory)][string]$Out, [string]$Launch = "", [int]$After = 60, [int]$Test = 0)
Add-Type @'
using System; using System.Text; using System.Diagnostics; using System.Runtime.InteropServices;
public class SW {
    public delegate bool E(IntPtr h, IntPtr l);
    [StructLayout(LayoutKind.Sequential)] public struct L { public uint s, t; }
    [DllImport("dwmapi.dll")] static extern int DwmFlush();
    [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint p);
    [DllImport("user32.dll")] static extern bool EnumWindows(E e, IntPtr l);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] static extern bool GetLastInputInfo(ref L l);
    // The worst and the number of desktop pictures in `ms`.
    public static string Beat(int ms) {
        var w = Stopwatch.StartNew(); double worst = 0; int n = 0;
        while (w.ElapsedMilliseconds < ms) { double a = w.Elapsed.TotalMilliseconds; DwmFlush(); worst = Math.Max(worst, w.Elapsed.TotalMilliseconds - a); ++n; }
        return string.Format("{0,3} pictures in {1,5} ms, longest {2,6:0.0} ms", n, w.ElapsedMilliseconds, worst);
    }
    public static uint Front() { uint p; GetWindowThreadProcessId(GetForegroundWindow(), out p); return p; }
    public static int Shown(uint pid) { int n = 0; EnumWindows((h, l) => { uint p; GetWindowThreadProcessId(h, out p); if (p == pid && IsWindowVisible(h)) ++n; return true; }, IntPtr.Zero); return n; }
    public static double Idle() { var l = new L { s = 8 }; GetLastInputInfo(ref l); return unchecked((uint)Environment.TickCount - l.t) / 1000.0; }
}
'@
function Note($t) { "$(Get-Date -Format 'HH:mm:ss.fff') $t" | Add-Content -Path $Out }
function Line($id) {
    $f = [SW]::Front()
    $name = (Get-Process -Id $f -ErrorAction SilentlyContinue).ProcessName
    Note "$([SW]::Beat(250)); in front: $name; the game's windows: $(if ($id) { [SW]::Shown($id) } else { 0 }); last input $([math]::Round([SW]::Idle(), 1)) s ago"
}
if ($Test) { $end = (Get-Date).AddSeconds($Test); while ((Get-Date) -lt $end) { Line 0 }; return }
$p = if ($Launch) {
    if (Get-Process SantaClausInTrouble -ErrorAction SilentlyContinue) { "a game is running: nothing done"; exit 2 }
    Remove-Item Env:SCIT_CHECK -ErrorAction SilentlyContinue
    Start-Process (Join-Path $Launch "SantaClausInTrouble.exe") -WorkingDirectory $Launch -PassThru
} else { Get-Process SantaClausInTrouble -ErrorAction Stop | Select-Object -First 1 }
Note "watching game $($p.Id)"
$last = Get-Date
while (-not $p.HasExited) {
    # Quiet while he plays: a line every 10 s, but all of them once the game's window has gone or another one is in front.
    if ([SW]::Shown($p.Id) -eq 0 -or [SW]::Front() -ne $p.Id -or ((Get-Date) - $last).TotalSeconds -ge 10) { Line $p.Id; $last = Get-Date } else { Start-Sleep -Milliseconds 100 }
}
Note "the game has ended, code $($p.ExitCode), at $($p.ExitTime.ToString('HH:mm:ss.fff'))"
$end = (Get-Date).AddSeconds($After)
while ((Get-Date) -lt $end) { Line $p.Id }
Note "done"
"recorded in $Out"
