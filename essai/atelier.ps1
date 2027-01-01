# Installe l'application sur un vrai Windows, comme le ferait le Store, et s'en sert.
#   pwsh store/essai.ps1   (en administrateur, après empaqueter.ps1 ; tout est retiré à la fin)
$ErrorActionPreference = 'Stop'
# Une erreur imprévue arrête tout : une annotation dit laquelle, et où.
trap { Write-Host "::error title=RATÉ::$_ (ligne $($_.InvocationInfo.ScriptLineNumber))"; if (Get-Command Shot -ErrorAction Ignore) { Shot 'erreur' }; exit 1 }
$store = Resolve-Path "$PSScriptRoot/../build/store"
$shots = New-Item -ItemType Directory -Force "$store/captures"
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @'
using System; using System.Text; using System.Collections.Generic; using System.Runtime.InteropServices;
public static class Win {
    delegate bool Each(IntPtr window, IntPtr data);
    [DllImport("user32.dll")] static extern bool EnumWindows(Each each, IntPtr data);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassNameW(IntPtr w, StringBuilder s, int n);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowTextW(IntPtr w, StringBuilder s, int n);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr w);
    [DllImport("user32.dll")] static extern bool PostMessageW(IntPtr w, uint m, IntPtr a, IntPtr b);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
    public static List<IntPtr> Find(string kind, string title) {
        var found = new List<IntPtr>();
        EnumWindows((w, _) => {
            var k = new StringBuilder(99); var t = new StringBuilder(99);
            GetClassNameW(w, k, 99); GetWindowTextW(w, t, 99);
            if (k.ToString() == kind && t.ToString() == title && IsWindowVisible(w)) found.Add(w);
            return true;
        }, IntPtr.Zero);
        return found;
    }
    [StructLayout(LayoutKind.Sequential)] struct Rect { public int Left, Top, Right, Bottom; }
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr w, out Rect r);
    [DllImport("user32.dll")] static extern void mouse_event(uint flags, int x, int y, uint data, UIntPtr extra);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern IntPtr GetPropW(IntPtr w, string name);
    // Un vrai petit mouvement de souris : quelqu'un est devant l'ordinateur.
    public static void Nudge() { mouse_event(1, 1, 0, 0, UIntPtr.Zero); mouse_event(1, -1, 0, 0, UIntPtr.Zero); }
    // À combien de pixels de sa place il se trouve.
    public static int FromHome(IntPtr w) { Rect r; GetWindowRect(w, out r); return Math.Abs((r.Left + r.Right) / 2 - ((int)GetPropW(w, "HomeLeft") - 1 + (int)GetPropW(w, "HomeWidth") / 2)); }
    // Les bulles sont posées sur sa tête : leurs boutons se comptent depuis le bas.
    public static void ClickUp(IntPtr w, int x, int up) { Rect r; GetWindowRect(w, out r); Click(w, x, r.Bottom - r.Top - up); }
    public static void Type(IntPtr w, string text) { foreach (char c in text) PostMessageW(w, 0x102, (IntPtr)c, IntPtr.Zero); }
    public static void Escape(IntPtr w) { PostMessageW(w, 0x100, (IntPtr)0x1B, IntPtr.Zero); }
    // Le bas d'une fenêtre : plus il est haut dans l'écran, plus il a grimpé.
    public static int Bottom(IntPtr w) { Rect r; GetWindowRect(w, out r); return r.Bottom; }
    public static int Middle(IntPtr w) { Rect r; GetWindowRect(w, out r); return (r.Left + r.Right) / 2; }
    public static int Width(IntPtr w) { Rect r; GetWindowRect(w, out r); return r.Right - r.Left; }
    // La bulle est-elle sur son visage ?
    public static bool Covers(IntPtr bubble, IntPtr pet) { Rect b, p; GetWindowRect(bubble, out b); GetWindowRect(pet, out p); int x = (p.Left + p.Right) / 2, y = p.Bottom - 74; return x > b.Left && x < b.Right && y > b.Top && y < b.Bottom; }
    [DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr w, IntPtr after, int x, int y, int cx, int cy, uint flags);
    public static void Place(IntPtr w, int x, int y, int cx, int cy) { SetWindowPos(w, IntPtr.Zero, x, y, cx, cy, 0); }
    // Ce que Windows garde pour lui : des dessins (0) et des fenêtres (1).
    [DllImport("user32.dll")] public static extern uint GetGuiResources(IntPtr process, uint kind);
    public static void Close(IntPtr w) { PostMessageW(w, 0x10, IntPtr.Zero, IntPtr.Zero); }
    public static IntPtr First(string kind) {
        var found = IntPtr.Zero;
        EnumWindows((w, _) => { var k = new StringBuilder(99); GetClassNameW(w, k, 99); if (k.ToString() != kind || !IsWindowVisible(w)) return true; found = w; return false; }, IntPtr.Zero);
        return found;
    }
    static void Send(IntPtr w, uint m, int x, int y) { PostMessageW(w, m, IntPtr.Zero, (IntPtr)(y << 16 | x)); }
    public static void Click(IntPtr w, int x, int y) { Send(w, 0x201, x, y); System.Threading.Thread.Sleep(100); Send(w, 0x202, x, y); }
    public static void RightClick(IntPtr w) { Send(w, 0x205, 70, 111); }
    // De vrais clics, au contraire des messages au-dessus : eux seuls donnent le clavier à une fenêtre.
    [DllImport("user32.dll")] static extern bool SetCursorPos(int x, int y);
    [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
    static void Touch(int x, int y, uint down) { SetCursorPos(x, y); System.Threading.Thread.Sleep(150); mouse_event(down, 0, 0, 0, UIntPtr.Zero); System.Threading.Thread.Sleep(80); mouse_event(down * 2, 0, 0, 0, UIntPtr.Zero); }
    public static void TouchUp(IntPtr w, int x, int up) { Rect r; GetWindowRect(w, out r); Touch(r.Left + x, r.Bottom - up, 2); }
    public static void TouchRight(IntPtr w) { Rect r; GetWindowRect(w, out r); Touch((r.Left + r.Right) / 2, r.Top + 93, 8); }
    public static string Front() { var k = new StringBuilder(99); GetClassNameW(GetForegroundWindow(), k, 99); return k.ToString(); }
    public static void Stroke(IntPtr w) { for (int i = 0; i < 40; i++) { Send(w, 0x200, i / 4 % 2 == 0 ? 50 + i % 4 * 12 : 86 - i % 4 * 12, 111); System.Threading.Thread.Sleep(30); } }
}
'@
[void][Win]::SetProcessDPIAware()
try { Set-DisplayResolution -Width 1920 -Height 1080 -Force } catch { Write-Host "résolution inchangée : $_" }
# Le site de cette version, agrandi derrière lui : une fenêtre où il n'y a pas de place pour s'asseoir.
Start-Process python -ArgumentList '-m', 'http.server', '8123', '--directory', "$store/site" -WindowStyle Hidden
(New-Object -ComObject Shell.Application).MinimizeAll()
Start-Process msedge '--no-first-run --disable-features=Translate --accept-lang=fr --start-maximized --app=http://localhost:8123/'
Start-Sleep 8

