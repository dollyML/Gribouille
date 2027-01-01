# Le film et les images de la fiche, sur un vrai Windows à 150 %, avec une vraie souris.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @'
using System; using System.Text; using System.Diagnostics; using System.Threading; using System.Collections.Generic; using System.Runtime.InteropServices;
public static class W {
    delegate bool Each(IntPtr w, IntPtr d);
    [DllImport("user32.dll")] static extern bool EnumWindows(Each e, IntPtr d);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassNameW(IntPtr w, StringBuilder s, int n);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr w);
    [DllImport("user32.dll")] public static extern bool PostMessageW(IntPtr w, uint m, IntPtr a, IntPtr b);
    [DllImport("user32.dll")] static extern void mouse_event(uint f, int a, int b, int c, IntPtr e);
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr w, out Rect r);
    [DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr w, IntPtr after, int x, int y, int cx, int cy, uint flags);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr w);
    [DllImport("user32.dll")] public static extern uint GetDpiForWindow(IntPtr w);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern bool SystemParametersInfoW(uint a, uint b, string c, uint d);
    [DllImport("user32.dll")] static extern IntPtr SetThreadDpiAwarenessContext(IntPtr c);
    [DllImport("user32.dll")] static extern bool SetProcessDpiAwarenessContext(IntPtr c);
    [DllImport("user32.dll")] static extern int GetDisplayConfigBufferSizes(uint flags, out uint paths, out uint modes);
    [DllImport("user32.dll")] static extern int QueryDisplayConfig(uint flags, ref uint paths, byte[] path, ref uint modes, byte[] mode, IntPtr topology);
    [DllImport("user32.dll")] static extern int DisplayConfigGetDeviceInfo(byte[] packet);
    [DllImport("user32.dll")] static extern int DisplayConfigSetDeviceInfo(byte[] packet);
    [StructLayout(LayoutKind.Sequential)] public struct Rect { public int Left, Top, Right, Bottom; }
    public static void Aware() { SetProcessDpiAwarenessContext((IntPtr)(-4)); SetThreadDpiAwarenessContext((IntPtr)(-4)); }
    // L'échelle de l'écran, en crans au-dessus de 100 % : le réglage « Échelle » de Windows.
    public static string Zoom(int steps) {
        uint np, nm; int a = GetDisplayConfigBufferSizes(2, out np, out nm);
        byte[] paths = new byte[72 * np], modes = new byte[64 * nm], get = new byte[32], set = new byte[24];
        int b = QueryDisplayConfig(2, ref np, paths, ref nm, modes, IntPtr.Zero);
        BitConverter.GetBytes(-3).CopyTo(get, 0); BitConverter.GetBytes(32).CopyTo(get, 4); Array.Copy(paths, 0, get, 8, 12);
        int c = DisplayConfigGetDeviceInfo(get);
        BitConverter.GetBytes(-4).CopyTo(set, 0); BitConverter.GetBytes(24).CopyTo(set, 4); Array.Copy(paths, 0, set, 8, 12); BitConverter.GetBytes(steps).CopyTo(set, 20);
        int d = DisplayConfigSetDeviceInfo(set);
        return "codes " + a + " " + b + " " + c + " " + d + ", crans " + BitConverter.ToInt32(get, 20) + " à " + BitConverter.ToInt32(get, 28) + ", avant " + BitConverter.ToInt32(get, 24);
    }
    public static Rect Box(IntPtr w) { Rect r; GetWindowRect(w, out r); return r; }
    public static IntPtr First(string kind) {
        var found = IntPtr.Zero;
        EnumWindows((w, _) => { var k = new StringBuilder(99); GetClassNameW(w, k, 99); if (k.ToString() != kind || !IsWindowVisible(w)) return true; found = w; return false; }, IntPtr.Zero);
        return found;
    }
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowTextW(IntPtr w, StringBuilder s, int n);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern bool SetWindowTextW(IntPtr w, string s);
    [DllImport("user32.dll")] static extern bool SetMenu(IntPtr w, IntPtr menu);
    // Le titre comme sur un PC dans cette langue, et sans la barre de menus anglaise.
    public static void Dress(IntPtr w, string title) { SetMenu(w, IntPtr.Zero); SetWindowTextW(w, title); }
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr w, out uint id);
    // Tout ce qui se voit à l'écran : « classe | titre | programme ».
    public static List<string> Seen() {
        var all = new List<string>();
        EnumWindows((w, _) => { var k = new StringBuilder(99); var t = new StringBuilder(99); GetClassNameW(w, k, 99); GetWindowTextW(w, t, 99); Rect r; GetWindowRect(w, out r); uint id; GetWindowThreadProcessId(w, out id); if (IsWindowVisible(w) && r.Right > r.Left && r.Bottom > r.Top && r.Right > 0 && r.Bottom > 0) { string p = "?"; try { p = Process.GetProcessById((int)id).ProcessName; } catch (Exception) { } all.Add(k + " | " + t + " | " + p + " | " + r.Left + "," + r.Top + " " + (r.Right - r.Left) + "x" + (r.Bottom - r.Top)); } return true; }, IntPtr.Zero);
        return all;
    }
    // La machine affiche parfois un message sur son fichier d'échange, puis ses réglages : on arrête ce programme.
    public static void Sweep() { EnumWindows((w, _) => { var k = new StringBuilder(99); GetClassNameW(w, k, 99); if (k.ToString() != "#32770" || !IsWindowVisible(w)) return true; uint id; GetWindowThreadProcessId(w, out id); try { var p = Process.GetProcessById((int)id); if (p.ProcessName != "explorer") p.Kill(); } catch (Exception) { PostMessageW(w, 0x10, IntPtr.Zero, IntPtr.Zero); } return true; }, IntPtr.Zero); }
    // La console de la machine d'essai n'a rien à faire dans la barre des tâches.
    [DllImport("user32.dll")] static extern bool ShowWindow(IntPtr w, int how);
    public static void HideConsole() { var w = First("CASCADIA_HOSTING_WINDOW_CLASS"); if (w != IntPtr.Zero) ShowWindow(w, 0); w = First("ConsoleWindowClass"); if (w != IntPtr.Zero) ShowWindow(w, 0); }
    // Comme sur un PC ordinaire : une fenêtre qu'on déplace se voit en entier.
    public static void DragFull() { SystemParametersInfoW(0x25, 1, null, 3); }
    public static void Place(IntPtr w, int x, int y, int cx, int cy) { SetWindowPos(w, IntPtr.Zero, x, y, cx, cy, 0x40); }
    public static void Post(IntPtr w, uint m, int a) { PostMessageW(w, m, (IntPtr)a, IntPtr.Zero); }
    public static void Wallpaper(string path) { SystemParametersInfoW(20, 0, path, 3); }
    // Une vraie souris : elle accélère, puis ralentit en arrivant.
    public static double X = 900, Y = 500;
    static void Move(double x, double y) { mouse_event(0x8001, (int)Math.Round(x * 65535 / 1919), (int)Math.Round(y * 65535 / 1079), 0, IntPtr.Zero); }
    public static void Go(double x, double y, double seconds) {
        double fx = X, fy = Y; var clock = Stopwatch.StartNew();
        for (;;) {
            double p = seconds <= 0 ? 1 : Math.Min(1, clock.Elapsed.TotalSeconds / seconds), e = p * p * (3 - 2 * p);
            X = fx + (x - fx) * e; Y = fy + (y - fy) * e - Math.Sin(p * Math.PI) * Math.Min(18, Math.Abs(x - fx) * 0.04);
            Move(X, Y);
            if (p >= 1) break;
            Thread.Sleep(8);
        }
        X = x; Y = y; Move(x, y);
    }
    public static void Straight(double x, double y, double seconds) {
        double fx = X, fy = Y; var clock = Stopwatch.StartNew();
        for (;;) { double p = Math.Min(1, clock.Elapsed.TotalSeconds / seconds), e = p * p * (3 - 2 * p); Move(X = fx + (x - fx) * e, Y = fy + (y - fy) * e); if (p >= 1) break; Thread.Sleep(8); }
    }
    public static void Down() { mouse_event(2, 0, 0, 0, IntPtr.Zero); }
    public static void Up() { mouse_event(4, 0, 0, 0, IntPtr.Zero); }
    public static void Click() { Down(); Thread.Sleep(70); Up(); }
    public static void Right() { mouse_event(8, 0, 0, 0, IntPtr.Zero); Thread.Sleep(70); mouse_event(16, 0, 0, 0, IntPtr.Zero); }
}
'@
[W]::Aware(); [W]::DragFull()
$out = (New-Item -ItemType Directory -Force out).FullName
function Say($what) { $line = "$(Get-Date -Format HH:mm:ss) $what"; Write-Host $line; $line | Add-Content "$out/journal.txt" }
function Try-It($what, [scriptblock]$do) { try { Say "== $what"; & $do } catch { Say "RATÉ $what : $_ (ligne $($_.InvocationInfo.ScriptLineNumber))"; Write-Host "::warning title=$what::$_ ligne $($_.InvocationInfo.ScriptLineNumber)"; Stop-Film } }

