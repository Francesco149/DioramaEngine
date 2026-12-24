# One live run on the Windows desktop, as a player has it: the product or the original exe, a real clock, real Direct3D 9 / DirectSound /
# DirectInput / DirectShow. Started by tools/standalone/winlive.py through the de-rhost queue runner (D3D needs the logon session).
#   C:\de-rhost\live\<ed>[-orig]\   the user's exe (staged copy), release\ (hard links to the staged copy; *.fot, which the game writes, copied),
#                                   common.ini with UserProfileHere=1 (saves + settings in user\<name>\): never the Steam folder, never Saved Games.
# SILENT: a thread mutes the run's own entries in the Windows mixer from before its start (the sound path runs, `peak` shows it); nothing else is touched.
# Keys = SendInput scancodes, only while the game's window is in front: brought there once; a person who switches away pauses the script (-FocusS, then it ends and closes the game).
# Pictures: pic = PrintWindow of the game's own window, scr = the screen inside its client area, only while it is in front and uncovered. Nothing else of the desktop is read.
param([string]$Ed = 'ysf', [string]$Product = '', [switch]$Original, [switch]$Fresh, [switch]$NoIni, [string]$Ini = '', [string]$Saves = '',
      [string]$Script = 'wait:5000 pic:end', [int]$MaxS = 200, [string]$ExeArgs = '', [int]$FocusS = 15, [string]$Out = 'C:\de-rhost\live\out')
