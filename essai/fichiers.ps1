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
Start-Process build\Kiro.exe; Start-Sleep 6
$k = [M]::Of('GribouillePet', 'Kiro'); $kx = [int](($k.L + $k.Ri) / 2); $ky = $k.T + 93
Shot '0-debut'
$b = [M]::Of('GribouilleBubble', 'Gribouille'); [M]::Click($b.L + 70, $b.B - 44)
function Drag($x, $y, $to, $tx, $name) { [M]::At($x, $y); Start-Sleep -Milliseconds 300; [M]::Down(); foreach ($i in 1..20) { [M]::At([int]($x + ($to - $x) * $i / 20), [int]($y + ($tx - $y) * $i / 20)) }; Start-Sleep -Milliseconds 500; Shot $name; [M]::Up(); Start-Sleep 1 }
foreach ($f in 'devoir', 'cours') {
  Start-Process build\panier.exe "`"$loads\$f.txt`" `"$pwd\out\recu-$f.txt`""; Start-Sleep 2; Drag 150 380 $kx $ky "1-$f"
  if ($f -eq 'devoir') { Get-Process panier | Stop-Process }
}
$bag = "$env:LOCALAPPDATA\Gribouille\poche.txt"
Check 'deux fichiers dans sa poche' { (Get-Content $bag).Count -eq 2 }; Shot '2-poche'
Start-Sleep 5; [M]::Right($kx, $ky); Shot '3-menu'; $b = [M]::Of('GribouilleBubble', 'Gribouille'); [M]::Click($b.L + 149, $b.T + 138); Start-Sleep 1; Shot '4-poche'
$b = [M]::Of('GribouilleBubble', 'Gribouille'); Drag ($b.L + 149) ($b.B - 84) 150 380 '5-tout'; Shot '6-rendu'
Check 'les deux sortent ensemble' { (Test-Path out\recu-cours.txt) -and (Get-Content out\recu-cours.txt).Count -eq 2 }
Check 'sa poche est vide' { -not (Get-Content $bag -ErrorAction Ignore) }
# Une image donnée : il la lit.
Get-Process panier | Stop-Process; Start-Process build\panier.exe "`"$loads\note.png`" `"$pwd\out\recu-note.txt`""; Start-Sleep 5; Drag 150 380 $kx $ky '7-image'; Shot '8-image'
$b = [M]::Of('GribouilleBubble', 'Gribouille'); [M]::Click($b.L + 77, $b.B - 150); Shot '9-lit'; Start-Sleep 4; Shot '10-lu'
$b = [M]::Of('GribouilleBubble', 'Gribouille'); [M]::Click($b.L + 149, $b.B - 84); Check 'le texte est copié' { (Get-Clipboard -Raw) -match 'vendredi 15 janvier' }
$p = Get-Process Kiro; Say "mémoire : $([int]($p.PrivateMemorySize64 / 1MB)) Mo privés, $([int]($p.WorkingSet64 / 1MB)) Mo en tout"
Check 'aucune aide ne traîne' { @(Get-Process Kiro).Count -eq 1 }