# ————— Le décor —————
try { Set-DisplayResolution -Width 1920 -Height 1080 -Force } catch { Say "résolution : $_" }
(New-Object -ComObject Shell.Application).MinimizeAll()
Set-Culture fr-FR
$explorer = 'HKCU:\Software\Microsoft\Windows\CurrentVersion'
Set-ItemProperty "$explorer\Search" -Name SearchboxTaskbarMode -Value 0 -Type DWord
Set-ItemProperty "$explorer\Explorer\Advanced" -Name ShowTaskViewButton -Value 0 -Type DWord
Set-ItemProperty "$explorer\Explorer\Advanced" -Name HideIcons -Value 1 -Type DWord
New-Item 'HKCU:\Software\Microsoft\Notepad' -Force | Out-Null
foreach ($pair in @(@('iPointSize', 170), @('fWrap', 1), @('StatusBar', 0), @('lfWeight', 400))) { Set-ItemProperty 'HKCU:\Software\Microsoft\Notepad' -Name $pair[0] -Value $pair[1] -Type DWord }
Set-ItemProperty 'HKCU:\Software\Microsoft\Notepad' -Name lfFaceName -Value 'Segoe Print'
Say "échelle : $([W]::Zoom(2))"
Start-Sleep 3
Get-Process explorer -ErrorAction Ignore | Stop-Process -Force; Start-Sleep 6
if (-not (Get-Process explorer -ErrorAction Ignore)) { Start-Process explorer; Start-Sleep 5 }
foreach ($name in 'jour', 'nuit') { $p = [System.Drawing.Image]::FromFile("$pwd/essai/fond-$name.png"); $p.Save("$out/../fond-$name.bmp", [System.Drawing.Imaging.ImageFormat]::Bmp); $p.Dispose() }
Start-Process build/fond.exe "`"$pwd/fond-jour.bmp`"", "`"$pwd/fond-nuit.bmp`""; Start-Sleep 2
$decor = [W]::First('Fond')
$bar = [W]::Box([W]::First('Shell_TrayWnd'))
$k = [W]::GetDpiForWindow([W]::First('Shell_TrayWnd')) / 96
Say "barre : $($bar.Top) à $($bar.Bottom), échelle $k"
[W]::Seen() | ForEach-Object { Say "avant : $_" }; [W]::Sweep(); [W]::HideConsole(); Start-Sleep 2; [W]::Seen() | ForEach-Object { Say "après : $_" }