$script:failures = 0
function Check($what, [scriptblock]$test, $seconds = 15, [scriptblock]$seen = {}) {
    for ($end = (Get-Date).AddSeconds($seconds); (Get-Date) -lt $end; Start-Sleep -Milliseconds 300) { if (& $test) { Write-Host "ok    $what"; return } }
    # Une annotation : visible directement sur la pull request, sans fouiller le journal.
    Write-Host "::error title=RATÉ::$what $(& $seen)"; $script:failures++
}
function Shot($name) {
    [Win]::Nudge()
    $area = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
    $picture = [System.Drawing.Bitmap]::new($area.Width, $area.Height)
    [System.Drawing.Graphics]::FromImage($picture).CopyFromScreen($area.Location, [System.Drawing.Point]::Empty, $area.Size)
    $picture.Save("$shots/$name.png")
}
function Seated($name) { [Win]::Find('GribouillePet', $name).Count }
function Pet($name) { [Win]::Find('GribouillePet', $name)[0] }
function Bubble {
    for ($end = (Get-Date).AddSeconds(3); (Get-Date) -lt $end; Start-Sleep -Milliseconds 100) { $open = @([Win]::Find('GribouilleBubble', 'Gribouille') | Sort-Object { -[Win]::Width($_) }); if ($open.Count) { return $open[0] } } # la plus large : pas ses petites phrases
    throw "sa bulle ne s'ouvre pas"
}
# Les pages du menu et leurs boutons, à l'échelle 100 %.
function Menu($name) { [Win]::Nudge(); [Win]::RightClick((Pet $name)); Start-Sleep 1 }
function Press($x, $up) { [Win]::ClickUp((Bubble), $x, $up); Start-Sleep -Milliseconds 700 }
$yes = 180, 44; $no = 70, 44; $more = 77, 44; $bye = 206, 44; $left = 80, 44
$returns = 100, 286; $weather = 100, 140; $snacks = 206, 183; $cookie = 56, 183
$outfits = 232, 125; $hug = 77, 183; $play = 77, 104; $climb = 75, 396; $music = 140, 84; $violin = 140, 176; $sound = 120, 83
$settings = 155, 125 # avec ou sans la ligne « Retirer sa couverture »
# Un câlin, avec la vraie souris. Rend la fenêtre qui avait le clavier pendant que le menu était ouvert.
function Hug { [Win]::TouchRight((Pet 'Kiro')); Start-Sleep 1; [Win]::Front(); [Win]::TouchUp((Bubble), $hug[0], $hug[1]); Start-Sleep -Milliseconds 400 }
# L'atelier : on lit sa page et on s'en sert comme le ferait un navigateur piloté.
# Ici tout tourne en administrateur, et WebView2 n'écoute alors que les réglages de la machine.
$policy = 'HKLM:\SOFTWARE\Policies\Microsoft\Edge\WebView2\AdditionalBrowserArguments'
New-Item $policy -Force | Out-Null; Set-ItemProperty $policy '*' '--remote-debugging-port=9333'
function Page($script) {
    try {
        $target = @((Invoke-RestMethod 'http://127.0.0.1:9333/json' -TimeoutSec 3) | Where-Object type -eq 'page')[0]
        $socket = [System.Net.WebSockets.ClientWebSocket]::new(); $none = [Threading.CancellationToken]::None
        $socket.ConnectAsync($target.webSocketDebuggerUrl, $none).Wait()
        $ask = @{ id = 1; method = 'Runtime.evaluate'; params = @{ expression = $script; returnByValue = $true } } | ConvertTo-Json -Compress
        $socket.SendAsync([ArraySegment[byte]]::new([Text.Encoding]::UTF8.GetBytes($ask)), 'Text', $true, $none).Wait()
        $buffer = [byte[]]::new(65536); $read = $socket.ReceiveAsync([ArraySegment[byte]]::new($buffer), $none).Result
        $socket.Dispose()
        ([Text.Encoding]::UTF8.GetString($buffer, 0, $read.Count) | ConvertFrom-Json).result.result.value
    } catch { "pas de page : $($_.Exception.Message)" }
}
function Title { Page "document.querySelector('h1')?.textContent ?? ''" }
# Clique le bouton, le lien ou la case qui porte ce nom.
function PageClick($name) { Page "[...document.querySelectorAll('button, a, input')].find((one) => (one.getAttribute('aria-label') ?? one.textContent).replace(/\u00a0/g, ' ').trim() === '$name')?.click()" | Out-Null; Start-Sleep -Milliseconds 600 }
function Ateliers { [Win]::Find('AtelierGribouille', 'Gribouille').Count }
$said = { "(titre : $(Title))" }
function Stop-All { Get-Process Gribouille, GribouilleReveil, Kiro -ErrorAction Ignore | Stop-Process -Force; Start-Sleep 1 }

