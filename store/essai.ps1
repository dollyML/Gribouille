# Installe l'application sur un vrai Windows, comme le ferait le Store, et s'en sert.
#   pwsh store/essai.ps1   (en administrateur, après empaqueter.ps1 ; tout est retiré à la fin)
$ErrorActionPreference = 'Stop'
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
    static void Send(IntPtr w, uint m, int x, int y) { PostMessageW(w, m, IntPtr.Zero, (IntPtr)(y << 16 | x)); }
    public static void Click(IntPtr w, int x, int y) { Send(w, 0x201, x, y); System.Threading.Thread.Sleep(100); Send(w, 0x202, x, y); }
    public static void RightClick(IntPtr w) { Send(w, 0x205, 70, 90); }
    public static void Stroke(IntPtr w) { for (int i = 0; i < 40; i++) { Send(w, 0x200, i / 4 % 2 == 0 ? 50 + i % 4 * 12 : 86 - i % 4 * 12, 90); System.Threading.Thread.Sleep(30); } }
}
'@
[void][Win]::SetProcessDPIAware()
try { Set-DisplayResolution -Width 1920 -Height 1080 -Force } catch { Write-Host "résolution inchangée : $_" }
# Le site derrière lui, pour que les captures servent aussi à la fiche du Store.
(New-Object -ComObject Shell.Application).MinimizeAll()
Start-Process msedge '--no-first-run --disable-features=Translate --accept-lang=fr --start-maximized --app=https://dollyml.github.io/Gribouille/'
Start-Sleep 8

$script:failures = 0
function Check($what, [scriptblock]$test, $seconds = 15) {
    for ($end = (Get-Date).AddSeconds($seconds); (Get-Date) -lt $end; Start-Sleep -Milliseconds 300) { if (& $test) { Write-Host "ok    $what"; return } }
    # Une annotation : visible directement sur la pull request, sans fouiller le journal.
    Write-Host "::error title=RATÉ::$what"; $script:failures++
}
function Shot($name) {
    $area = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
    $picture = [System.Drawing.Bitmap]::new($area.Width, $area.Height)
    [System.Drawing.Graphics]::FromImage($picture).CopyFromScreen($area.Location, [System.Drawing.Point]::Empty, $area.Size)
    $picture.Save("$shots/$name.png")
}
function Seated($name) { [Win]::Find('GribouillePet', $name).Count }
function Pet($name) { [Win]::Find('GribouillePet', $name)[0] }
function Bubble { [Win]::Find('GribouilleBubble', 'Gribouille')[0] }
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
    Start-Sleep 3; Shot '1-mascotte'

    Copy-Item "$store/Kiro.gribouille" "$env:TEMP/Kiro.gribouille"
    Invoke-Item "$env:TEMP/Kiro.gribouille"
    Check "ouvrir le fichier fait venir Kiro à la place de la mascotte" { (Seated 'Kiro') -eq 1 -and (Seated 'Gribouille') -eq 0 }
    Start-Sleep 3; Shot '2-kiro'
    Remove-Item "$env:TEMP/Kiro.gribouille"
    Check 'le démarrage avec Windows est éteint au départ' { (TaskState) -ne 2 } 1
    [Win]::Click((Bubble), 180, 90) # « Oui »
    Check '« Oui » allume le démarrage avec Windows' { (TaskState) -eq 2 }
    [Win]::Stroke((Pet 'Kiro')); Start-Sleep -Milliseconds 900; Shot '3-caresse'
    [Win]::RightClick((Pet 'Kiro')); Start-Sleep 1; Shot '4-menu'
    [Win]::Click((Bubble), 120, 132)
    Check 'la case du menu éteint le démarrage' { (TaskState) -ne 2 }
    [Win]::Click((Bubble), 120, 132)
    Check 'la même case le rallume' { (TaskState) -eq 2 }

    Stop-All
    Invoke-CommandInDesktopPackage -PackageFamilyName $family -AppId Gribouille -Command "$($package.InstallLocation)/GribouilleReveil.exe"
    Check 'au démarrage de Windows, Kiro revient sans son fichier' { (Seated 'Kiro') -eq 1 }
    Start-Process explorer.exe "shell:AppsFolder\$family!Gribouille"
    Start-Sleep 3; Shot '5-resalut'
    Check "rouvrir l'application ne crée pas de double" { (Seated 'Kiro') -eq 1 -and (Seated 'Gribouille') -eq 0 } 1
    [Win]::RightClick((Pet 'Kiro')); Start-Sleep 1
    [Win]::Click((Bubble), 120, 75)
    Start-Sleep -Milliseconds 1500; Shot '6-au-revoir'
    Check '« Au revoir » le fait partir' { (Seated 'Kiro') -eq 0 }
} catch {
    Write-Host "::error title=RATÉ::$_ (ligne $($_.InvocationInfo.ScriptLineNumber))"; $script:failures++
    Get-WinEvent -FilterHashtable @{ LogName = 'Application'; ProviderName = 'Application Error' } -MaxEvents 3 -ErrorAction Ignore | ForEach-Object Message
    Shot 'erreur'
} finally {
    Stop-All
    Remove-AppxPackage $package.PackageFullName
}
Check 'désinstaller efface la copie du compagnon' { -not (Test-Path "$env:LOCALAPPDATA/Packages/$family") -and -not (Test-Path "$env:LOCALAPPDATA/Gribouille") }

# Le .exe tout seul, celui que le site donne sans le Store.
Start-Process "$store/Kiro.exe"
Check 'le .exe tout seul marche aussi' { (Seated 'Kiro') -eq 1 }
Start-Sleep 3; Shot '7-exe'
Stop-All
exit $script:failures
