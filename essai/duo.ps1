# Deux compagnons ensemble sur un vrai Windows : leurs jeux en images, et leur poids au bout d'un long moment.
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
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowTextW(IntPtr w, StringBuilder s, int n);
    public static string Name(IntPtr w) { var t = new StringBuilder(99); GetWindowTextW(w, t, 99); return t.ToString(); }
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern IntPtr GetPropW(IntPtr w, string name);
    public static int With(IntPtr w) { return (int)GetPropW(w, "With"); }
    [DllImport("user32.dll")] public static extern uint GetGuiResources(IntPtr process, uint kind);
    public static void Escape(IntPtr w) { PostMessageW(w, 0x100, (IntPtr)0x1B, IntPtr.Zero); }
    [DllImport("user32.dll", CharSet = CharSet.Unicode, EntryPoint = "GetPropW")] static extern IntPtr Prop(IntPtr w, string name);
    public static int Word(IntPtr w) { return (int)Prop(w, "Word"); }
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
        $r = [W]::Box((Pet 'Kiro')); $x = [Math]::Max(0, [Math]::Min(1920 - $w, [int](($r.Left + $r.Right) / 2 - $w / 2))); $y = [Math]::Max(0, [Math]::Min(1080 - $h, $r.Bottom - $h + 24))
        $g.CopyFromScreen($x, $y, [int](($i % 6) * $w), [int]([Math]::Floor($i / 6) * $h), [System.Drawing.Size]::new($w, $h))
        $wait = ($i + 1) * $every - $clock.ElapsedMilliseconds; if ($wait -gt 0) { Start-Sleep -Milliseconds $wait }
    }
    $sheet.Save("$out/$name.jpg", $jpeg, $quality); $g.Dispose(); $sheet.Dispose()
}
function Pet($name) { foreach ($w in [W]::All('GribouillePet')) { if ([W]::Name($w) -eq $name) { return $w } } }
function Bubble { @([W]::All('GribouilleBubble') | Sort-Object { $b = [W]::Box($_); $b.Left - $b.Right })[0] }
function Press($x, $up) { [W]::ClickUp((Bubble), $x, $up); Start-Sleep -Milliseconds 700 }
function Busy { [W]::With((Pet 'Kiro')) -ne 0 -or [W]::With((Pet 'Bambou')) -ne 0 }
function Wait([scriptblock]$test, $seconds) { $c = [Diagnostics.Stopwatch]::StartNew(); while ($c.Elapsed.TotalSeconds -lt $seconds) { if (& $test) { return $true }; [W]::Nudge(); Start-Sleep -Milliseconds 200 }; $false }
function Weigh($when) {
    foreach ($p in Get-Process Kiro, Bambou) { Say ("{0} : {1} {2} Mo, {3} dessins, {4} fenêtres, {5:n1} s de processeur" -f $when, $p.Name, [int]($p.PrivateMemorySize64 / 1MB), [W]::GetGuiResources($p.Handle, 0), [W]::GetGuiResources($p.Handle, 1), $p.TotalProcessorTime.TotalSeconds) }
}
$key = 'HKCU:\Software\Gribouille'
foreach ($id in 'test-kiro', 'test-bambou') {
    New-Item "$key\$id" -Force | Out-Null
    Set-ItemProperty "$key\$id" -Name Memory -Value 'f=2000;s=50;r=40;'
    Set-ItemProperty "$key\$id" -Name AskedAutostart -Value 1 -Type DWord
}
(New-Object -ComObject Shell.Application).MinimizeAll()
Start-Process build/Kiro.exe; Start-Sleep 3; Start-Process build/Bambou.exe; Start-Sleep 10
Weigh 'au début'
$families = [ordered]@{ jouer = 62, 262; musique = 147, 262; complices = 233, 262; gentils = 62, 197; betises = 147, 197; surprise = 233, 197 }
foreach ($family in $families.Keys) {
    [void](Wait { -not (Busy) } 60); Start-Sleep 2
    [W]::Right((Pet 'Kiro')); Start-Sleep 1; if ($family -eq 'jouer') { Grab 'menu' 1300 400 620 680 }
    Press 120 284; if ($family -eq 'jouer') { Grab 'copain' 1300 400 620 680 }
    $at = $families[$family]; Press $at[0] $at[1]
    $both = Wait { [W]::With((Pet 'Kiro')) -ne 0 -and [W]::With((Pet 'Bambou')) -ne 0 } 25
    Say "$family : ensemble $both"
    Start-Sleep 1; foreach ($i in 1..3) { Strip "$family-$i" 18 220 }
    if ($family -eq 'betises') {
        # Attrapé au milieu, l'autre ne reste pas à l'attendre.
        $b = [W]::Box((Pet 'Kiro')); [void][W]::SetCursorPos([int](($b.Left + $b.Right) / 2), $b.Top + 90); Start-Sleep -Milliseconds 200; [W]::Down(); Start-Sleep -Milliseconds 200
        foreach ($i in 1..20) { [void][W]::SetCursorPos([int](($b.Left + $b.Right) / 2) - 6 * $i, $b.Top + 90 - 12 * $i); Start-Sleep -Milliseconds 20 }
        Strip 'attrape' 6 250; [W]::Up()
        Say "attrapé : seuls à nouveau $(Wait { -not (Busy) } 10)"; Start-Sleep 3
    }
    Say "$family : fini $(Wait { -not (Busy) } 60), Kiro en $([W]::Box((Pet 'Kiro')).Left), Bambou en $([W]::Box((Pet 'Bambou')).Left)"
}
Weigh 'après les jeux'
# Le menu et la page des copains, quarante fois.
foreach ($i in 1..40) { [W]::Right((Pet 'Kiro')); Start-Sleep -Milliseconds 250; [W]::ClickUp((Bubble), 120, 284); Start-Sleep -Milliseconds 250; [W]::ClickUp((Bubble), 77, 44); Start-Sleep -Milliseconds 150; [W]::Right((Pet 'Kiro')); Start-Sleep -Milliseconds 250 }
Weigh 'après quarante menus'
foreach ($b in [W]::All('GribouilleBubble')) { [W]::Escape($b) }; Start-Sleep 1; Grab 'avant-seuls' 1300 400 620 680
# Puis on les laisse vivre, quelqu'un devant l'ordinateur.
$clock = [Diagnostics.Stopwatch]::StartNew(); $was = $false; $times = 0; $next = 0; $frees = @{}
while ($clock.Elapsed.TotalMinutes -lt 11) {
    [W]::Nudge(); $now = Busy
    if ($now -and -not $was) { $times++; if ($times -le 4) { Start-Sleep 3; Strip "seuls-$times" 18 250 } }
    $was = $now; $free = '{0}{1}' -f ([W]::Word((Pet 'Kiro')) -shr 16 -band 1), ([W]::Word((Pet 'Bambou')) -shr 16 -band 1); $frees[$free] = 1 + $frees[$free]
    if ($clock.Elapsed.TotalMinutes -ge $next) { Weigh "minute $next"; Grab "minute-$next" 1300 400 620 680; $next += 2 }
    Start-Sleep -Milliseconds 300
}
Say "d'eux-mêmes, ils ont joué $times fois en 11 minutes"
Say ('libres (Kiro, Bambou) : ' + (($frees.Keys | Sort-Object | ForEach-Object { "$_ = $($frees[$_])" }) -join ', '))
Weigh 'à la fin'
Get-WinEvent -FilterHashtable @{LogName='Application'; ProviderName='Application Error'; StartTime=(Get-Date).AddHours(-1)} -ErrorAction Ignore | ForEach-Object { Say "PLANTAGE $($_.Message)" }
