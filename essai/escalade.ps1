# La musique, les appels et les fenêtres, sur un vrai Windows avec une carte son virtuelle.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @'
using System; using System.Text; using System.Collections.Generic; using System.Runtime.InteropServices;
public static class W {
    delegate bool Each(IntPtr w, IntPtr d);
    [DllImport("user32.dll")] static extern bool EnumWindows(Each e, IntPtr d);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassNameW(IntPtr w, StringBuilder s, int n);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr w);
    [DllImport("user32.dll")] static extern bool PostMessageW(IntPtr w, uint m, IntPtr a, IntPtr b);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
    [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
    [DllImport("user32.dll")] static extern void mouse_event(uint f, int a, int b, int c, IntPtr e);
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr w, out Rect r);
    [DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr w, int x, int y, int cx, int cy, bool again);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr w);
    [StructLayout(LayoutKind.Sequential)] public struct Rect { public int Left, Top, Right, Bottom; }
    public static Rect Box(IntPtr w) { Rect r; GetWindowRect(w, out r); return r; }
    public static List<IntPtr> All(string kind) {
        var found = new List<IntPtr>();
        EnumWindows((w, _) => { var k = new StringBuilder(99); GetClassNameW(w, k, 99); if (k.ToString() == kind && IsWindowVisible(w)) found.Add(w); return true; }, IntPtr.Zero);
        return found;
    }
    public static void Nudge() { mouse_event(1, 1, 0, 0, IntPtr.Zero); mouse_event(1, -1, 0, 0, IntPtr.Zero); }
    static void Send(IntPtr w, uint m, int x, int y) { PostMessageW(w, m, IntPtr.Zero, (IntPtr)(y << 16 | x)); }
    public static void ClickUp(IntPtr w, int x, int up) { Rect r = Box(w); int y = r.Bottom - r.Top - up; Send(w, 0x201, x, y); System.Threading.Thread.Sleep(100); Send(w, 0x202, x, y); }
    public static void Right(IntPtr w) { Send(w, 0x205, 70, 90); }
    public static void Close(IntPtr w) { PostMessageW(w, 0x10, IntPtr.Zero, IntPtr.Zero); }
    public static void Down() { mouse_event(2, 0, 0, 0, IntPtr.Zero); }
    public static void Up() { mouse_event(4, 0, 0, 0, IntPtr.Zero); }
}
'@
[void][W]::SetProcessDPIAware()
try { Set-DisplayResolution -Width 1920 -Height 1080 -Force } catch { }
$out = New-Item -ItemType Directory -Force out
$jpeg = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object MimeType -eq 'image/jpeg'
$quality = [System.Drawing.Imaging.EncoderParameters]::new(1); $quality.Param[0] = [System.Drawing.Imaging.EncoderParameter]::new([System.Drawing.Imaging.Encoder]::Quality, [long]88)
function Say($what) { "$(Get-Date -Format HH:mm:ss) $what" | Add-Content "$out/journal.txt" }
function Grab($name, $x = 0, $y = 0, $w = 1920, $h = 1080) { $f = [System.Drawing.Bitmap]::new($w, $h); $g = [System.Drawing.Graphics]::FromImage($f); $g.CopyFromScreen($x, $y, 0, 0, $f.Size); $f.Save("$out/$name.jpg", $jpeg, $quality); $g.Dispose(); $f.Dispose() }
# Des images très rapprochées, côte à côte : pour juger d'un geste.
function Strip($name, $count, $every, $w = 300, $h = 260) {
    $sheet = [System.Drawing.Bitmap]::new([int]($w * 6), [int]($h * [Math]::Ceiling($count / 6))); $g = [System.Drawing.Graphics]::FromImage($sheet)
    $clock = [Diagnostics.Stopwatch]::StartNew()
    for ($i = 0; $i -lt $count; $i++) {
        $r = [W]::Box((Pet)); $x = [Math]::Max(0, [Math]::Min(1920 - $w, [int](($r.Left + $r.Right) / 2 - $w / 2))); $y = [Math]::Max(0, [Math]::Min(1080 - $h, $r.Bottom - $h + 24))
        $g.CopyFromScreen($x, $y, [int](($i % 6) * $w), [int]([Math]::Floor($i / 6) * $h), [System.Drawing.Size]::new($w, $h))
        $wait = ($i + 1) * $every - $clock.ElapsedMilliseconds; if ($wait -gt 0) { Start-Sleep -Milliseconds $wait }
    }
    $sheet.Save("$out/$name.jpg", $jpeg, $quality); $g.Dispose(); $sheet.Dispose()
}
function Pet { [W]::All('GribouillePet')[0] }
function Bubble { [W]::All('GribouilleBubble')[0] }
function Menu { [W]::Nudge(); [W]::Right((Pet)); Start-Sleep 1 }
function Press($x, $up) { [W]::ClickUp((Bubble), $x, $up); Start-Sleep -Milliseconds 800 }
$key = 'HKCU:\Software\Gribouille'
function Memory { (Get-ItemProperty "$key\test-kiro").Memory }
function Fresh($memory) {
    Get-Process Kiro -ErrorAction Ignore | Stop-Process -Force; Start-Sleep 1
    Remove-Item $key -Recurse -ErrorAction Ignore
    New-Item "$key\test-kiro" -Force | Out-Null
    Set-ItemProperty $key -Name Dance -Value 1 -Type DWord
    Set-ItemProperty "$key\test-kiro" -Name Memory -Value $memory
    Set-ItemProperty "$key\test-kiro" -Name AskedAutostart -Value 1 -Type DWord
    Start-Process build/Kiro.exe; Start-Sleep 5
}
(New-Object -ComObject Shell.Application).MinimizeAll()
Start-Sleep 1
$rest = "f=2000;s=50;r=40;"
function Up { 1032 - [W]::Box((Pet)).Bottom }
# Une image toutes les 250 ms, jusqu'à ce qu'il soit assis en haut, ou redescendu.
function Watch($name, $seconds, $w = 420, $h = 300) {
    $clock = [Diagnostics.Stopwatch]::StartNew(); $top = 0; $i = 0
    while ($clock.Elapsed.TotalSeconds -lt $seconds) { Strip "$name-$i" 12 250 $w $h; $top = [Math]::Max($top, (Up)); $i++ }
    Say "$name : monté de $top pixels"
}
function Ask { Menu; Press 77 104; Press 75 396 }
function Note($x, $y, $w, $h) { Start-Process notepad; Start-Sleep 4; $n = [W]::All('Notepad')[0]; [void][W]::MoveWindow($n, $x, $y, $w, $h, $true); Start-Sleep 2; $n }