# ————— Filmer, photographier —————
$script:film = $null
function Start-Film($name) {
    [W]::Sweep()
    $info = [System.Diagnostics.ProcessStartInfo]::new('ffmpeg', "-y -hide_banner -loglevel error -f gdigrab -framerate 30 -draw_mouse 1 -i desktop -c:v libx264 -preset ultrafast -crf 10 -pix_fmt yuv420p build/$name.mkv")
    $info.RedirectStandardInput = $true; $info.UseShellExecute = $false; $info.CreateNoWindow = $true; $info.WorkingDirectory = "$pwd"
    $script:film = [System.Diagnostics.Process]::Start($info); $script:take = $name
    Start-Sleep 2
    $script:clock = [System.Diagnostics.Stopwatch]::StartNew()
    [W]::Post($decor, 0x8001, 1); Start-Sleep -Milliseconds 200; [W]::Post($decor, 0x8001, 0)
    Start-Sleep -Milliseconds 500
}
function Mark($what) { if ($script:film) { "$script:take;$('{0:f3}' -f $script:clock.Elapsed.TotalSeconds);$what" | Add-Content "$out/reperes.csv" } }
function Stop-Film {
    if (-not $script:film) { return }
    Mark 'fin'
    $script:film.StandardInput.Write('q'); $script:film.StandardInput.Flush()
    if (-not $script:film.WaitForExit(15000)) { $script:film.Kill() }
    $script:film = $null
}
function Shot($name, $x = 0, $y = 0, $w = 1920, $h = 1080) {
    $f = [System.Drawing.Bitmap]::new($w, $h); $g = [System.Drawing.Graphics]::FromImage($f)
    $g.CopyFromScreen($x, $y, 0, 0, $f.Size); $f.Save("$out/$name.png"); $g.Dispose(); $f.Dispose()
}

