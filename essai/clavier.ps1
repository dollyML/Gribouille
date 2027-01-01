# Qui a le clavier avant, pendant et après son menu, quand aucune fenêtre n'est ouverte ?
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @'
using System; using System.Text; using System.Diagnostics; using System.Threading; using System.Collections.Generic; using System.Runtime.InteropServices;
public static class K {
    delegate bool Each(IntPtr w, IntPtr d);
    [DllImport("user32.dll")] static extern bool EnumWindows(Each e, IntPtr d);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassNameW(IntPtr w, StringBuilder s, int n);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowTextW(IntPtr w, StringBuilder s, int n);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr w);
    [DllImport("user32.dll")] static extern bool IsIconic(IntPtr w);
    [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] static extern IntPtr GetShellWindow();
    [DllImport("user32.dll")] static extern int GetWindowLongW(IntPtr w, int i);
    [DllImport("dwmapi.dll")] static extern int DwmGetWindowAttribute(IntPtr w, int a, out int v, int n);
    [DllImport("user32.dll")] static extern bool SetCursorPos(int x, int y);
    [DllImport("user32.dll")] static extern void mouse_event(uint f, int a, int b, int c, IntPtr e);
    [DllImport("user32.dll")] public static extern bool PostMessageW(IntPtr w, uint m, IntPtr a, IntPtr b);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr w, out uint id);
    [StructLayout(LayoutKind.Sequential)] struct Rect { public int Left, Top, Right, Bottom; }
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr w, out Rect r);
    static string Name(IntPtr w) {
        var k = new StringBuilder(99); var t = new StringBuilder(99); GetClassNameW(w, k, 99); GetWindowTextW(w, t, 99); Rect r; GetWindowRect(w, out r);
        uint id; GetWindowThreadProcessId(w, out id); string p = "?"; try { p = Process.GetProcessById((int)id).ProcessName; } catch (Exception) { }
        int c = 0; DwmGetWindowAttribute(w, 14, out c, 4);
        return k + " '" + t + "' " + p + " " + r.Left + "," + r.Top + " " + (r.Right - r.Left) + "x" + (r.Bottom - r.Top) + (IsIconic(w) ? " réduite" : "") + (c != 0 ? " endormie" : "") + " ex" + GetWindowLongW(w, -20).ToString("x");
    }
    public static string Front() { var w = GetForegroundWindow(); return w == IntPtr.Zero ? "(personne)" : Name(w); }
    public static string Shell() { return Name(GetShellWindow()); }
    public static string All() { var s = new List<string>(); EnumWindows((w, _) => { Rect r; GetWindowRect(w, out r); int c = 0; DwmGetWindowAttribute(w, 14, out c, 4); if (IsWindowVisible(w) && c == 0 && r.Right > r.Left) s.Add(Name(w)); return true; }, IntPtr.Zero); return string.Join("\n", s); }
    public static IntPtr First(string kind) { var f = IntPtr.Zero; EnumWindows((w, _) => { var k = new StringBuilder(99); GetClassNameW(w, k, 99); if (k.ToString() != kind || !IsWindowVisible(w)) return true; f = w; return false; }, IntPtr.Zero); return f; }
    public static void Touch(int x, int y, uint down) { SetCursorPos(x, y); Thread.Sleep(150); mouse_event(down, 0, 0, 0, IntPtr.Zero); Thread.Sleep(80); mouse_event(down * 2, 0, 0, 0, IntPtr.Zero); }
    public static void Right() { Rect r; GetWindowRect(First("GribouillePet"), out r); Touch((r.Left + r.Right) / 2, r.Top + 93, 8); }
    public static void Hug() { Rect r; GetWindowRect(First("GribouilleBubble"), out r); Touch(r.Left + 77, r.Bottom - 183, 2); }
    public static void Sweep() { EnumWindows((w, _) => { var k = new StringBuilder(99); GetClassNameW(w, k, 99); if (k.ToString() != "#32770" || !IsWindowVisible(w)) return true; uint id; GetWindowThreadProcessId(w, out id); try { var p = Process.GetProcessById((int)id); if (p.ProcessName != "explorer") p.Kill(); } catch (Exception) { PostMessageW(w, 0x10, IntPtr.Zero, IntPtr.Zero); } return true; }, IntPtr.Zero); }
    public static void Key(byte a, byte b) { keybd_event(a, 0, 0, IntPtr.Zero); keybd_event(b, 0, 0, IntPtr.Zero); Thread.Sleep(50); keybd_event(b, 0, 2, IntPtr.Zero); keybd_event(a, 0, 2, IntPtr.Zero); }
    [DllImport("user32.dll")] static extern void keybd_event(byte k, byte s, uint f, IntPtr e);
}
'@
New-Item -ItemType Directory -Force out | Out-Null
$shell = New-Object -ComObject Shell.Application
function Say($title, $text) { Write-Host "::notice title=$title::$($text -replace '%','%25' -replace "`r",'' -replace "`n",'%0A')" }
function Shot($name) { $a = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds; $p = [System.Drawing.Bitmap]::new($a.Width, $a.Height); [System.Drawing.Graphics]::FromImage($p).CopyFromScreen($a.Location, [System.Drawing.Point]::Empty, $a.Size); $p.Save("$pwd/out/$name.png") }
function Try-Hug($title, [switch]$list) {
    $text = @(); if ($list) { $text += "TOUT :", [K]::All(), '' }
    $text += "avant        $([K]::Front())"
    [K]::Right(); Start-Sleep 1; $text += "menu ouvert  $([K]::Front())"
    [K]::Hug(); $clock = [Diagnostics.Stopwatch]::StartNew(); $last = ''
    while ($clock.ElapsedMilliseconds -lt 4000) { $f = [K]::Front(); if ($f -ne $last) { $text += '{0,5} ms     {1}' -f $clock.ElapsedMilliseconds, $f; $last = $f }; Start-Sleep -Milliseconds 15 }
    Shot ($title -replace '\W+', '-'); Say $title ($text -join "`n"); Start-Sleep 5
}
Set-DisplayResolution -Width 1920 -Height 1080 -Force
Start-Process build/Kiro.exe; Start-Sleep 14
[void][K]::PostMessageW([K]::First('GribouilleBubble'), 0x100, [IntPtr]0x1B, [IntPtr]::Zero); Start-Sleep 5
Say 'bureau' "$([K]::Shell())"
$shell.MinimizeAll(); Start-Sleep 2; Try-Hug '1 tout réduit, tel quel' -list
[K]::Sweep(); Start-Sleep 2; $shell.MinimizeAll(); Start-Sleep 2; Try-Hug '2 sans les messages de la machine' -list
Start-Process notepad; Start-Sleep 5; $shell.MinimizeAll(); Start-Sleep 2; Try-Hug '3 Bloc-notes réduit'
[K]::Touch(700, 500, 2); Start-Sleep 1; Try-Hug '4 après un clic sur le bureau'
$note = [K]::First('Notepad'); [void][K]::PostMessageW($note, 0x112, [IntPtr]0xF120, [IntPtr]::Zero); Start-Sleep 2; Try-Hug '5 Bloc-notes ouvert'
[K]::Key(0x5B, 0x44); Start-Sleep 2; Try-Hug '6 après Windows D' -list
