$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type 'using System; using System.Runtime.InteropServices; public static class M { [DllImport("user32.dll")] public static extern bool SetProcessDPIAware(); [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y); [DllImport("user32.dll")] public static extern void mouse_event(uint f, int a, int b, int c, IntPtr e); public static void D(){mouse_event(2,0,0,0,IntPtr.Zero);} public static void U(){mouse_event(4,0,0,0,IntPtr.Zero);} public static void L(){mouse_event(2,0,0,0,IntPtr.Zero);System.Threading.Thread.Sleep(30);mouse_event(4,0,0,0,IntPtr.Zero);} public static void R(){mouse_event(8,0,0,0,IntPtr.Zero);System.Threading.Thread.Sleep(30);mouse_event(16,0,0,0,IntPtr.Zero);} }'
[void][M]::SetProcessDPIAware()
$out = New-Item -ItemType Directory -Force build/film
$x0 = 1280; $y0 = 600
$jpeg = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object MimeType -eq 'image/jpeg'
$quality = [System.Drawing.Imaging.EncoderParameters]::new(1); $quality.Param[0] = [System.Drawing.Imaging.EncoderParameter]::new([System.Drawing.Imaging.Encoder]::Quality, [long]92)
# [seconde, x, y, action]
$path = @(@(0,1500,900,''),@(4.2,1500,900,''),@(5,1740,905,'L'),@(5.8,1640,960,''),@(7.5,1640,960,''),@(8.1,1862,985,''))
$t = 8.1; foreach ($i in 1..5) { $t += 0.17; $path += ,@($t,1904,985,''); $t += 0.17; $path += ,@($t,1862,985,'') }
$path += @(@(10.4,1760,960,''),@(12,1760,960,''),@(12.6,1883,1008,'R'),@(13.6,1710,741,''),@(14.6,1710,741,'L'),@(15.4,1710,782,''),@(16,1710,782,'L'),@(16.8,1640,930,''),@(22.5,1640,930,''),@(23.2,1883,1002,'D'),@(23.7,1840,860,''),@(24.3,1800,820,''),@(24.48,1660,770,'U'),@(25.3,1600,900,''),@(36,1560,880,''))
Start-Process build/store/Kiro.exe
$clock = [Diagnostics.Stopwatch]::StartNew(); $n = 0; $next = 1; $frames = @(); $times = @()
while ($next -lt $path.Count) {
    $now = $clock.Elapsed.TotalSeconds; $a = $path[$next - 1]; $b = $path[$next]
    $p = [Math]::Min(1, ($now - $a[0]) / [Math]::Max(0.01, $b[0] - $a[0])); $p = $p * $p * (3 - 2 * $p)
    $x = [int]($a[1] + ($b[1] - $a[1]) * $p); $y = [int]($a[2] + ($b[2] - $a[2]) * $p)
    [void][M]::SetCursorPos($x, $y)
    if ($now -ge $b[0]) { if ($b[3] -eq 'L') { [M]::L() } elseif ($b[3] -eq 'R') { [M]::R() } elseif ($b[3] -eq 'D') { [M]::D() } elseif ($b[3] -eq 'U') { [M]::U() }; $next++ }
    $f = [System.Drawing.Bitmap]::new(640, 480); $g = [System.Drawing.Graphics]::FromImage($f)
    $g.CopyFromScreen($x0, $y0, 0, 0, $f.Size)
    [System.Windows.Forms.Cursors]::Default.Draw($g, [System.Drawing.Rectangle]::new($x - $x0, $y - $y0, 32, 32)); $g.Dispose()
    $f.Save("$out/$('{0:d4}' -f $n).jpg", $jpeg, $quality); $f.Dispose(); $times += '{0:f3}' -f $now; $n++
    $wait = 60 - ($clock.Elapsed.TotalSeconds - $now) * 1000; if ($wait -gt 0) { Start-Sleep -Milliseconds $wait }
}
$times -join "`n" | Set-Content "$out/times.txt"