# ————— Lui —————
function Pet { [W]::First('GribouillePet') }
function Middle { $b = [W]::Box((Pet)); ($b.Left + $b.Right) / 2 }
function Feet { [W]::Box((Pet)).Bottom }
function Go($x, $y, $time = 0.6) { [W]::Go($x, $y, $time) }
function Away($time = 0.5) { Go 620 420 $time }
function Press($x, $up, $wait = 1.0) { $b = [W]::Box([W]::First('GribouilleBubble')); Go ($b.Left + $x * $k) ($b.Bottom - $up * $k) 0.55; Start-Sleep -Milliseconds 180; [W]::Click(); Start-Sleep -Milliseconds ([int]($wait * 1000)) }
function Menu($wait = 1.1) { $b = [W]::Box((Pet)); Go (($b.Left + $b.Right) / 2) ($b.Bottom - 74 * $k) 0.7; Start-Sleep -Milliseconds 250; [W]::Right(); Start-Sleep -Milliseconds ([int]($wait * 1000)) }
function Shut { [W]::Post([W]::First('GribouilleBubble'), 0x100, 0x1B) }
$key = 'HKCU:\Software\Gribouille'
# Changer d'heure sans toucher à l'horloge, seulement de pays : la machine s'arrête si l'horloge saute.
$script:hours = 6
function Moment($when) {
    $night = $when -eq 'nuit'
    # À 14 heures de plus que Londres, on est déjà le 2 janvier : le bonnet de nuit remplace le chapeau de fête.
    if ($night) { while ([DateTime]::UtcNow.Hour -eq 9) { Start-Sleep 5 } }
    $script:hours = if ($night) { 14 } else { 6 }
    Set-TimeZone $(if ($night) { 'Line Islands Standard Time' } else { 'Bangladesh Standard Time' })
    $script:seasonal = [int]$night
    [W]::Post($decor, 0x8000, [int]$night); Start-Sleep 2
}
$today = { $d = [DateTime]::UtcNow.AddHours($script:hours); $d.Month * 100 + $d.Day }
function Stop-Him { Get-Process Kiro, En -ErrorAction Ignore | Stop-Process -Force; Start-Sleep 1 }
# $memory : son état avant qu'il arrive. `{0}` : la date du jour.
function Fresh($who, $memory, $wait = 7) {
    Stop-Him; [W]::Sweep()
    $id = @{ Kiro = 'test-kiro'; En = 'test-en' }[$who]
    Remove-Item $key -Recurse -ErrorAction Ignore
    New-Item "$key\$id" -Force | Out-Null
    Set-ItemProperty $key -Name Dance -Value 1 -Type DWord
    Set-ItemProperty $key -Name Size -Value 2 -Type DWord
    Set-ItemProperty $key -Name Seasonal -Value $script:seasonal -Type DWord
    Set-ItemProperty "$key\$id" -Name Memory -Value ($memory -f (& $today))
    Set-ItemProperty "$key\$id" -Name AskedAutostart -Value 1 -Type DWord
    Start-Process "build/$who.exe"; Start-Sleep $wait
}
function Notes($lang) {
    $file = if ($lang -eq 'fr') { 'Ma journée' } else { 'My day' }
    $text = if ($lang -eq 'fr') { "`r`n  Aujourd'hui :`r`n`r`n  - finir mon devoir`r`n  - appeler mamie`r`n  - arroser le basilic`r`n" } else { "`r`n  Today:`r`n`r`n  - finish my homework`r`n  - call grandma`r`n  - water the basil`r`n" }
    [IO.File]::WriteAllText("$pwd/build/$file.txt", $text, [Text.UTF8Encoding]::new($true))
    Start-Process notepad "`"$pwd/build/$file.txt`""; Start-Sleep 4
    $script:title = "$file.txt - $(if ($lang -eq 'fr') { 'Bloc-notes' } else { 'Notepad' })"
    $note = [W]::First('Notepad'); [W]::Dress($note, $script:title); $note
}
function Close-Notes { Get-Process notepad -ErrorAction Ignore | Stop-Process -Force; Start-Sleep 1 }
# Attend qu'il soit monté, assis et tranquille.
function Wait-Up($floor, $seconds = 30) { for ($end = (Get-Date).AddSeconds($seconds); (Get-Date) -lt $end; Start-Sleep -Milliseconds 100) { if ($floor - (Feet) -gt 380) { return } }; throw 'il n''est pas monté' }

# Attend qu'il soit rentré à sa place : un clic pendant qu'il marche tomberait à côté.
function Wait-Home($seconds = 40) {
    $last = -1; $still = 0
    for ($end = (Get-Date).AddSeconds($seconds); (Get-Date) -lt $end; Start-Sleep -Milliseconds 150) {
        $m = Middle; $still = if ($m -gt 1780 -and [Math]::Abs($m - $last) -lt 2) { $still + 1 } else { 0 }; $last = $m
        if ($still -ge 10) { return }
    }
    throw 'il n''est pas rentré'
}

# Ses missions : le caresser, le faire grimper, étudier. Un renard adulte avec son bandana, et un chien.
$stars = 'f=2000;s=50;r=40;n={0};m=241203;p=0;k=5;c=40ci000000003100;c=10b0004000000000;'
# Les mêmes, quand il a déjà grimpé aujourd'hui : il parle de la vue, pas d'une surprise.
$climbed = $stars -replace 'p=0', 'p=100'
$song = [System.Media.SoundPlayer]::new("$pwd/build/musique.wav")
Moment 'jour'
. essai/scenes.ps1
Stop-Him
