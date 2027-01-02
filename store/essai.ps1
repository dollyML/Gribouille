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
    // Avec qui il joue en ce moment ; zéro s'il est seul.
    public static int With(IntPtr w) { return (int)GetPropW(w, "With"); }
    // À combien de pixels de sa place il se trouve.
    public static int FromHome(IntPtr w) { Rect r; GetWindowRect(w, out r); return Math.Abs((r.Left + r.Right) / 2 - ((int)GetPropW(w, "HomeLeft") - 1 + (int)GetPropW(w, "HomeWidth") / 2)); }
    // Les bulles sont posées sur sa tête : leurs boutons se comptent depuis le bas.
    public static void ClickUp(IntPtr w, int x, int up) { Rect r; GetWindowRect(w, out r); Click(w, x, r.Bottom - r.Top - up); }
    public static void Type(IntPtr w, string text) { foreach (char c in text) PostMessageW(w, 0x102, (IntPtr)c, IntPtr.Zero); }
    public static void Escape(IntPtr w) { PostMessageW(w, 0x100, (IntPtr)0x1B, IntPtr.Zero); }
    // Le bas d'une fenêtre : plus il est haut dans l'écran, plus il a grimpé.
    public static int Bottom(IntPtr w) { Rect r; GetWindowRect(w, out r); return r.Bottom; }
    public static int Middle(IntPtr w) { Rect r; GetWindowRect(w, out r); return (r.Left + r.Right) / 2; }
    // Ce qu'on voit d'une fenêtre, sans son ombre : gauche, haut, droite, bas.
    [DllImport("dwmapi.dll")] static extern int DwmGetWindowAttribute(IntPtr w, int what, out Rect r, int size);
    public static int[] Seen(IntPtr w) { Rect r; DwmGetWindowAttribute(w, 9, out r, 16); return new[] { r.Left, r.Top, r.Right, r.Bottom }; }
    [DllImport("user32.dll")] public static extern bool IsZoomed(IntPtr w);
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
$outfits = 232, 125; $hug = 77, 183; $play = 77, 104; $climb = 75, 437; $music = 140, 84; $violin = 140, 176; $sound = 120, 83
$help = 208, 262; $scan = 149, 280; $awake = 208, 220; $tidy = 77, 138; $files = 208, 138; $tools = 208, 78; $sort = 149, 125; $go = 149, 84; $back = 73, 44; $pair = 54, 122; $undo = 149, 84; $hour = 54, 84; $stop = 149, 84; $first = 149, 302; $closes = 73, 44
$mate = 120, 300; $together = 147, 262; $stay = 120, 183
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

$identity = Get-Content "$PSScriptRoot/identity.json" | ConvertFrom-Json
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
    # Ils se connaissent à peine : l'un invite l'autre, ils font un concert, et chacun rentre à sa place.
    Start-Sleep 6; Menu 'Kiro'; Shot '9-menu-deux'
    Press @mate; Shot '9-copain'
    Press @together
    Check "l'un invite l'autre, et ils jouent ensemble" { [Win]::With((Pet 'Kiro')) -and [Win]::With((Pet 'Bambou')) } 25
    Start-Sleep 5; Shot '9-ensemble'
    Check 'le concert finit' { -not [Win]::With((Pet 'Kiro')) -and -not [Win]::With((Pet 'Bambou')) } 40
    foreach ($name in 'Kiro', 'Bambou') { Check "et $name reprend sa place" { [Win]::FromHome((Pet $name)) -lt 5 } 40 { "(à $([Win]::FromHome((Pet $name))) pixels)" } }

    # Le cadeau d'un ami : une boîte tombe, on l'ouvre, et celui qui en sort reste.
    Invoke-Item "$store/Cadeau.gribouille"
    Check 'le cadeau d''un ami tombe du ciel' { [Win]::First('GribouilleCadeau') -ne [IntPtr]::Zero }
    Start-Sleep 4; Shot '9-cadeau'
    [Win]::Click([Win]::First('GribouilleCadeau'), 118, 240); Start-Sleep 4; Shot '9-ouvert'
    Press @stay
    Check 'celui qui en sort vient vivre avec les deux autres' { (Seated 'Clochette') -eq 1 -and (Seated 'Kiro') -eq 1 -and (Seated 'Bambou') -eq 1 -and [Win]::First('GribouilleCadeau') -eq [IntPtr]::Zero } 20
    Start-Sleep 3; Shot '9-trois'
} catch {
    Write-Host "::error title=RATÉ::$_ (ligne $($_.InvocationInfo.ScriptLineNumber))"; $script:failures++
    Get-WinEvent -FilterHashtable @{ LogName = 'Application'; ProviderName = 'Application Error' } -MaxEvents 3 -ErrorAction Ignore | ForEach-Object Message
    Shot 'erreur'
} finally {
    Stop-All
    Remove-AppxPackage $package.PackageFullName
}
Remove-Item $policy -Recurse -ErrorAction Ignore
Check 'désinstaller efface la copie du compagnon' { -not (Test-Path "$env:LOCALAPPDATA/Packages/$family") -and -not (Test-Path "$env:LOCALAPPDATA/Gribouille") }

