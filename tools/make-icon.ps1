# Regenerates res/app.ico (rounded gradient tile with equalizer bars), PNG-compressed entries.
Add-Type -AssemblyName System.Drawing
$out = Join-Path $PSScriptRoot '..\res\app.ico'
$sizes = 16, 20, 24, 32, 40, 48, 64, 256
$pngs = foreach ($s in $sizes) {
    $bmp = New-Object Drawing.Bitmap $s, $s, ([Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'
    $g.Clear([Drawing.Color]::Transparent)
    $r = [float]($s * 0.22); $d = $r * 2; $w = [float]($s - 1)
    $path = New-Object Drawing.Drawing2D.GraphicsPath
    $path.AddArc(0.5, 0.5, $d, $d, 180, 90); $path.AddArc($w - $d, 0.5, $d, $d, 270, 90)
    $path.AddArc($w - $d, $w - $d, $d, $d, 0, 90); $path.AddArc(0.5, $w - $d, $d, $d, 90, 90); $path.CloseFigure()
    $brush = New-Object Drawing.Drawing2D.LinearGradientBrush (New-Object Drawing.PointF 0, 0), (New-Object Drawing.PointF $s, $s),
        ([Drawing.Color]::FromArgb(124, 58, 237)), ([Drawing.Color]::FromArgb(18, 165, 148))
    $g.FillPath($brush, $path)
    $white = New-Object Drawing.SolidBrush ([Drawing.Color]::White)
    $bw = $s * 0.13; $gap = $s * 0.085; $x0 = ($s - (3 * $bw + 2 * $gap)) / 2; $base = $s * 0.76
    foreach ($i in 0..2) {
        $h = $s * @(0.30, 0.52, 0.40)[$i]
        $x = $x0 + $i * ($bw + $gap)
        $bar = New-Object Drawing.Drawing2D.GraphicsPath
        $br = [Math]::Min($bw / 2, $h / 2); $bd = $br * 2
        $bar.AddArc($x, $base - $h, $bd, $bd, 180, 180); $bar.AddArc($x, $base - $bd, $bd, $bd, 0, 180); $bar.CloseFigure()
        $g.FillPath($white, $bar)
    }
    $g.Dispose()
    $ms = New-Object IO.MemoryStream
    $bmp.Save($ms, [Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()
    , $ms.ToArray()
}
$fs = [IO.File]::Create($out); $bw = New-Object IO.BinaryWriter $fs
$bw.Write([uint16]0); $bw.Write([uint16]1); $bw.Write([uint16]$sizes.Count)
$offset = 6 + 16 * $sizes.Count
for ($i = 0; $i -lt $sizes.Count; $i++) {
    $s = $sizes[$i]; $b = if ($s -ge 256) { 0 } else { $s }
    $bw.Write([byte]$b); $bw.Write([byte]$b); $bw.Write([byte]0); $bw.Write([byte]0)
    $bw.Write([uint16]1); $bw.Write([uint16]32); $bw.Write([uint32]$pngs[$i].Length); $bw.Write([uint32]$offset)
    $offset += $pngs[$i].Length
}
foreach ($p in $pngs) { $bw.Write($p) }
$bw.Close()
"Wrote $out"