Say '— Une fenêtre qui flotte, à sa gauche'
Fresh $rest; $note = Note 700 350 800 480
Ask; Watch 'a-flotte' 15; Grab 'a-flotte'
Say '— On la déplace vers la gauche'
for ($i = 0; $i -lt 30; $i++) { [void][W]::MoveWindow($note, 700 - 10 * $i, 350, 800, 480, $true); Start-Sleep -Milliseconds 16 }
Start-Sleep 1; Grab 'a-deplacee'
Say '— Collée en haut de l''écran, sur la moitié gauche'
Fresh $rest; [void][W]::MoveWindow($note, 0, 0, 960, 1032, $true); Start-Sleep 2
Ask; Watch 'b-collee' 18; Grab 'b-collee'
Say '— Sans rien lui demander, avec deux fenêtres et un voisin'
[void][W]::MoveWindow($note, 300, 420, 700, 500, $true)
Start-Process msedge '--no-first-run --hide-crash-restore-bubble --window-size=620,560 --window-position=1080,300 --app=about:blank'; Start-Sleep 5
Fresh $rest; Start-Process build/En.exe; Start-Sleep 4
$clock = [Diagnostics.Stopwatch]::StartNew(); $was = @{}
while ($clock.Elapsed.TotalSeconds -lt 420) {
    [W]::Nudge()
    foreach ($p in [W]::All('GribouillePet')) {
        $b = [W]::Box($p); $up = (1032 - $b.Bottom) -gt 60
        if ($was["$p"] -ne $up) { $was["$p"] = $up; Say "$([int]$clock.Elapsed.TotalSeconds) s : $p $(if ($up) { 'monte' } else { 'est en bas' }) x=$([int](($b.Left + $b.Right) / 2))"; }
    }
    if ([int]$clock.Elapsed.TotalSeconds % 30 -eq 0) { Grab "c-$([int]$clock.Elapsed.TotalSeconds)"; Start-Sleep 1 }
    Start-Sleep -Milliseconds 400
}