$ErrorActionPreference = 'Continue'
$T = @{ ysf = @('ysf_win_dx9.exe', 'ysf_win.ini', 'diorama-standalone-felghana.exe'); dx9 = @('ys6_win_dx9.exe', 'ys6_win.ini', 'diorama-standalone.exe') }[$Ed]
$src = "C:\de-rhost\game\$Ed"; $g = "C:\de-rhost\live\$Ed" + $(if ($Original) { '-orig' } else { '' })
if ($Fresh -and (Test-Path $g)) { Remove-Item -Recurse -Force $g }
New-Item -ItemType Directory -Force $g, $Out | Out-Null
if (!(Test-Path "$g\release")) {
    foreach ($f in Get-ChildItem "$src\release" -Recurse -File) {
        $d = "$g\release" + $f.FullName.Substring("$src\release".Length); $p = Split-Path $d
        if (!(Test-Path $p)) { New-Item -ItemType Directory -Force $p | Out-Null }
        if ($f.Extension -eq '.fot') { Copy-Item $f.FullName $d } else { New-Item -ItemType HardLink -Path $d -Target $f.FullName | Out-Null }
    }
}
Copy-Item "$src\$($T[0])" "$g\$($T[0])" -Force
Set-Content "$g\common.ini" "BaseDir=`"`"`r`nUserProfileHere=1"
$u = "$g\user\$env:USERNAME"; New-Item -ItemType Directory -Force $u | Out-Null
if (!$NoIni -and !(Test-Path "$u\$($T[1])")) { Copy-Item "C:\de-rhost\live\$($T[1])" "$u\$($T[1])" -Force }
if ($Saves) { Copy-Item "$Saves\*" $u -Recurse -Force }
foreach ($kv in ($Ini -split ';' | Where-Object { $_ })) {
    $k = $kv.Split('=')[0]; $enc = [Text.Encoding]::GetEncoding(1252); $x = [IO.File]::ReadAllText("$u\$($T[1])", $enc)
    [IO.File]::WriteAllText("$u\$($T[1])", [regex]::Replace($x, "(?m)^$([regex]::Escape($k))=[^\r\n]*", $kv), $enc)
}
$exe = "$g\$($T[0])"
if (!$Original) { $exe = "$g\$($T[2])"; Copy-Item $Product $exe -Force; if (Test-Path "$g\diorama-standalone") { Remove-Item -Recurse -Force "$g\diorama-standalone" } }

Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System; using System.Runtime.InteropServices; using System.Collections.Generic; using System.Threading;
[ComImport, Guid("BCDE0395-E52F-467C-8E3D-C4579291692E")] class MMEnum {}
[Guid("A95664D2-9614-4F35-A746-DE8DB63617E6"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IEnumr { int n1(); [PreserveSig] int Default(int flow, int role, out IDev d); }
[Guid("D666063F-1587-4E43-81F1-B948E807363F"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IDev { [PreserveSig] int Activate(ref Guid iid, int ctx, IntPtr p, [MarshalAs(UnmanagedType.IUnknown)] out object o); }
[Guid("77AA99A0-1BD6-484F-8BC7-2C654C9A9B6F"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IMgr { int n1(); int n2(); [PreserveSig] int Sessions(out ISess s); }
[Guid("E2F5BB11-0570-40CA-ACDD-3AA01277DEE8"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface ISess { [PreserveSig] int Count(out int n); [PreserveSig] int Get(int i, out ICtl c); }
[Guid("bfb7ff88-7239-4fc9-8fa2-07c950be9c6d"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface ICtl { int n1(); int n2(); int n3(); int n4(); int n5(); int n6(); int n7(); int n8(); int n9(); int n10(); int n11(); [PreserveSig] int Pid(out uint p); }
[Guid("87CE5498-68D6-44E5-9215-6DA47EF883D8"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IVol { [PreserveSig] int SetVol(float v, ref Guid c); [PreserveSig] int GetVol(out float v); [PreserveSig] int SetMute(bool m, ref Guid c); [PreserveSig] int GetMute(out bool m); }
[Guid("C02216F6-8C67-4B5B-9D00-D008E73E0064"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IMeter { [PreserveSig] int Peak(out float p); }
public static class Live {
  public static volatile uint pid; public static volatile bool stop; public static int sessions, wasMuted; public static float peak; public static string err = "";
  public static void Mute() {   // every mixer entry of `pid`: muted as soon as it is there, and kept so
    var seen = new Dictionary<int,bool>(); Guid none = Guid.Empty, iid = typeof(IMgr).GUID;
    try {
      IDev d; ((IEnumr)(object)new MMEnum()).Default(0, 0, out d); object o; d.Activate(ref iid, 23, IntPtr.Zero, out o); var m = (IMgr)o;
      while (!stop) {
        ISess s; int n; if (m.Sessions(out s) == 0 && s.Count(out n) == 0)
          for (int i = 0; i < n; i++) { ICtl c; uint p; if (s.Get(i, out c) != 0) continue; c.Pid(out p);
            if (p != 0 && p == pid) { var v = (IVol)c; bool on; v.GetMute(out on); if (!on) v.SetMute(true, ref none); if (!seen.ContainsKey(i)) { seen[i] = true; sessions++; if (on) wasMuted++; }
              float k; ((IMeter)c).Peak(out k); if (k > peak) peak = k; } }
        Thread.Sleep(10);
      }
    } catch (Exception e) { err = e.Message; }
  }
  public static Thread Start() { var t = new Thread(Mute); t.IsBackground = true; t.SetApartmentState(ApartmentState.MTA); t.Start(); return t; }
  [StructLayout(LayoutKind.Sequential)] struct KI { public ushort vk, scan; public uint flags, time; public IntPtr extra; }
  [StructLayout(LayoutKind.Sequential)] struct INPUT { public uint type; public KI ki; public uint pad0, pad1; }
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int l, t, r, b; }
  [DllImport("user32.dll")] static extern uint SendInput(uint n, INPUT[] i, int cb);
  [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] static extern bool BringWindowToTop(IntPtr h);
  [DllImport("user32.dll")] static extern bool ShowWindow(IntPtr h, int c);
  [DllImport("user32.dll")] static extern bool IsIconic(IntPtr h);
  [DllImport("user32.dll")] static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint p);
  [DllImport("user32.dll")] static extern bool AttachThreadInput(uint a, uint b, bool f);
  [DllImport("kernel32.dll")] static extern uint GetCurrentThreadId();
  [DllImport("user32.dll")] static extern bool GetClientRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] static extern bool PrintWindow(IntPtr h, IntPtr dc, uint f);
  [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassName(IntPtr h, System.Text.StringBuilder s, int n);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowText(IntPtr h, System.Text.StringBuilder s, int n);
  [DllImport("user32.dll")] static extern int GetSystemMetrics(int i);
  delegate bool EP(IntPtr h, IntPtr p); [DllImport("user32.dll")] static extern bool EnumWindows(EP f, IntPtr p);
  [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr h, EP f, IntPtr p);
  public static string Screen() { return GetSystemMetrics(0) + "x" + GetSystemMetrics(1); }
  static string Cls(IntPtr h) { var s = new System.Text.StringBuilder(128); GetClassName(h, s, 128); return s.ToString(); }
  static string Txt(IntPtr h) { var s = new System.Text.StringBuilder(1024); GetWindowText(h, s, 1024); return s.ToString(); }
  public static IntPtr Game(uint id) { uint fq; IntPtr f = GetForegroundWindow(); GetWindowThreadProcessId(f, out fq); if (fq == id && Cls(f) != "#32770") return f; f = IntPtr.Zero;   // (full screen: the one in front)
    EnumWindows((h, p) => { uint q; GetWindowThreadProcessId(h, out q); if (q == id && IsWindowVisible(h) && Cls(h) != "#32770") { RECT r; GetWindowRect(h, out r); if (r.r - r.l > 100) { f = h; return false; } } return true; }, IntPtr.Zero); return f; }
  public static string Boxes(uint id) { string t = ""; EnumWindows((h, p) => { uint q; GetWindowThreadProcessId(h, out q); if (q == id && IsWindowVisible(h) && Cls(h) == "#32770") { t += "[" + Txt(h) + "]"; EnumChildWindows(h, (c, x) => { t += " " + Txt(c); return true; }, IntPtr.Zero); } return true; }, IntPtr.Zero); return t; }
  public static bool Fg(IntPtr h) { return GetForegroundWindow() == h; }
  public static string Who() { uint q; IntPtr f = GetForegroundWindow(); GetWindowThreadProcessId(f, out q); return Cls(f) + " pid " + q; }
  public static void Show(IntPtr h, int c) { ShowWindow(h, c); }
  public static void Post(IntPtr h, uint m, int w, int l) { PostMessage(h, m, (IntPtr)w, (IntPtr)l); }
  public static bool Focus(IntPtr h) {
    uint q; IntPtr fg = GetForegroundWindow(); uint me = GetCurrentThreadId(), o = GetWindowThreadProcessId(fg, out q);
    if (o != 0 && o != me) AttachThreadInput(o, me, true);
    ShowWindow(h, IsIconic(h) ? 9 : 5); BringWindowToTop(h);
    if (GetForegroundWindow() != h) Keys(new ushort[] { 0x38 }, 10);   // one Alt tap lifts Windows' foreground lock for this switch
    SetForegroundWindow(h); if (o != 0 && o != me) AttachThreadInput(o, me, false);
    Thread.Sleep(150); return GetForegroundWindow() == h;
  }
  static void One(ushort k, uint up) { var d = new INPUT[1]; d[0].type = 1; d[0].ki.scan = (ushort)(k & 0x7f); d[0].ki.flags = 8 | up | ((k & 0x80) != 0 ? 1u : 0u); SendInput(1, d, Marshal.SizeOf(typeof(INPUT))); }
  public static void Keys(ushort[] ks, int ms) { foreach (var k in ks) { One(k, 0); Thread.Sleep(15); } Thread.Sleep(ms); for (int i = ks.Length - 1; i >= 0; i--) One(ks[i], 2); }
  [StructLayout(LayoutKind.Sequential)] struct PT { public int x, y; }
  [DllImport("user32.dll")] static extern bool ClientToScreen(IntPtr h, ref PT p);
  [DllImport("user32.dll")] static extern IntPtr WindowFromPoint(PT p);
  public static string Scr(IntPtr h, string f) {   // what the screen shows inside the client area: only while it is in front and nothing lies over its corners or middle
    RECT r; GetClientRect(h, out r); PT o = new PT(); ClientToScreen(h, ref o); if (GetForegroundWindow() != h) return "not in front: no picture";
    foreach (var q in new int[][] { new[]{2,2}, new[]{r.r-3,2}, new[]{2,r.b-3}, new[]{r.r-3,r.b-3}, new[]{r.r/2,r.b/2} }) { PT p; p.x = o.x + q[0]; p.y = o.y + q[1]; IntPtr w = WindowFromPoint(p); if (w != h) return "covered by " + Cls(w) + " at " + q[0] + "," + q[1]; }
    using (var b = new System.Drawing.Bitmap(r.r, r.b)) { using (var x = System.Drawing.Graphics.FromImage(b)) x.CopyFromScreen(o.x, o.y, 0, 0, b.Size); b.Save(f); return r.r + "x" + r.b; }
  }
  public static string Pic(IntPtr h, string f) {
    RECT r; GetClientRect(h, out r); int w = r.r, e = r.b; if (w < 1 || e < 1) return "no client area";
    using (var b = new System.Drawing.Bitmap(w, e)) { bool ok; using (var x = System.Drawing.Graphics.FromImage(b)) { IntPtr dc = x.GetHdc(); ok = PrintWindow(h, dc, 3); x.ReleaseHdc(dc); } b.Save(f); return w + "x" + e + (ok ? "" : " PrintWindow FAILED"); }
  }
}
'@
$K = @{ esc=1; '1'=2; '2'=3; '3'=4; tab=0x0f; s=0x1f; d=0x20; enter=0x1c; ctrl=0x1d; lshift=0x2a; z=0x2c; x=0x2d; c=0x2e; v=0x2f; alt=0x38; space=0x39; pause=0x45
        up=0xc8; down=0xd0; left=0xcb; right=0xcd; n8=0x48; n2=0x50; n4=0x4b; n6=0x4d; f1=0x3b; f2=0x3c; f3=0x3d; f4=0x3e; f5=0x3f; f6=0x40; f7=0x41; f8=0x42; f9=0x43; f10=0x44; f11=0x57; f12=0x58 }
"desktop $([Live]::Screen()) exe $(Split-Path $exe -Leaf) $((Get-FileHash $exe -Algorithm SHA256).Hash.Substring(0,12).ToLower())"
$th = [Live]::Start(); $t0 = Get-Date
$sp = @{ FilePath = $exe; WorkingDirectory = $g; PassThru = $true }; if ($ExeArgs) { $sp.ArgumentList = $ExeArgs }
$p = Start-Process @sp; $null = $p.Handle; [Live]::pid = [uint32]$p.Id
function now { '{0,6:N1}s' -f ((Get-Date) - $t0).TotalSeconds }
function win { [Live]::Game([uint32]$p.Id) }
function gone { $p.HasExited -or ((Get-Date) - $t0).TotalSeconds -gt $MaxS }
$script:fronted = $false; $script:abort = $false
function front {   # the game's window in front? once by us; afterwards only the person decides
    $h = win; if ($h -eq [IntPtr]::Zero) { return $false }
    if ([Live]::Fg($h)) { return $true }
    if (!$script:fronted) { $script:fronted = $true; $ok = [Live]::Focus($h); "$(now) window brought to the front: $ok" | Out-Host; if ($ok) { return $true } }
    $e = (Get-Date).AddSeconds($FocusS); "$(now) another window is in front ($([Live]::Who())): waiting" | Out-Host
    while (!(gone) -and (Get-Date) -lt $e) { Start-Sleep -Milliseconds 200; if ([Live]::Fg((win))) { "$(now) back" | Out-Host; return $true } }
    $script:abort = $true; return $false
}
$e = (Get-Date).AddSeconds(30); while (!$p.HasExited -and (win) -eq [IntPtr]::Zero -and (Get-Date) -lt $e) { Start-Sleep -Milliseconds 100; $b = [Live]::Boxes([uint32]$p.Id); if ($b) { break } }
"$(now) window: $((win) -ne [IntPtr]::Zero)"
$n = 0
foreach ($tok in ($Script -split '\s+' | Where-Object { $_ })) {
    if ((gone) -or $script:abort) { "$(now) stopped before '$tok'"; break }
    $b = [Live]::Boxes([uint32]$p.Id); if ($b) { "$(now) MESSAGE BOX: $b"; break }
    $head, $rest = $tok -split ':', 2
    switch -Regex ($head) {
        '^wait$'    { $e = (Get-Date).AddMilliseconds([int]$rest); while (!(gone) -and (Get-Date) -lt $e) { Start-Sleep -Milliseconds 50 } }
        '^pic$'     { $n++; $f = '{0:d2}-{1}.png' -f $n, $rest; "$(now) pic $f $([Live]::Pic((win), "$Out\$f"))" }
        '^front$'   { $r = front; "$(now) in front: $r" }
        '^scr$'     { $n++; $f = '{0:d2}-{1}.png' -f $n, $rest; "$(now) scr $f $([Live]::Scr((win), "$Out\$f"))" }
        '^close$'   { [Live]::Post((win), 0x10, 0, 0); "$(now) WM_CLOSE" }
        '^min$'     { [Live]::Show((win), 6); "$(now) minimised" }
        '^restore$' { $r = [Live]::Focus((win)); "$(now) restored, in front: $r" }
        '^snap$'    { [Live]::Post((win), 0x101, 0x2C, 0xC1370001 -bor 0); "$(now) Print Screen" }
        '^state$'   { $p.Refresh(); "$(now) private $([int]($p.PrivateMemorySize64/1MB)) MB, handles $($p.HandleCount), threads $($p.Threads.Count), cpu $([int]$p.TotalProcessorTime.TotalSeconds) s, desktop $([Live]::Screen()), mixer entries $([Live]::sessions) (muted before: $([Live]::wasMuted)), peak $('{0:N3}' -f [Live]::peak) $([Live]::err)"; [Live]::peak = 0 }
        default {
            $m = [regex]::Match($tok, '^([^:*]+)(?::(\d+))?(?:\*(\d+)(?:/(\d+))?)?$'); if (!$m.Success) { "BAD TOKEN $tok"; break }
            $ks = [uint16[]]@($m.Groups[1].Value -split '\+' | ForEach-Object { if ($K.ContainsKey($_)) { $K[$_] } else { "UNKNOWN KEY $_" | Out-Host; 0 } })
            $hold = if ($m.Groups[2].Success) { [int]$m.Groups[2].Value } else { 80 }; $cnt = if ($m.Groups[3].Success) { [int]$m.Groups[3].Value } else { 1 }
            $ev = if ($m.Groups[4].Success) { [int]$m.Groups[4].Value } elseif ($cnt -gt 1) { 400 } else { 120 }
            for ($i = 0; $i -lt $cnt -and !(gone) -and !$script:abort; $i++) { if (front) { [Live]::Keys($ks, $hold); Start-Sleep -Milliseconds $ev } }
        }
    }
}
if ($script:abort) { "FOCUS LOST: script ended early" }
if (!$p.HasExited) { $b = [Live]::Boxes([uint32]$p.Id); if ($b) { "MESSAGE BOX: $b" } elseif ((win) -ne [IntPtr]::Zero) { [Live]::Post((win), 0x10, 0, 0); "$(now) closing the window" }
    if (!$p.WaitForExit(10000)) { "$(now) STILL RUNNING: pid $($p.Id) stopped"; $p.Kill(); $p.WaitForExit() } }
"$(now) exit code $($p.ExitCode) (0x$('{0:x8}' -f $p.ExitCode)), desktop $([Live]::Screen())"
[Live]::stop = $true; Start-Sleep -Milliseconds 50
foreach ($f in 'rhost.log', 'standalone_audit.txt') { if (Test-Path "$g\diorama-standalone\$f") { Copy-Item "$g\diorama-standalone\$f" "$Out\$f" -Force } }
"user\:"; Get-ChildItem $u -Recurse -File | ForEach-Object { '  {0} {1} {2:HH:mm:ss}' -f $_.Name, $_.Length, $_.LastWriteTime }
if (Test-Path "$u\$($T[1])") { Copy-Item "$u\$($T[1])" "$Out\$($T[1])" -Force }
Copy-Item "$g\diorama-standalone\shot_*" $Out -Force -ErrorAction SilentlyContinue
