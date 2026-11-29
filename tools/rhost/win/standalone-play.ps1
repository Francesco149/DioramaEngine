# Run the PRODUCT (diorama-standalone.exe) on the desktop: its own game dir, never the user's Steam folder or profile.
#   C:\de-rhost\sagame\  ys6_win_dx9.exe (copied from the pristine staged game: the product verifies it and maps its data
#                        sections), release\ = a junction to the staged archives, common.ini with UserProfileHere=1 (saves
#                        and config in sagame\user\<name>\, never %APPDATA%), the rhost ini template (windowed 640x480),
#                        no steam_api.dll / Galaxy.dll; the product's log + audit + shots in sagame\diorama-standalone\.
# Live platform: real clock, real DirectInput / DirectSound / files. Keys (optional) are real key presses: SendInput
# scancodes, sent only while the game window is the foreground window (it is brought forward ONCE, at the first key; a
# person who switches away keeps their focus: the taps pause). -BlurAt S: the focus-loss test — at S seconds the game
# window is minimized (WM_ACTIVATEAPP 0: retail's pause path), -BlurHold seconds later restored and brought forward.
# The product is stopped at -TimeoutS by its own process object (PID logged); nothing else is touched.
# Called through the de-rhost queue runner (logon session: D3D needs the desktop); rhost.py standalone-play stages it.
param([string]$Exe = 'C:\de-rhost\bin\diorama-standalone.exe', [int]$Frames = 3600, [int]$ShotEvery = 300,
      [string]$ShotAt = '', [int]$Key = 0x2C, [double]$KeyFrom = 0, [double]$KeyTo = 0, [double]$KeyEvery = 1.5,
      [int]$TimeoutS = 240, [double]$BlurAt = 0, [double]$BlurHold = 4, [switch]$Fresh, [string]$Taps = '')
