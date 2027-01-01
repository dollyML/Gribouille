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
$today = (Get-Date).Month * 100 + (Get-Date).Day
# Missions du jour : écouter 5 minutes de musique, le faire grimper, le poser sur une fenêtre.
$memory = "f=2000;s=50;r=40;n=$today;m=131223;p=0;k=5;c=40b0000000000000;c=10b0000000000000;"
Say "son : $((Get-CimInstance Win32_SoundDevice | ForEach-Object Name) -join ', ')"
Fresh $memory
[void][W]::SetCursorPos(900, 300)
Grab 'a0-bureau'

Say '— Silence : rien à entendre'
& build/ecoute.exe 6 | Add-Content "$out/journal.txt"
Say '— Un morceau à 118 battements par minute'
$player = [System.Media.SoundPlayer]::new("$pwd/build/morceau.wav"); $player.PlayLooping()
$probe = Start-Process build/ecoute.exe 40 -NoNewWindow -PassThru -RedirectStandardOutput "$out/musique.txt"
Start-Sleep 14; [W]::Nudge()
Strip 'b1-danse' 24 128
Start-Sleep 6; [W]::Nudge(); Strip 'b2-danse' 24 128
Grab 'b3-danse'
$probe.WaitForExit()
Start-Sleep 30; [W]::Nudge(); Strip 'b4-danse' 24 128
Start-Sleep 25
Say "mémoire pendant la musique : $(Memory)"
$player.Stop(); Start-Sleep 7
Strip 'b5-apres' 6 300

Say '— Un casque branché au milieu du morceau, puis débranché'
Say ((& build/sortie.exe) -join ', ')
Fresh $memory
$probe = Start-Process build/ecoute.exe 54 -NoNewWindow -PassThru -RedirectStandardOutput "$out/casque.txt"
Start-Sleep 1; $player.PlayLooping()
Start-Sleep 17; Say "branché : $((& build/sortie.exe 1) -join ', ')"
Start-Sleep 1; Strip 'f1-branche' 6 300; Start-Sleep 11; [W]::Nudge(); Strip 'f2-danse' 6 300
Start-Sleep 2; Say "débranché : $((& build/sortie.exe 0) -join ', ')"
Start-Sleep 13; [W]::Nudge(); Strip 'f3-danse' 6 300
$probe.WaitForExit(); $player.Stop(); Say ((& build/sortie.exe) -join ', ')
Start-Sleep 7

Say '— Un programme d''appels sonne 7 secondes, puis prend le micro'
$probe = Start-Process build/ecoute.exe 26 -NoNewWindow -PassThru -RedirectStandardOutput "$out/appel.txt"
Start-Sleep 2
$call = Start-Process build/Discord.exe "$pwd/build/sonnerie.wav", 7, 10 -WindowStyle Hidden -PassThru
Start-Sleep 3; [W]::Nudge(); Strip 'c1-sonne' 12 200; Grab 'c1-sonne-tout'
Start-Sleep 5; Strip 'c2-appel' 6 400
$call.WaitForExit(); Start-Sleep 2; Strip 'c3-fini' 6 400
$probe.WaitForExit()

Say '— Un appel dans le navigateur'
Start-Process python -ArgumentList '-m', 'http.server', '8124', '--directory', "$pwd/essai" -WindowStyle Hidden; Start-Sleep 2
$probe = Start-Process build/ecoute.exe 22 -NoNewWindow -PassThru -RedirectStandardOutput "$out/navigateur.txt"
Start-Process msedge '--no-first-run --hide-crash-restore-bubble --use-fake-ui-for-media-stream --window-size=900,500 --window-position=300,200 --app=http://localhost:8124/appel.html'
Start-Sleep 14; [W]::Nudge(); Strip 'd1-navigateur' 6 400; Grab 'd1-navigateur-tout'
$probe.WaitForExit()
Get-Process msedge -ErrorAction Ignore | Stop-Process -Force; Start-Sleep 3

Say '— Les fenêtres : le Bloc-notes, puis l''Explorateur'
Fresh $memory
foreach ($app in 'notepad', 'explorer') {
    if ($app -eq 'notepad') { Start-Process notepad; $kind = 'Notepad' } else { Start-Process explorer 'C:\'; $kind = 'CabinetWClass' }
    Start-Sleep 5
    $window = [W]::All($kind)[0]; if (-not $window) { Say "pas de fenêtre $kind"; continue }
    [void][W]::MoveWindow($window, 950, 420, 760, 560, $true); [void][W]::SetForegroundWindow($window); Start-Sleep 2
    Menu; Grab "e0-$app-menu" 1400 560 520 520; Press 77 104; Grab "e0-$app-jouer" 1400 560 520 520; Press 75 364
    Start-Sleep 1; Strip "e1-$app-grimpe" 30 330
    Start-Sleep 2; Grab "e2-$app-assis"
    Say "$app : mémoire $(Memory)"
    # On la déplace par sa barre de titre, à la souris.
    [void][W]::SetCursorPos(1150, 436); Start-Sleep -Milliseconds 300; [W]::Down()
    for ($i = 1; $i -le 30; $i++) { [void][W]::SetCursorPos(1150 - 12 * $i, 436 - 5 * $i); Start-Sleep -Milliseconds 25 }
    Grab "e3-$app-glisse"; [W]::Up(); Start-Sleep 1; Strip "e4-$app-apres" 6 200; Grab "e4-$app-tout"
    [W]::Close($window); Strip "e5-$app-tombe" 18 110
    Start-Sleep 9
}
Say "mémoire à la fin : $(Memory)"
Get-Process Kiro | ForEach-Object { Say "Kiro : $([int]$_.TotalProcessorTime.TotalSeconds) s de calcul en $([int]((Get-Date) - $_.StartTime).TotalSeconds) s, $([int]($_.WorkingSet64 / 1MB)) Mo" }
