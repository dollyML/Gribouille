# Essaie sur un vrai Windows ce qui touche aux fichiers : lire, alléger, glisser.
$ErrorActionPreference = 'Continue'
$out = New-Item -ItemType Directory -Force out
function Say($t) { Write-Host $t; Add-Content out/journal.txt $t }
function Check($what, [scriptblock]$test, $seconds = 5) { for ($end = (Get-Date).AddSeconds($seconds); (Get-Date) -lt $end; Start-Sleep -Milliseconds 200) { if (& $test) { Say "ok    $what"; return } }; Say "RATE  $what"; Write-Host "::error title=RATÉ::$what" }
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @'
using System; using System.Text; using System.Runtime.InteropServices;
public static class M {
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] static extern void mouse_event(uint f, int x, int y, uint d, UIntPtr e);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindowW(string k, string t);
  [StructLayout(LayoutKind.Sequential)] public struct R { public int L, T, Ri, B; }
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr w, out R r);
  public static R Of(string k, string t) { R r; GetWindowRect(FindWindowW(k, t), out r); return r; }
  public static void At(int x, int y) { SetCursorPos(x, y); mouse_event(1, 1, 0, 0, UIntPtr.Zero); mouse_event(1, -1, 0, 0, UIntPtr.Zero); System.Threading.Thread.Sleep(30); }
  [DllImport("user32.dll")] static extern bool PostMessageW(IntPtr w, uint m, IntPtr a, IntPtr b);
  public static void Close(string t) { PostMessageW(FindWindowW("GribouillePet", t), 0x10, IntPtr.Zero, IntPtr.Zero); }
  public static void Down() { mouse_event(2, 0, 0, 0, UIntPtr.Zero); System.Threading.Thread.Sleep(150); }
  public static void Up() { mouse_event(4, 0, 0, 0, UIntPtr.Zero); System.Threading.Thread.Sleep(150); }
  public static void Click(int x, int y) { At(x, y); System.Threading.Thread.Sleep(150); Down(); Up(); System.Threading.Thread.Sleep(600); }
  public static void Right(int x, int y) { At(x, y); System.Threading.Thread.Sleep(150); mouse_event(8, 0, 0, 0, UIntPtr.Zero); mouse_event(16, 0, 0, 0, UIntPtr.Zero); System.Threading.Thread.Sleep(900); }
}
'@
[void][M]::SetProcessDPIAware()
try { Set-DisplayResolution -Width 1920 -Height 1080 -Force } catch { }
function Shot($name) { $a = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds; $p = [System.Drawing.Bitmap]::new($a.Width, $a.Height); [System.Drawing.Graphics]::FromImage($p).CopyFromScreen($a.Location, [System.Drawing.Point]::Empty, $a.Size); $p.Save("$pwd/out/$name.png") }
$loads = "$env:USERPROFILE\Downloads"; New-Item -ItemType Directory -Force $loads | Out-Null
function Draw($path, $w, $h, [scriptblock]$paint, $turn) {
  $b = [System.Drawing.Bitmap]::new($w, $h); $g = [System.Drawing.Graphics]::FromImage($b); $g.Clear([System.Drawing.Color]::White); $g.TextRenderingHint = 'AntiAlias'; & $paint $g
  if ($turn) { $b.RotateFlip('Rotate270FlipNone'); $item = [System.Runtime.CompilerServices.RuntimeHelpers]::GetUninitializedObject([System.Drawing.Imaging.PropertyItem]); $item.Id = 274; $item.Type = 3; $item.Len = 2; $item.Value = [byte[]](6, 0); $b.SetPropertyItem($item) }
  $b.Save($path, $(if ($path.EndsWith('png')) { [System.Drawing.Imaging.ImageFormat]::Png } else { [System.Drawing.Imaging.ImageFormat]::Jpeg }))
}
$font = [System.Drawing.Font]::new('Segoe UI', 30)
$text = { param($g) $g.DrawString("Devoir de physique`nRemettre vendredi 15 janvier`nLocal B-312", $font, [System.Drawing.Brushes]::Black, 40, 40) }
Draw "$loads\note.png" 900 400 $text
Draw "$loads\tournée.jpg" 900 400 $text $true
Draw "$loads\vide.png" 500 300 { }
$random = [Random]::new(1)
Draw "$loads\grande.jpg" 4000 3000 { param($g) for ($i = 0; $i -lt 30000; $i++) { $g.FillEllipse([System.Drawing.SolidBrush]::new([System.Drawing.Color]::FromArgb($random.Next(256), $random.Next(256), $random.Next(256))), $random.Next(4000), $random.Next(3000), 60, 60) } } $true
$exe = "$pwd\build\gribouille.exe"
function Ask { cmd /c "`"$exe`" --travail $($args -join ' ') > out\reponse.txt"; $code = $LASTEXITCODE; $t = [IO.File]::ReadAllText("$pwd\out\reponse.txt"); Say "== $($args -join ' ') : code $code"; Say $t; $t }
Say "langues : $((Get-WinUserLanguageList).LanguageTag -join ' ') ; lecture : $((Get-WindowsCapability -Online -Name 'Language.OCR*' | Where-Object State -eq 'Installed').Name -join ' ')"
$read = Ask lire "`"$loads\note.png`""; Check 'il lit une image' { $read -match 'vendredi 15 janvier' -and $read -match 'B-312' } 1
$read = Ask lire "`"$loads\tournée.jpg`""; Check 'même tournée' { $read -match 'vendredi 15 janvier' } 1
$read = Ask lire "`"$loads\vide.png`""; Check 'une image sans texte ne dit rien' { $read.Trim() -eq '' } 1
$light = Ask alleger "`"$loads\grande.jpg`""
$copy = $light.Split("`n")[2]; if ($copy) { $i = [System.Drawing.Image]::FromFile($copy); Say "taille $($i.Width) x $($i.Height)"; Check 'la copie est dans le bon sens, et plus petite' { $i.Width -eq 2560 -and $i.Height -eq 1920 } 1; $i.Dispose() } else { Check 'alléger répond' { $false } 1 }
Copy-Item "$loads\grande.jpg" "$loads\double.jpg"
Ask gros | Out-Null; $twins = Ask doublons; Check 'les doublons' { $twins -match 'double.jpg' } 1
Ask ranger fr | Out-Null; Get-ChildItem $loads -Recurse -File | ForEach-Object { Say $_.FullName }; Check 'les accents tiennent' { Test-Path "$loads\Images\tournée.jpg" } 1; Ask annuler | Out-Null

# La souris, pour de vrai.
(New-Object -ComObject Shell.Application).MinimizeAll(); Get-Process SystemProperties* -ErrorAction Ignore | Stop-Process -Force
Set-Content "$loads\devoir.txt" 'bonjour'; Set-Content "$loads\cours.txt" 'salut'
New-Item 'HKCU:\Software\Gribouille' -Force | Out-Null; Set-ItemProperty 'HKCU:\Software\Gribouille' Climbs 0 -Type DWord  # il reste en bas : la souris doit le trouver
Start-Process build\Kiro.exe; Start-Sleep 6
function Seek { $k = [M]::Of('GribouillePet', 'Kiro'); $script:kx = [int](($k.L + $k.Ri) / 2); $script:ky = $k.T + 93 }
$k = [M]::Of('GribouillePet', 'Kiro'); $kx = [int](($k.L + $k.Ri) / 2); $ky = $k.T + 93
Shot '0-debut'
$b = [M]::Of('GribouilleBubble', 'Gribouille'); [M]::Click($b.L + 70, $b.B - 44)
function Drag($x, $y, $to, $tx, $name) { [M]::At($x, $y); Start-Sleep -Milliseconds 300; [M]::Down(); foreach ($i in 1..20) { [M]::At([int]($x + ($to - $x) * $i / 20), [int]($y + ($tx - $y) * $i / 20)) }; Start-Sleep -Milliseconds 500; Shot $name; [M]::Up(); Start-Sleep 1 }
foreach ($f in 'devoir', 'cours') {
  Start-Process build\panier.exe "`"$loads\$f.txt`" `"$pwd\out\recu-$f.txt`""; Start-Sleep 2; Seek; Drag 150 380 $kx $ky "1-$f"
  if ($f -eq 'devoir') { Get-Process panier | Stop-Process }
}
$bag = "$env:LOCALAPPDATA\Gribouille\poche.txt"
Check 'deux fichiers dans sa poche' { (Get-Content $bag).Count -eq 2 }; Shot '2-poche'
Start-Sleep 5; Seek; [M]::Right($kx, $ky); Shot '3-menu'; $b = [M]::Of('GribouilleBubble', 'Gribouille'); [M]::Click($b.L + 149, $b.T + 94); Start-Sleep 1; Shot '4-poche'
$b = [M]::Of('GribouilleBubble', 'Gribouille'); Drag ($b.L + 149) ($b.B - 84) 150 380 '5-tout'; Shot '6-rendu'
Check 'les deux sortent ensemble' { (Test-Path out\recu-cours.txt) -and (Get-Content out\recu-cours.txt).Count -eq 2 }
Check 'sa poche est vide' { -not (Get-Content $bag -ErrorAction Ignore) }
# Une image donnée : il la lit.
Get-Process panier | Stop-Process; Start-Process build\panier.exe "`"$loads\note.png`" `"$pwd\out\recu-note.txt`""; Start-Sleep 5; Seek; Drag 150 380 $kx $ky '7-image'; Shot '8-image'
$b = [M]::Of('GribouilleBubble', 'Gribouille'); [M]::Click($b.L + 77, $b.B - 150); Shot '9-lit'; Start-Sleep 4; Shot '10-lu'
$b = [M]::Of('GribouilleBubble', 'Gribouille'); [M]::Click($b.L + 149, $b.B - 84); Check 'le texte est copié' { (Get-Clipboard -Raw) -match 'vendredi 15 janvier' }
$p = Get-Process Kiro; Say "mémoire : $([int]($p.PrivateMemorySize64 / 1MB)) Mo privés, $([int]($p.WorkingSet64 / 1MB)) Mo en tout"
Check 'aucune aide ne traîne' { @(Get-Process Kiro).Count -eq 1 }

# ————— Ses outils —————
Get-Process panier -ErrorAction Ignore | Stop-Process; Start-Sleep 3
function Volumes { & build\volumes.exe "$pwd\out\volumes.txt"; Start-Sleep -Milliseconds 300; Get-Content out\volumes.txt }
function Page { [M]::Of('GribouilleBubble', 'Gribouille') }
function Help { Seek; [M]::Right($kx, $ky); $b = Page; [M]::Click($b.L + 208, $b.B - 262) }  # « Ton PC », sans poche
Say "avant : $((Volumes) -join ' | ')"
Help; Shot '20-ton-pc'; $b = Page; [M]::Click($b.L + 77, $b.B - 84); Start-Sleep 1; Shot '21-chut'
Say "coupé : $((Volumes) -join ' | ')"; Check 'tous les micros sont muets' { $m = @(Volumes | Select-String '^micro'); $m.Count -gt 0 -and -not ($m -match 'muet=0') }
Start-Sleep 4; Shot '22-pancarte'; Help; Shot '23-rouvrir'; $b = Page; [M]::Click($b.L + 77, $b.B - 84); Check 'et se rouvrent' { -not (@(Volumes | Select-String '^micro') -match 'muet=1') }
# La musique, puis un appel.
$song = Start-Process powershell -PassThru -WindowStyle Hidden -ArgumentList '-c', "`$p = [System.Media.SoundPlayer]::new('$pwd\build\morceau.wav'); `$p.PlayLooping(); Start-Sleep 60"
Start-Sleep 6; $mine = { @(Volumes | Select-String "pid=$($song.Id) ") -join ' ' }; Say "musique : $(& $mine)"
Start-Process build\Discord.exe -ArgumentList "$pwd\build\sonnerie.wav", 0.1, 12 -WindowStyle Hidden -RedirectStandardOutput out\appel.txt; Start-Sleep 6; Say "appel : $(& $mine) ; $((Volumes) -join ' | ') ; $(Get-Content out\appel.txt)"
Check 'la musique baisse pendant un appel' { (& $mine) -match 'volume=35' } 3
Start-Sleep 8; Say "après : $(& $mine)"; Check 'et remonte après' { (& $mine) -match 'volume=100' } 6
Stop-Process $song.Id -ErrorAction Ignore
# Sa pipette, son clavier, sa journée.
function Tools { Help; $b = Page; [M]::Click($b.L + 208, $b.B - 84) }
Start-Process notepad; Start-Sleep 4
Tools; Shot '24-outils'; $b = Page; [M]::Click($b.L + 54, $b.B - 122); [M]::At(700, 300); Start-Sleep 1; Shot '25-pipette'; [M]::Down(); [M]::Up(); Start-Sleep 1; Shot '26-couleur'; Say "couleur : $(Get-Clipboard)"
Check 'la pipette copie une couleur' { (Get-Clipboard) -match '^#[0-9A-F]{6}$' }
Tools; $b = Page; [M]::Click($b.L + 149, $b.B - 122); Shot '27-clavier'; $b = Page; [M]::Click($b.L + 149, $b.B - 84); Start-Sleep 1; Shot '28-bloque'
Set-Clipboard 'rien'; [M]::Click(700, 300); [System.Windows.Forms.SendKeys]::SendWait('abc'); Start-Sleep 1; Shot '29-rien'
$b = Page; [M]::Click($b.L + 149, $b.B - 44); Start-Sleep 1; Shot '30-propre'; [M]::Click(700, 300); [System.Windows.Forms.SendKeys]::SendWait('oui'); Start-Sleep 1; Shot '30-oui'; [System.Windows.Forms.SendKeys]::SendWait('^(a)'); [System.Windows.Forms.SendKeys]::SendWait('^(c)'); Start-Sleep 1; Say "écrit : $(Get-Clipboard)"; Check 'le clavier bloqué puis rendu' { (Get-Clipboard) -eq 'oui' } 1
Tools; $b = Page; [M]::Click($b.L + 242, $b.B - 122); $b = Page; [M]::Click($b.L + 149, $b.B - 84); [M]::Click(700, 300); Start-Sleep 13; Tools; $b = Page; [M]::Click($b.L + 242, $b.B - 122); Shot '31-journee'
# Dans un vrai dossier de l'Explorateur.
New-Item -ItemType Directory -Force C:\dest | Out-Null; explorer C:\dest; Start-Sleep 5
Start-Process build\panier.exe "`"$loads\devoir.txt`" `"$pwd\out\x.txt`""; Start-Sleep 2; Seek; Drag 150 380 $kx $ky '40-donne'; Get-Process panier | Stop-Process
Start-Sleep 6; Shot '41-explorateur'; Seek; [M]::Right($kx, $ky); $b = Page; [M]::Click($b.L + 149, $b.T + 94); $b = Page; Drag ($b.L + 149) ($b.B - 84) 900 420 '42-vers-explorateur'; Start-Sleep 2; Shot '43-depose'
Say "dest : $((Get-ChildItem C:\dest).Name -join ' ') ; encore là : $(Test-Path "$loads\devoir.txt")"
Help; $b = Page; [M]::Click($b.L + 149, $b.B - 283); Start-Sleep 1; Shot '44-scan'
$p = Get-Process Kiro; Say "mémoire à la fin : $([int]($p.PrivateMemorySize64 / 1MB)) Mo privés, $([int]($p.WorkingSet64 / 1MB)) Mo en tout"

# ————— À deux —————
Get-Process notepad, panier -ErrorAction Ignore | Stop-Process; Start-Sleep 2
Start-Process build\Bambou.exe; Start-Sleep 7; $b = Page; [M]::Click($b.L + 70, $b.B - 44); Start-Sleep 1
function Turn($who) { $k = [M]::Of('GribouillePet', $who); [M]::Right([int](($k.L + $k.Ri) / 2), $k.T + 93) }
function HelpOf($who) { Turn $who; Shot "50-$who"; $b = Page; [M]::Click($b.L + 208, $b.B - 262) }
HelpOf 'Bambou'; Shot '51-aide'; $b = Page; [M]::Click($b.L + 77, $b.B - 78); Start-Sleep 2; Shot '52-deux-pancartes'
Check 'le deuxième coupe le micro' { -not (@(Volumes | Select-String '^micro') -match 'muet=0') }
[M]::Close('Bambou'); Start-Sleep 5; Check 'il part, le micro reste coupé' { (@(Volumes | Select-String '^micro') -match 'muet=1') -and -not (Get-Process Bambou -ErrorAction Ignore) }
[M]::Close('Kiro'); Start-Sleep 5; Check 'le dernier part, le micro se rouvre' { -not (@(Volumes | Select-String '^micro') -match 'muet=1') -and -not (Get-Process Kiro -ErrorAction Ignore) }
# ————— La veille, avec des minutes de deux secondes —————
Start-Process build\Vite.exe; Start-Sleep 6; $b = Page; if ($b.Ri) { [M]::Click($b.L + 70, $b.B - 44) }; Start-Sleep 1
HelpOf 'Vite'; $b = Page; [M]::Click($b.L + 77, $b.B - 220); Shot '60-veille'; $b = Page; [M]::Click($b.L + 77, $b.B - 125); Start-Sleep 3; Shot '61-prevenu'
$b = Page; [M]::Click($b.L + 77, $b.B - 44); Start-Sleep 1; Shot '62-annule'; Start-Sleep 30; Shot '63-toujours-la'
HelpOf 'Vite'; $b = Page; [M]::Click($b.L + 77, $b.B - 220); $b = Page; [M]::Click($b.L + 77, $b.B - 125); Start-Sleep 34; Shot '64-dodo'; [M]::At(500, 500); Start-Sleep 2; Shot '65-reveil'
Check 'il est toujours là après la veille' { @(Get-Process Vite).Count -eq 1 }
powercfg /a | ForEach-Object { Say $_ }