$ErrorActionPreference = 'Continue'
$g = 'C:\de-rhost\sagame'
if ($Fresh -and (Test-Path $g)) {   # a new player: no saves, no config but the template (the junction itself only)
    if (Test-Path "$g\release") { cmd /c rmdir "$g\release" | Out-Null }
    Remove-Item -Recurse -Force $g
}
New-Item -ItemType Directory -Force $g | Out-Null
if (!(Test-Path "$g\release")) { cmd /c mklink /J "$g\release" "C:\de-rhost\game\dx9\release" | Out-Null }
Copy-Item 'C:\de-rhost\game\dx9\ys6_win_dx9.exe' "$g\ys6_win_dx9.exe" -Force
# config.exe (Falcom's configuration tool): Print Screen's PNG writer (0x430410 starts `config.exe -s` and waits for it)
$cfg = 'C:\Program Files (x86)\Steam\steamapps\common\Ys VI\config.exe'
if ((Test-Path $cfg) -and !(Test-Path "$g\config.exe")) { Copy-Item $cfg "$g\config.exe" -Force }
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
  [DllImport("user32.dll")] static extern bool IsIconic(IntPtr h);
  [DllImport("user32.dll")] static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
  public static void Close(IntPtr h) { PostMessage(h, 0x10, IntPtr.Zero, IntPtr.Zero); }   // WM_CLOSE: retail's own exit
  public static void Snap(IntPtr h) { PostMessage(h, 0x101, (IntPtr)0x2C, (IntPtr)unchecked((int)0xC1370001)); }   // WM_KEYUP VK_SNAPSHOT (no global Print Screen: the snipping tool's hotkey)
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int l, t, r, b; }
  delegate bool EnumProc(IntPtr h, IntPtr p);
  [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc f, IntPtr p);
  [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll")] static extern int GetClassName(IntPtr h, System.Text.StringBuilder s, int n);
  [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
  public static RECT[] Boxes(uint pid) {   // the visible dialog boxes (#32770) of one process: the message boxes
    var l = new System.Collections.Generic.List<RECT>();
    EnumWindows((h, p) => { uint q; GetWindowThreadProcessId(h, out q); var c = new System.Text.StringBuilder(64);
      GetClassName(h, c, 64); RECT r; if (q == pid && IsWindowVisible(h) && c.ToString() == "#32770" && GetWindowRect(h, out r)) l.Add(r);
      return true; }, IntPtr.Zero);
    return l.ToArray();
  }
  public static bool IsFg(IntPtr h) { return GetForegroundWindow() == h; }
  public static void Min(IntPtr h) { ShowWindow(h, 6); }   // SW_MINIMIZE
  public static bool Focus(IntPtr h) {
    IntPtr fg = GetForegroundWindow(); uint me = GetCurrentThreadId(), o = GetWindowThreadProcessId(fg, IntPtr.Zero);
    if (o != 0 && o != me) AttachThreadInput(o, me, true);
    ShowWindow(h, IsIconic(h) ? 9 : 5); BringWindowToTop(h);   // SW_RESTORE a minimized window, else SW_SHOW
    if (GetForegroundWindow() != h) Tap(0x38, 10);   // one Alt tap: lifts Windows' foreground lock for this switch only
    SetForegroundWindow(h);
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
"pid=$($p.Id)"
$tapq = @(); foreach ($x in ($Taps -split ',' | Where-Object { $_ })) { $q = $x -split ':'; $tapq += [pscustomobject]@{ t = [double]$q[0]; k = $q[1] } }
$pressed = 0; $skipped = 0; $focused = $null; $next = $KeyFrom; $blur = 0
while (!$p.HasExited -and ((Get-Date) - $t0).TotalSeconds -lt $TimeoutS) {
    Start-Sleep -Milliseconds 100
    $t = ((Get-Date) - $t0).TotalSeconds
    if ((Test-Path "$rd\rhost.log") -and (Select-String -Path "$rd\rhost.log" -Pattern '^FATAL' -Quiet)) {
        # the product stopped with its message box up: a picture of the box (its own window only), then end the product
        Start-Sleep -Seconds 2
        Add-Type -AssemblyName System.Drawing
        $k = 0
        foreach ($r in [DeKeys]::Boxes([uint32]$p.Id)) {
            $bmp = New-Object System.Drawing.Bitmap ($r.r - $r.l), ($r.b - $r.t)
            [System.Drawing.Graphics]::FromImage($bmp).CopyFromScreen($r.l, $r.t, 0, 0, $bmp.Size)
            $bmp.Save("$rd\box_$k.png"); $k++
        }
        "fatal: $k message box(es) captured, stopping pid $($p.Id)"
        $p.Kill(); $p.WaitForExit(); break
    }
    $p.Refresh(); $h = $p.MainWindowHandle
    if ($h -eq [IntPtr]::Zero) { continue }
    if ($BlurAt -gt 0 -and $blur -eq 0 -and $t -ge $BlurAt) { [DeKeys]::Min($h); $blur = 1; "blur at $([int]$t)s: minimized" }
    if ($blur -eq 1 -and $t -ge $BlurAt + $BlurHold) { $f = [DeKeys]::Focus($h); $blur = 2; "restore at $([int]$t)s: foreground=$f" }
    while ($tapq.Count -gt 0 -and $t -ge $tapq[0].t) {   # -Taps 'S:SCAN,S:snap,S:close': one tap / message each, in order
        $e = $tapq[0]; $tapq = @($tapq | Select-Object -Skip 1)
        if ($e.k -eq 'snap') { [DeKeys]::Snap($h); "snap at $([int]$t)s (WM_KEYUP VK_SNAPSHOT posted)" }
        elseif ($e.k -eq 'close') { [DeKeys]::Close($h); "close at $([int]$t)s (WM_CLOSE posted)" }
        else {
            if ($focused -eq $null) { $focused = [DeKeys]::Focus($h); "focus at $([int]$t)s: $focused" }
            if ([DeKeys]::IsFg($h)) { [DeKeys]::Tap([uint16][int]$e.k, 80); $pressed++; "tap $($e.k) at $([math]::Round($t,1))s" } else { $skipped++ }
        }
    }
    if ($KeyTo -gt 0 -and $t -ge $next -and $t -le $KeyTo) {
        if ($focused -eq $null) { $focused = [DeKeys]::Focus($h); "focus at $([int]$t)s: $focused" }
        if ($blur -ne 1 -and [DeKeys]::IsFg($h)) { [DeKeys]::Tap([uint16]$Key, 80); $pressed++ } else { $skipped++ }
        $next += $KeyEvery
    }
}
if (!$p.HasExited) {   # retail's own exit first (WM_CLOSE: the log's RESULT + gates.txt), then the process object
    "timeout ${TimeoutS}s: closing the game window (WM_CLOSE)"; $p.Refresh()
    if ($p.MainWindowHandle -ne [IntPtr]::Zero) { [DeKeys]::Close($p.MainWindowHandle) }
    if (!$p.WaitForExit(8000)) { "  still running: stopping pid $($p.Id)"; $p.Kill(); $p.WaitForExit() }
}
"exit=$($p.ExitCode) wall=$([int]((Get-Date) - $t0).TotalSeconds)s keys=$pressed skipped(not foreground)=$skipped"
$left = Get-Process -Id $p.Id -ErrorAction SilentlyContinue
"pid $($p.Id) after the run: $(if ($left) { 'STILL RUNNING' } else { 'gone' })"
if (Test-Path "$rd\rhost.log") { Get-Content "$rd\rhost.log" | Select-String -Pattern 'product:|FATAL|STANDALONE|RESULT|exception|MessageBox|standalone:|d3d: Create|window|shot ' | Select-Object -First 80 | ForEach-Object { $_.Line } }
Get-ChildItem $rd -ErrorAction SilentlyContinue | Select-Object Name, Length | Format-Table -AutoSize | Out-String
if (Test-Path "$g\screenshot") { "screenshots:"; Get-ChildItem "$g\screenshot" | Select-Object Name, Length, LastWriteTime | Format-Table -AutoSize | Out-String }
if (Test-Path "$u\ys6_win.ini") { "ini $u\ys6_win.ini ($((Get-Item "$u\ys6_win.ini").LastWriteTime)):"; Get-Content "$u\ys6_win.ini" }
