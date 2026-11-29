# Regenerates docs/images/title-light.png and title-dark.png (README header).
Add-Type -AssemblyName System.Drawing
$root = Split-Path $PSScriptRoot -Parent
$out = Join-Path $root 'docs\images'
New-Item -ItemType Directory -Force $out | Out-Null

# Largest entry of the app icon (PNG-compressed).
$ico = [IO.File]::ReadAllBytes((Join-Path $root 'res\app.ico'))
$count = [BitConverter]::ToUInt16($ico, 4); $best = 0; $bestSize = 0
for ($i = 0; $i -lt $count; $i++) {
    $e = 6 + 16 * $i; $w = if ($ico[$e] -eq 0) { 256 } else { $ico[$e] }
    if ($w -gt $bestSize) { $bestSize = $w; $best = $e }
}
$len = [BitConverter]::ToInt32($ico, $best + 8); $off = [BitConverter]::ToInt32($ico, $best + 12)
$icon = [Drawing.Image]::FromStream((New-Object IO.MemoryStream (, $ico[$off..($off + $len - 1)])))

$fontName = if ((New-Object Drawing.Text.InstalledFontCollection).Families.Name -contains 'Segoe UI Variable Display') { 'Segoe UI Variable Display' } else { 'Segoe UI' }
foreach ($theme in 'light', 'dark') {
    $bmp = New-Object Drawing.Bitmap 1400, 320
    $g = [Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'; $g.TextRenderingHint = 'AntiAliasGridFit'; $g.InterpolationMode = 'HighQualityBicubic'
    $g.Clear([Drawing.Color]::Transparent)
    $font = New-Object Drawing.Font $fontName, 150, ([Drawing.FontStyle]::Bold), ([Drawing.GraphicsUnit]::Pixel)
    $text = 'DolbySwitch'
    $size = $g.MeasureString($text, $font)
    $iconSize = 230; $gap = 40
    $total = $iconSize + $gap + $size.Width
    $x = (1400 - $total) / 2
    $g.DrawImage($icon, [float]$x, [float]45, [float]$iconSize, [float]$iconSize)
    $color = if ($theme -eq 'light') { [Drawing.Color]::FromArgb(28, 28, 30) } else { [Drawing.Color]::White }
    $g.DrawString($text, $font, (New-Object Drawing.SolidBrush $color), [float]($x + $iconSize + $gap), [float](160 - $size.Height / 2))
    $g.Dispose()
    # Trim transparent margins.
    $minX = 1400; $maxX = 0; $minY = 320; $maxY = 0
    for ($yy = 0; $yy -lt 320; $yy += 2) { for ($xx = 0; $xx -lt 1400; $xx += 2) {
        if ($bmp.GetPixel($xx, $yy).A -gt 0) { $minX = [Math]::Min($minX, $xx); $maxX = [Math]::Max($maxX, $xx); $minY = [Math]::Min($minY, $yy); $maxY = [Math]::Max($maxY, $yy) } } }
    $rect = New-Object Drawing.Rectangle ([Math]::Max(0, $minX - 8)), ([Math]::Max(0, $minY - 8)), ([Math]::Min(1400, $maxX + 10) - [Math]::Max(0, $minX - 8)), ([Math]::Min(320, $maxY + 10) - [Math]::Max(0, $minY - 8))
    $bmp.Clone($rect, $bmp.PixelFormat).Save((Join-Path $out "title-$theme.png"), [Drawing.Imaging.ImageFormat]::Png)
    $bmp.Dispose()
}
"Wrote $out\title-light.png and title-dark.png"
