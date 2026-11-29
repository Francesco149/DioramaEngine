# Run the PRODUCT (diorama-standalone.exe) on the desktop: its own game dir, never the user's Steam folder or profile.
#   C:\de-rhost\sagame\  ys6_win_dx9.exe (copied from the pristine staged game: the product verifies it and maps its data
#                        sections), release\ = a junction to the staged archives, common.ini with UserProfileHere=1 (saves
#                        and config in sagame\user\<name>\, never %APPDATA%), the rhost ini template (windowed 640x480),
#                        no steam_api.dll / Galaxy.dll; the product's log + audit + shots in sagame\diorama-standalone\.
# Live platform: real clock, real DirectInput / DirectSound / files. Keys (optional) are real key presses: SendInput
# scancodes to the game window, brought to the foreground first (DirectInput's foreground keyboard reads them).
# Called through the de-rhost queue runner (logon session: D3D needs the desktop); rhost.py standalone-play stages it.
param([string]$Exe = 'C:\de-rhost\bin\diorama-standalone.exe', [int]$Frames = 3600, [int]$ShotEvery = 300,
      [string]$ShotAt = '', [int]$Key = 0x2C, [double]$KeyFrom = 0, [double]$KeyTo = 0, [double]$KeyEvery = 1.5,
      [int]$TimeoutS = 240, [switch]$Fresh)
$ErrorActionPreference = 'Continue'
$g = 'C:\de-rhost\sagame'
if ($Fresh -and (Test-Path $g)) {   # a new player: no saves, no config but the template (the junction itself only)
    if (Test-Path "$g\release") { cmd /c rmdir "$g\release" | Out-Null }
    Remove-Item -Recurse -Force $g
}
New-Item -ItemType Directory -Force $g | Out-Null
if (!(Test-Path "$g\release")) { cmd /c mklink /J "$g\release" "C:\de-rhost\game\dx9\release" | Out-Null }
Copy-Item 'C:\de-rhost\game\dx9\ys6_win_dx9.exe' "$g\ys6_win_dx9.exe" -Force
Set-Content -Path "$g\common.ini" -Value "BaseDir=`"`"`r`nUserProfileHere=1"
$u = "$g\user\$env:USERNAME"
New-Item -ItemType Directory -Force $u | Out-Null
if (!(Test-Path "$u\ys6_win.ini")) { Copy-Item 'C:\de-rhost\bin\ys6_win.ini' "$u\ys6_win.ini" -Force }
Copy-Item $Exe "$g\diorama-standalone.exe" -Force
$rd = "$g\diorama-standalone"
if (Test-Path $rd) { Remove-Item -Recurse -Force $rd }

Add-Type -TypeDefinition @'
using System; using System.Runtime.InteropServices;
public static class DeKeys {
  [StructLayout(LayoutKind.Sequential)] struct KI { public ushort vk, scan; public uint flags, time; public IntPtr extra; }
  [StructLayout(LayoutKind.Sequential)] struct INPUT { public uint type; public KI ki; public uint pad0, pad1; }
  [DllImport("user32.dll")] static extern uint SendInput(uint n, INPUT[] i, int cb);
  [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] static extern bool BringWindowToTop(IntPtr h);
  [DllImport("user32.dll")] static extern bool ShowWindow(IntPtr h, int c);
  [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, IntPtr p);
  [DllImport("user32.dll")] static extern bool AttachThreadInput(uint a, uint b, bool f);
  [DllImport("kernel32.dll")] static extern uint GetCurrentThreadId();
  public static bool Focus(IntPtr h) {
    IntPtr fg = GetForegroundWindow(); uint me = GetCurrentThreadId(), o = GetWindowThreadProcessId(fg, IntPtr.Zero);
    if (o != 0 && o != me) AttachThreadInput(o, me, true);
    ShowWindow(h, 5); BringWindowToTop(h); SetForegroundWindow(h);
    if (o != 0 && o != me) AttachThreadInput(o, me, false);
    return GetForegroundWindow() == h;
  }
  public static void Tap(ushort scan, int ms) {
    INPUT[] d = new INPUT[1]; d[0].type = 1; d[0].ki.scan = scan; d[0].ki.flags = 8;   // KEYEVENTF_SCANCODE
    SendInput(1, d, Marshal.SizeOf(typeof(INPUT)));
    System.Threading.Thread.Sleep(ms);
    d[0].ki.flags = 8 | 2;                                                             // | KEYEVENTF_KEYUP
    SendInput(1, d, Marshal.SizeOf(typeof(INPUT)));
  }
}
'@

$a = @('--frames', "$Frames")
if ($ShotEvery -gt 0) { $a += @('--shot-every', "$ShotEvery") }
if ($ShotAt) { $a += @('--shot-at', $ShotAt) }
$t0 = Get-Date
$p = Start-Process -FilePath "$g\diorama-standalone.exe" -ArgumentList $a -WorkingDirectory $g -PassThru
$pressed = 0; $focused = $null; $next = $KeyFrom
while (!$p.HasExited -and ((Get-Date) - $t0).TotalSeconds -lt $TimeoutS) {
    Start-Sleep -Milliseconds 100
    $t = ((Get-Date) - $t0).TotalSeconds
    if ($KeyTo -gt 0 -and $t -ge $next -and $t -le $KeyTo) {
        $p.Refresh(); $h = $p.MainWindowHandle
        if ($h -ne [IntPtr]::Zero) {
            $f = [DeKeys]::Focus($h)
            if ($focused -eq $null) { $focused = $f; "focus at $([int]$t)s: $f" }
            [DeKeys]::Tap([uint16]$Key, 80); $pressed++
        }
        $next += $KeyEvery
    }
}
if (!$p.HasExited) { "timeout ${TimeoutS}s: stopping the product (its own process object)"; $p.Kill(); $p.WaitForExit() }
"exit=$($p.ExitCode) wall=$([int]((Get-Date) - $t0).TotalSeconds)s keys=$pressed"
if (Test-Path "$rd\rhost.log") { Get-Content "$rd\rhost.log" | Select-String -Pattern 'product:|FATAL|STANDALONE|RESULT|exception|MessageBox|standalone:|d3d: Create|window|shot ' | Select-Object -First 80 | ForEach-Object { $_.Line } }
Get-ChildItem $rd -ErrorAction SilentlyContinue | Select-Object Name, Length | Format-Table -AutoSize | Out-String
