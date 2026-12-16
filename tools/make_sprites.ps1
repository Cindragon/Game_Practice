# Draws the original sprites for "Sky Hopper" (the jumping game).
# Run from anywhere on Windows:  pwsh tools/make_sprites.ps1
# Writes Doodlejumpgame/doodle.png (80x80), platform.png (68x14) and background.png (400x533).
# Sizes and the feet position (y ~ 70, x 20..50) match what Doodlejumpgame.cpp expects.
Add-Type -AssemblyName System.Drawing
$dir = Join-Path (Split-Path $PSScriptRoot -Parent) 'Doodlejumpgame'

function New-Canvas($w, $h) {
    $bmp = New-Object System.Drawing.Bitmap $w, $h, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = 'AntiAlias'
    $g.Clear([System.Drawing.Color]::Transparent)
    return $bmp, $g
}
function C($hex, $a = 255) { $c = [System.Drawing.ColorTranslator]::FromHtml($hex); [System.Drawing.Color]::FromArgb($a, $c) }
function Brush($hex, $a = 255) { New-Object System.Drawing.SolidBrush (C $hex $a) }
function Pen($hex, $w) { $p = New-Object System.Drawing.Pen (C $hex), $w; $p.LineJoin = 'Round'; $p.StartCap = 'Round'; $p.EndCap = 'Round'; $p }
function RoundRect($x, $y, $w, $h, $r) {
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $p.AddArc($x, $y, 2 * $r, 2 * $r, 180, 90)
    $p.AddArc($x + $w - 2 * $r, $y, 2 * $r, 2 * $r, 270, 90)
    $p.AddArc($x + $w - 2 * $r, $y + $h - 2 * $r, 2 * $r, 2 * $r, 0, 90)
    $p.AddArc($x, $y + $h - 2 * $r, 2 * $r, 2 * $r, 90, 90)
    $p.CloseFigure(); $p
}

# ---------- hopper: a round orange critter with big eyes, springy legs and an antenna ----------
$bmp, $g = New-Canvas 80 80
$outline = Pen '#3b2314' 2.5
# legs (springs) ending at y ~ 72
$leg = Pen '#3b2314' 3
$g.DrawLines($leg, [System.Drawing.PointF[]]@([System.Drawing.PointF]::new(28, 54), [System.Drawing.PointF]::new(24, 60), [System.Drawing.PointF]::new(30, 64), [System.Drawing.PointF]::new(25, 70)))
$g.DrawLines($leg, [System.Drawing.PointF[]]@([System.Drawing.PointF]::new(44, 54), [System.Drawing.PointF]::new(40, 60), [System.Drawing.PointF]::new(46, 64), [System.Drawing.PointF]::new(41, 70)))
$g.FillEllipse((Brush '#2d6cdf'), 18, 67, 14, 6); $g.DrawEllipse($outline, 18, 67, 14, 6)
$g.FillEllipse((Brush '#2d6cdf'), 34, 67, 14, 6); $g.DrawEllipse($outline, 34, 67, 14, 6)
# antenna
$g.DrawBezier((Pen '#3b2314' 2.5), 38, 18, 36, 10, 44, 6, 48, 4)
$g.FillEllipse((Brush '#ffd23f'), 44, 0, 9, 9); $g.DrawEllipse((Pen '#3b2314' 2), 44, 0, 9, 9)
# body
$g.FillEllipse((Brush '#ff8c32'), 14, 16, 48, 42)
$g.FillEllipse((Brush '#ffb36b'), 22, 34, 30, 20)        # belly
$g.FillEllipse((Brush '#ffffff' 90), 22, 21, 14, 8)      # shine
$g.DrawEllipse($outline, 14, 16, 48, 42)
# eyes (looking right)
foreach ($ex in 34, 48) {
    $g.FillEllipse((Brush '#ffffff'), $ex - 7, 24, 14, 16); $g.DrawEllipse((Pen '#3b2314' 2), $ex - 7, 24, 14, 16)
    $g.FillEllipse((Brush '#1d1d1d'), $ex - 1, 29, 7, 8)
    $g.FillEllipse((Brush '#ffffff'), $ex + 2, 30, 2.5, 2.5)
}
# smile and cheek
$g.DrawArc((Pen '#3b2314' 2), 46, 40, 10, 7, 10, 150)
$g.FillEllipse((Brush '#ff5a5a' 140), 52, 40, 7, 5)
$g.Dispose(); $bmp.Save((Join-Path $dir 'doodle.png'), [System.Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()

# ---------- platform: a small cloud-topped grass ledge ----------
$bmp, $g = New-Canvas 68 14
$g.FillPath((Brush '#8b5a2b'), (RoundRect 1 4 66 9 4))
$g.FillPath((Brush '#5cc23a'), (RoundRect 1 1 66 7 3.5))
$g.FillRectangle((Brush '#7fe05a'), 6, 2, 56, 2)
foreach ($x in 10, 26, 44, 58) { $g.FillEllipse((Brush '#6b4421'), $x, 9, 3, 2) }
$g.DrawPath((Pen '#2f5d1c' 1.2), (RoundRect 1 1 66 12 4))
$g.Dispose(); $bmp.Save((Join-Path $dir 'platform.png'), [System.Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()

# ---------- background: soft sky gradient with clouds and distant hills ----------
$bmp, $g = New-Canvas 400 533
$rect = New-Object System.Drawing.Rectangle 0, 0, 400, 533
$sky = New-Object System.Drawing.Drawing2D.LinearGradientBrush $rect, (C '#7cc8f5'), (C '#e8f6ff'), 90
$g.FillRectangle($sky, $rect)
$rnd = New-Object System.Random 11
for ($i = 0; $i -lt 9; $i++) {
    $cx = $rnd.Next(-30, 380); $cy = $rnd.Next(20, 440); $s = $rnd.Next(30, 60); $a = $rnd.Next(120, 200)
    $b = Brush '#ffffff' $a
    $g.FillEllipse($b, $cx, $cy, $s * 1.6, $s * 0.6)
    $g.FillEllipse($b, $cx + $s * 0.3, $cy - $s * 0.3, $s * 0.8, $s * 0.7)
    $g.FillEllipse($b, $cx + $s * 0.8, $cy - $s * 0.15, $s * 0.7, $s * 0.55)
}
$g.FillEllipse((Brush '#9fd98a' 170), -80, 470, 320, 160)
$g.FillEllipse((Brush '#86cc73' 190), 160, 485, 340, 150)
$g.Dispose(); $bmp.Save((Join-Path $dir 'background.png'), [System.Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()
"sprites written to $dir"