# Le .exe tout seul, celui que le site donne sans le Store. Ses réglages sont dans le registre, où on peut les lire.
$registry = 'HKCU:\Software\Gribouille'
function Setting($name) { (Get-ItemProperty $registry -ErrorAction Ignore).$name }
Start-Process "$store/Kiro.exe"
Check 'le .exe tout seul marche aussi' { (Seated 'Kiro') -eq 1 }
Start-Sleep 3; Press @no
Check 'sans ville, aucune météo' { -not (Setting 'City') -and -not (Setting 'WeatherAt') } 1
Start-Sleep 10; Menu 'Kiro'; Press @play; Press @music; Shot '10-instruments'
Check 'sa musique est silencieuse au départ' { -not (Setting 'Sound') } 1
Press @sound
Check 'on peut lui demander le son' { (Setting 'Sound') -eq 1 }
Press @violin; Start-Sleep 3; Shot '10-violon'
Check 'il garde le violon qu''on lui donne' { (Get-ChildItem $registry | ForEach-Object { $_.GetValue('Memory') }) -like '*i=4;*' -and (Seated 'Kiro') -eq 1 }
Menu 'Kiro'; Press @more; Press @settings; Press @weather
[Win]::Type((Bubble), 'Montreal'); Start-Sleep 1; Shot '10-ville'
Press @left; Start-Sleep 6; Shot '11-trouvee'
Press @left
Check 'la ville écrite est trouvée' { (Setting 'City') -like 'Montr*al' }
Check "la météo arrive ($(Setting 'Celsius') °C)" { Setting 'WeatherAt' } 20
Start-Sleep 1; Shot '12-meteo'
Press @weather
Check 'décocher oublie la ville et la météo' { -not (Setting 'City') -and -not (Setting 'Latitude') -and -not (Setting 'WeatherAt') }
[Win]::Escape((Bubble))

