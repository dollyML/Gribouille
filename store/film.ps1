$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type 'using System; using System.Runtime.InteropServices; public static class M { [DllImport("user32.dll")] public static extern bool SetProcessDPIAware(); [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y); [DllImport("user32.dll")] public static extern void mouse_event(uint f, int a, int b, int c, IntPtr e); public static void D(){mouse_event(2,0,0,0,IntPtr.Zero);} public static void U(){mouse_event(4,0,0,0,IntPtr.Zero);} public static void L(){mouse_event(2,0,0,0,IntPtr.Zero);System.Threading.Thread.Sleep(30);mouse_event(4,0,0,0,IntPtr.Zero);} public static void R(){mouse_event(8,0,0,0,IntPtr.Zero);System.Threading.Thread.Sleep(30);mouse_event(16,0,0,0,IntPtr.Zero);} }'
[void][M]::SetProcessDPIAware()
$jpeg = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object MimeType -eq 'image/jpeg'
$quality = [System.Drawing.Imaging.EncoderParameters]::new(1); $quality.Param[0] = [System.Drawing.Imaging.EncoderParameter]::new([System.Drawing.Imaging.Encoder]::Quality, [long]92)
$shots = New-Item -ItemType Directory -Force build/store/fiche
function Shot($name) { $f = [System.Drawing.Bitmap]::new(1920, 1080); $g = [System.Drawing.Graphics]::FromImage($f); $g.CopyFromScreen(0, 0, 0, 0, $f.Size); $f.Save("$shots/$name.png"); $g.Dispose(); $f.Dispose() }
# $path : [seconde, x, y, action] ; la souris glisse d'un point au suivant. $mouse : sinon, elle ne bouge pas du tout.
function Film($dir, $x0, $y0, $w, $h, $path, $mouse) {
    $out = New-Item -ItemType Directory -Force "build/$dir"
    $clock = [Diagnostics.Stopwatch]::StartNew(); $n = 0; $next = 1; $times = @()
    while ($next -lt $path.Count) {
        $now = $clock.Elapsed.TotalSeconds; $a = $path[$next - 1]; $b = $path[$next]
        $p = [Math]::Min(1, ($now - $a[0]) / [Math]::Max(0.01, $b[0] - $a[0])); $p = $p * $p * (3 - 2 * $p)
        $x = [int]($a[1] + ($b[1] - $a[1]) * $p); $y = [int]($a[2] + ($b[2] - $a[2]) * $p)
        if ($mouse) { [void][M]::SetCursorPos($x, $y) }
        if ($now -ge $b[0]) { switch ($b[3]) { 'L' { [M]::L() } 'R' { [M]::R() } 'D' { [M]::D() } 'U' { [M]::U() } 'N' { [M]::mouse_event(1, 1, 0, 0, [IntPtr]::Zero) } }; $next++ }
        $f = [System.Drawing.Bitmap]::new($w, $h); $g = [System.Drawing.Graphics]::FromImage($f)
        $g.CopyFromScreen($x0, $y0, 0, 0, $f.Size)
        if ($mouse) { [System.Windows.Forms.Cursors]::Default.Draw($g, [System.Drawing.Rectangle]::new($x - $x0, $y - $y0, 32, 32)) }; $g.Dispose()
        $f.Save("$out/$('{0:d4}' -f $n).jpg", $jpeg, $quality); $f.Dispose(); $times += '{0:f3}' -f $now; $n++
        $wait = 33 - ($clock.Elapsed.TotalSeconds - $now) * 1000; if ($wait -gt 0) { Start-Sleep -Milliseconds $wait }
    }
    $times -join "`n" | Set-Content "$out/times.txt"
}
function At($x, $y, $what) { [void][M]::SetCursorPos($x, $y); Start-Sleep -Milliseconds 250; if ($what -eq 'L') { [M]::L() } elseif ($what -eq 'R') { [M]::R() }; Start-Sleep -Milliseconds 700 }
function Edge($hash) {
    Get-Process msedge -ErrorAction Ignore | Stop-Process -Force; Start-Sleep 1
    Start-Process msedge "--no-first-run --disable-features=Translate --hide-crash-restore-bubble --accept-lang=fr --start-maximized --app=http://localhost:8123/$hash"; Start-Sleep 9
}

Stop-Service w32time -ErrorAction Ignore
Set-Date '2027-05-15 15:30' | Out-Null
Edge ''
$path = @(@(0,1500,900,''),@(3.6,1500,900,''),@(4.4,1740,905,'L'),@(5.2,1640,960,''),@(7.6,1640,960,''),@(8.2,1862,985,''))
$t = 8.2; foreach ($i in 1..5) { $t += 0.17; $path += ,@($t,1904,985,''); $t += 0.17; $path += ,@($t,1862,985,'') }
$path += @(@(10.5,1760,960,''),@(12,1760,960,''),@(12.6,1883,1008,'R'),@(13.6,1839,766,''),@(14.4,1839,766,'L'),@(15.1,1689,766,''),@(15.7,1689,766,'L'),@(16.5,1640,930,''),@(22,1640,930,''),@(22.7,1883,1002,'D'),@(23.4,1830,860,''),@(23.85,1810,820,''),@(24.01,1722,800,'U'),@(24.8,1650,760,''),@(41,1560,740,''))
Start-Process build/store/Kiro.exe
Film 'film' 1280 600 640 480 $path $true
Start-Sleep 4
Get-Process Kiro | Stop-Process -Force
Get-ChildItem HKCU:\Software\Gribouille | Remove-ItemProperty -Name Offset -ErrorAction Ignore
At 1500 560 ''; Start-Process build/store/Kiro.exe; Start-Sleep 12
# La fiche du Store : l'accueil, le menu, l'atelier, la nuit.
$t = 0; foreach ($i in 1..5) { [void][M]::SetCursorPos(1904, 985); Start-Sleep -Milliseconds 170; [void][M]::SetCursorPos(1862, 985); Start-Sleep -Milliseconds 170 }
Start-Sleep -Milliseconds 500; Shot '1-accueil'
Start-Sleep 4; At 1883 1008 'R'; Shot '2-menu'; At 1500 700 ''
At 1839 766 'L'; Shot '2b-collations'; At 1500 1000 'L'
Edge '#/atelier'; At 1883 1008 'R'; At 1710 905 'L'; At 1788 824 'L'; Shot '3-atelier'; At 1500 1000 'L'
Edge ''
# Personne ne touche à rien : il part se promener.
At 900 620 ''; Start-Sleep 192
Film 'film2' 640 720 1280 360 @(@(0,0,0,''),@(22,0,0,'N'),@(33,0,0,'')) $false
Get-Process Kiro | Stop-Process -Force; Start-Sleep 1
Set-Date '2027-12-10 22:40' | Out-Null
Start-Process build/store/Kiro.exe; Start-Sleep 14; Shot '4-nuit'
[M]::mouse_event(1, 1, 0, 0, [IntPtr]::Zero)
Start-Sleep 20; Shot '4b-nuit'
Get-Process Kiro | Stop-Process -Force; Start-Sleep 1
Set-Date '2027-07-20 14:10' | Out-Null
Start-Process build/store/Kiro.exe; Start-Sleep 12; Shot '5-ete'