$identity = Get-Content "$PSScriptRoot/../store/identity.json" | ConvertFrom-Json
reg add 'HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\AppModelUnlock' /t REG_DWORD /f /v AllowDevelopmentWithoutDevLicense /d 1 | Out-Null
Stop-All
Add-AppxPackage -Register "$store/app/AppxManifest.xml"
$package = Get-AppxPackage $identity.name
$family = $package.PackageFamilyName
$task = "HKCU:\Software\Classes\Local Settings\Software\Microsoft\Windows\CurrentVersion\AppModel\SystemAppData\$family\GribouilleReveil"
function TaskState { (Get-ItemProperty $task -ErrorAction Ignore).State } # 2 : allumée

try {
    Start-Process explorer.exe "shell:AppsFolder\$family!Gribouille"
    Check 'le menu Démarrer ouvre la mascotte' { (Seated 'Gribouille') -eq 1 }
    Check "et son atelier s'ouvre dans l'application" { (Ateliers) -eq 1 -and (Title) -and (Title) -notlike 'pas de page*' } 40 $said
    Page "document.documentElement.lang === 'fr' || document.querySelector('.lang').click()" | Out-Null
    Check 'où l''on choisit qui va venir' { (Title) -like 'Qui va vivre*' } 10 $said
    Start-Sleep 3; Shot '1-atelier'
    [Win]::Close([Win]::First('AtelierGribouille'))
    Check "fermer l'atelier laisse la mascotte" { (Ateliers) -eq 0 -and (Seated 'Gribouille') -eq 1 }
    Start-Sleep 1; Shot '1-mascotte'

    Copy-Item "$store/Kiro.gribouille" "$env:TEMP/Kiro.gribouille"
    Invoke-Item "$env:TEMP/Kiro.gribouille"
    Check "ouvrir le fichier fait venir Kiro à la place de la mascotte" { (Seated 'Kiro') -eq 1 -and (Seated 'Gribouille') -eq 0 }
    Start-Sleep 3; Shot '2-kiro'
    Remove-Item "$env:TEMP/Kiro.gribouille"
    Check 'le démarrage avec Windows est éteint au départ' { (TaskState) -ne 2 } 1
    Press @yes
    Check '« Oui » allume le démarrage avec Windows' { (TaskState) -eq 2 }
    Start-Sleep 8
    [Win]::Stroke((Pet 'Kiro')); Start-Sleep -Milliseconds 900; Shot '3-caresse'
    Start-Sleep 3; Menu 'Kiro'; Shot '4-menu'
    Press @snacks; Shot '5-collations'
    Press @cookie; Start-Sleep 1; Shot '6-cookie'
    Start-Sleep 6; Menu 'Kiro'; Press @more; Press @settings; Shot '7-reglages'
    Press @returns
    Check 'la case du menu éteint le démarrage' { (TaskState) -ne 2 }
    Press @returns
    Check 'la même case le rallume' { (TaskState) -eq 2 }

    Stop-All
    Invoke-CommandInDesktopPackage -PackageFamilyName $family -AppId Gribouille -Command "$($package.InstallLocation)/GribouilleReveil.exe"
    Check 'au démarrage de Windows, Kiro revient sans son fichier' { (Seated 'Kiro') -eq 1 }
    Start-Process explorer.exe "shell:AppsFolder\$family!Gribouille"
    Check "rouvrir l'application ouvre l'atelier pour le changer" { (Ateliers) -eq 1 -and (Title) -eq 'Kiro' } 40 $said
    Check 'sans créer de double' { (Seated 'Kiro') -eq 1 -and (Seated 'Gribouille') -eq 0 } 1
    Start-Sleep 2; Shot '8-atelier'
    $shelf = Split-Path (Get-ChildItem "$env:LOCALAPPDATA" -Recurse -Filter '*.gribouille' -ErrorAction Ignore | Where-Object FullName -like '*\Gribouille\*')[0].FullName
    function Dressed($what) { @(Select-String -Path "$shelf/*.gribouille" -Pattern $what -Quiet) -contains $true }
    PageClick 'Le changer'; PageClick 'Tenues'; PageClick 'Astronaute'; PageClick "C’est bon !"
    Check "il met sa nouvelle tenue sur la barre, sans fichier à télécharger" { (Dressed 'top=space') -and (Page "document.querySelector('.done').textContent") -like '*regarde-le*' } 10 { Get-ChildItem $shelf | ForEach-Object Name }
    Start-Sleep 1; Shot '8-tenue'
    Check 'sa garde-robe garde aussi celle qu''il quitte' { @(Get-Content "$shelf/garde-robe.txt" -ErrorAction Ignore).Count -eq 2 } 5
    Page "location.hash = '#/'" | Out-Null; Start-Sleep 1
    Page "location.hash = '#/nom/animals-ruse/Ruse'" | Out-Null; Start-Sleep 1; PageClick "C’est parti !"
    Start-Sleep 1; Shot '8-deux'; Page "document.querySelectorAll('.choice')[1].click()" | Out-Null
    Check "un autre vient vivre avec lui" { (Seated 'Ruse') -eq 1 -and (Seated 'Kiro') -eq 1 } 20 $said
    Check "l'atelier l'annonce" { (Title) -like 'Ruse est sur*' } 10 $said
    Start-Sleep 3; Shot '8-arrive'
    PageClick "Fermer l’atelier"
    Check "le bouton ferme l'atelier" { (Ateliers) -eq 0 }
    Menu 'Ruse'; Press @bye
    Check 'le deuxième repart' { (Seated 'Ruse') -eq 0 }
    Menu 'Kiro'; Press @more; Press @outfits; Start-Sleep 1; Shot '8-garde-robe'
    Press 57 96
    Check 'sa garde-robe est aussi dans son menu : une tenue s''y remet d''un clic' { -not (Dressed 'top=space') } 10
    Start-Sleep 3
    Menu 'Kiro'; Press @bye
    Start-Sleep -Milliseconds 800; Shot '9-au-revoir'
    Check '« Au revoir » le fait partir' { (Seated 'Kiro') -eq 0 }

    Invoke-Item "$store/Bambou.gribouille"
    Check 'un autre fichier fait venir un autre compagnon' { (Seated 'Bambou') -eq 1 }
    Start-Sleep 2; Stop-All
    Start-Process explorer.exe "shell:AppsFolder\$family!Gribouille"
    Check "ouverts au même instant, les deux s'assoient côte à côte" { (Seated 'Kiro') -eq 1 -and (Seated 'Bambou') -eq 1 -and [Math]::Abs([Win]::Middle((Pet 'Kiro')) - [Win]::Middle((Pet 'Bambou'))) -gt 50 }
    Start-Sleep 2; Shot '9-deux'
} catch {
    Write-Host "::error title=RATÉ::$_ (ligne $($_.InvocationInfo.ScriptLineNumber))"; $script:failures++
    Get-WinEvent -FilterHashtable @{ LogName = 'Application'; ProviderName = 'Application Error' } -MaxEvents 3 -ErrorAction Ignore | ForEach-Object Message
    Shot 'erreur'
} finally {
    Stop-All
    Remove-AppxPackage $package.PackageFullName
}
Write-Host "::notice title=fini::$script:failures ratés"