# Une vraie fenêtre où grimper. Tout seul, il s'y mettrait au bout de 45 secondes, en plein milieu des essais à la souris : il attend qu'on le lui demande.
Set-ItemProperty $registry Climbs 0 -Type DWord
Start-Process notepad; Start-Sleep 5
$note = [Win]::First('Notepad'); [Win]::Place($note, 900, 420, 800, 560); Start-Sleep 2
$floor = [Win]::Bottom((Pet 'Kiro'))
# Il range les fenêtres : le navigateur, agrandi, et le Bloc-notes. Puis il les remet comme avant.
$site = [Win]::First('Chrome_WidgetWin_1'); $was = [Win]::Seen($note) -join ' '
function Spots { "$([Win]::Seen($site) -join ' ') | $([Win]::Seen($note) -join ' '), avant $was" }
Menu 'Kiro'; Press @help; Shot '12-ton-pc'; Press @tidy; Shot '12-fenetres'; Press @pair; Start-Sleep 2; Shot '12-rangees'
Check 'deux fenêtres se rangent côte à côte, au pixel près' {
    $a, $b = @([Win]::Seen($site), [Win]::Seen($note)) | Sort-Object { $_[0] }
    -not [Win]::IsZoomed($site) -and $a[0] -eq 8 -and $a[2] -eq 956 -and $b[0] -eq 964 -and $b[2] -eq 1912 -and $a[1] -eq 8 -and $b[1] -eq 8 -and $a[3] -eq $b[3] -and $a[3] -lt $floor
} 5 { Spots }
Menu 'Kiro'; Press @help; Press @tidy; Press @undo; Start-Sleep 2; Shot '12-comme-avant'
Check '« Comme avant » les remet, agrandies ou non' { [Win]::IsZoomed($site) -and ([Win]::Seen($note) -join ' ') -eq $was } 5 { Spots }
# Il empêche l'ordinateur de s'endormir, et le laisse dormir dès qu'on l'arrête.
function Awake { [bool]((powercfg /requests | Out-String) -match 'Kiro\.exe') }
Check 'au départ, il laisse dormir l''ordinateur' { -not (Awake) } 1
Menu 'Kiro'; Press @help; Press @awake; Press @hour; Check '« Rester éveillé » le garde éveillé' { Awake } 5
Menu 'Kiro'; Press @help; Press @awake; Press @stop; Check '« Arrêter » le laisse dormir de nouveau' { -not (Awake) } 5
[Win]::Escape((Bubble)); Start-Sleep 1
# On écrivait : son menu refermé, le clavier revient à notre texte, sans recliquer dedans.
[Win]::TouchUp($note, 300, 200); Start-Sleep 1; $open = Hug
$who = { "(pendant : $open, après : $([Win]::Front()))" }
Check "son menu refermé, le clavier revient à la fenêtre d'avant" { $open -eq 'GribouilleBubble' -and [Win]::Front() -eq 'Notepad' } 0.7 $who
Start-Sleep 6
Menu 'Kiro'; Set-ItemProperty $registry Climbs 1 -Type DWord; Start-Sleep 5; Press @play; Press @climb # il regarde ses réglages de temps en temps
Check 'il grimpe sur le Bloc-notes' { $floor - [Win]::Bottom((Pet 'Kiro')) -gt 400 } 40
Start-Sleep 2; Shot '13-grimpe'
$before = [Win]::Middle((Pet 'Kiro'))
for ($i = 1; $i -le 20; $i++) { [Win]::Place($note, 900 - 15 * $i, 420 - 4 * $i, 800, 560); Start-Sleep -Milliseconds 30 }
Check 'il part avec la fenêtre qu''on déplace' { $before - [Win]::Middle((Pet 'Kiro')) -gt 200 -and $floor - [Win]::Bottom((Pet 'Kiro')) -gt 450 } 5
# Tout en haut de l'écran, il n'y a plus de place au-dessus de lui.
for ($i = 1; $i -le 20; $i++) { [Win]::Place($note, 600, 340 - 9 * $i, 800, 560); Start-Sleep -Milliseconds 30 }
Start-Sleep 2; Menu 'Kiro'; Shot '13-menu'
Check 'perché tout en haut, son menu se range à côté de lui' { -not [Win]::Covers((Bubble), (Pet 'Kiro')) } 2
[Win]::Escape((Bubble)); Start-Sleep 1
[Win]::Close($note)
Check 'il retombe quand on la ferme' { $floor - [Win]::Bottom((Pet 'Kiro')) -lt 5 } 20
Check 'et il rentre à sa place' { [Win]::FromHome((Pet 'Kiro')) -lt 5 } 45
Start-Sleep 1
# Cette machine affiche parfois un message de Windows, qui ne se réduit pas : il garderait le clavier.
Get-Process SystemProperties* -ErrorAction Ignore | Stop-Process -Force
(New-Object -ComObject Shell.Application).MinimizeAll(); Start-Sleep 2; $open = Hug
Check 'sans fenêtre ouverte, il rend le clavier au bureau, pas au bouton Démarrer' { $open -eq 'GribouilleBubble' -and [Win]::Front() -in 'Progman', 'WorkerW' } 0.7 $who
(New-Object -ComObject Shell.Application).UndoMinimizeALL(); Start-Sleep 6
# Il ne reste que le navigateur, agrandi : rien où s'asseoir, mais il y a le bord de l'écran.
Menu 'Kiro'; Press @play; Press @climb
Check "sans fenêtre où s'asseoir, il escalade le bord de l'écran" { $floor - [Win]::Bottom((Pet 'Kiro')) -gt 450 } 40
Start-Sleep 2; Shot '13-bord'
Check 'et il redescend en parapluie' { $floor - [Win]::Bottom((Pet 'Kiro')) -lt 5 } 25

# Il range les téléchargements, avec son aide, puis remet tout.
$loads = (New-Object -ComObject Shell.Application).NameSpace('shell:Downloads').Self.Path
Set-Content "$loads/devoir été.pdf" 'un devoir'; Set-Content "$loads/chanson.mp3" 'une chanson'
Menu 'Kiro'; Press @help; Press @files; Shot '12-fichiers'; Press @sort; Shot '12-avant-de-ranger'; Press @go
Check 'il range les téléchargements par genre' { (Test-Path "$loads/Documents/devoir été.pdf") -and (Test-Path "$loads/Musique/chanson.mp3") -and -not (Test-Path "$loads/chanson.mp3") } 15 { (Get-ChildItem $loads -Recurse).Name -join ', ' }
Start-Sleep 1; Shot '12-range'; Press @back
Check '« Comme avant » remet tout, et enlève ses dossiers' { (Test-Path "$loads/devoir été.pdf") -and (Test-Path "$loads/chanson.mp3") -and -not (Test-Path "$loads/Musique") } 15 { (Get-ChildItem $loads -Recurse).Name -join ', ' }
Check 'son aide s''en va dès qu''elle a fini' { @(Get-Process Kiro).Count -eq 1 } 5
Remove-Item "$loads/devoir été.pdf", "$loads/chanson.mp3" -ErrorAction Ignore; Start-Sleep 6

