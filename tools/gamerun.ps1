# Developer: one run of the Definitive edition's own game copy with SCIT_CHECK (native/menu/definitive_check.inc).
# Refuses when a game is running; stops only the game it started.
param([Parameter(Mandatory)][string]$Game, [string]$Check = "0 1", [int]$Seconds = 170, [switch]$Quit)
if (Get-Process SantaClausInTrouble -ErrorAction SilentlyContinue) { "a game is running: nothing done"; exit 2 }
$log = Join-Path $Game "santa-rosso.log"
$env:SCIT_CHECK = $Check
$p = Start-Process (Join-Path $Game "SantaClausInTrouble.exe") -WorkingDirectory $Game -PassThru
$end = (Get-Date).AddSeconds($Seconds)
$asked = $null
$size = -1; $quiet = Get-Date   # a log that says nothing for 25 s: it hangs
while ((Get-Date) -lt $end -and -not $p.HasExited) {
    Start-Sleep -Milliseconds 500
    if ((Test-Path $log) -and (Select-String -Path $log -Pattern "check: done" -Quiet)) { "done"; break }
    if ($Quit -and -not $asked -and (Test-Path $log) -and (Select-String -Path $log -Pattern "check: quitting" -Quiet)) { $asked = Get-Date }
    $now = if (Test-Path $log) { (Get-Item $log).Length } else { 0 }
    if ($now -ne $size) { $size = $now; $quiet = Get-Date } elseif (((Get-Date) - $quiet).TotalSeconds -gt 25) { "the log stands still: stopped"; break }
}
if ($p.HasExited) { "the game ended by itself, code $($p.ExitCode)" + $(if ($asked) { ", $([math]::Round(((Get-Date) - $asked).TotalSeconds, 1)) s after Quit" }) } else { Stop-Process -Id $p.Id }