# De la musique, si la machine a de quoi l'entendre.
if (Get-CimInstance Win32_SoundDevice) {
    $song = [System.Media.SoundPlayer]::new("$store/musique.wav"); $song.PlayLooping()
    # Une question est bien plus large que ses petites phrases.
    Check 'il entend la musique, et demande s''il peut danser' { @([Win]::Find('GribouilleBubble', 'Gribouille') | Where-Object { [Win]::Width($_) -gt 235 }).Count -eq 1 } 60
    Shot '14-question'
    Press @yes
    Check '« Oui » le laisse danser' { (Setting 'Dance') -eq 1 }
    Start-Sleep 12; Shot '14-danse'
    Check 'la musique ne le fait pas tomber' { (Seated 'Kiro') -eq 1 } 1
    $song.Stop()
} else { Write-Host '::warning title=Sans carte son::la musique n''a pas été essayée' }

# Puis on s'en va trois minutes.
Check "quand on s'absente, il part se promener" { [Win]::FromHome((Pet 'Kiro')) -gt 150 } 330
[Win]::Nudge(); Start-Sleep -Milliseconds 700; Shot '15-il-court'
Check 'quand on revient, il reprend sa place' { [Win]::Nudge(); [Win]::FromHome((Pet 'Kiro')) -lt 5 } 20

# Une application bien lourde : sa loupe la met en tête de liste, et il la ferme comme avec sa croix.
# Il ne parle pas de ce qui est rangé avec lui : elle vit donc dans un autre dossier.
$heavy = "$env:TEMP/lourde"; New-Item $heavy -ItemType Directory -Force | Out-Null; Copy-Item "$store/panier.exe" $heavy
Start-Process "$heavy/panier.exe" "`"$env:TEMP/rien.txt`" `"$env:TEMP/recu.txt`" 600"
Start-Sleep 3; Menu 'Kiro'; Press @help; Press @scan; Start-Sleep 1; Shot '16-scan'
Press @first; Start-Sleep 1; Shot '16-application'
Press @closes; Start-Sleep 1; Shot '16-fermee'
Check 'fermer une application la ferme vraiment' { -not (Get-Process panier -ErrorAction Ignore) } 10
Start-Sleep 6

# Il restera ouvert des jours entiers : ouvrir ses pages ne doit rien laisser derrière.
function Weight { $p = Get-Process Kiro; [pscustomobject]@{ Memory = [int]($p.PrivateMemorySize64 / 1MB); Kept = [Win]::GetGuiResources($p.Handle, 0) + [Win]::GetGuiResources($p.Handle, 1) } }
function Leaf($times) {
    foreach ($i in 1..$times) {
        [Win]::RightClick((Pet 'Kiro')); Start-Sleep -Milliseconds 250
        foreach ($button in $more, $settings) { [Win]::ClickUp((Bubble), $button[0], $button[1]); Start-Sleep -Milliseconds 150 }
        [Win]::Escape((Bubble)); Start-Sleep -Milliseconds 250
    }
}
Leaf 5; $light = Weight; Leaf 40; $after = Weight
$weights = "$($light.Memory) puis $($after.Memory) Mo, $($light.Kept) puis $($after.Kept) objets"
Write-Host "::notice title=Poids::$weights"
Check "quarante menus plus tard, il est toujours aussi léger ($weights)" { $after.Memory - $light.Memory -lt 8 -and $after.Kept - $light.Kept -lt 12 -and $after.Memory -le 15 } 1
# Et il reste léger quand une page est ouverte.
Menu 'Kiro'; Press @help; Press @tools; Start-Sleep 1; Shot '17-outils'; $open = Weight
Check "une page ouverte, il reste léger ($($open.Memory) Mo)" { $open.Memory -le 15 } 1
Stop-All
Remove-Item $registry -Recurse -ErrorAction Ignore
exit $script:failures
