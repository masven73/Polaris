# Draws the Polaris app icon and writes Resources\Polaris.ico, with all sizes Windows uses (16-256 px):
# the pole star with star trails around it, which also look like the grooves of a record.
# Run from the repository root:  powershell -ExecutionPolicy Bypass -File Resources\MakeIcon.ps1
# Give a file name to also write a 256 px preview:  ... -File Resources\MakeIcon.ps1 -Preview C:\Temp\icon.png

param ([string] $Preview = '')

Add-Type -AssemblyName System.Drawing
$ErrorActionPreference = 'Stop'

$size = 512   # drawn large, then scaled down for each icon size

function New-Colour ([int] $a, [string] $hex)
{
    $c = [System.Drawing.ColorTranslator]::FromHtml($hex)
    return [System.Drawing.Color]::FromArgb($a, $c.R, $c.G, $c.B)
}

function New-RoundedRect ([float] $x, [float] $y, [float] $w, [float] $h, [float] $r)
{
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $d = 2 * $r
    $p.AddArc($x, $y, $d, $d, 180, 90)
    $p.AddArc($x + $w - $d, $y, $d, $d, 270, 90)
    $p.AddArc($x + $w - $d, $y + $h - $d, $d, $d, 0, 90)
    $p.AddArc($x, $y + $h - $d, $d, $d, 90, 90)
    $p.CloseFigure()
    return $p
}

# A star with four points, curved inwards between them
function New-Star ([float] $centre, [float] $radius, [float] $waist)
{
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    for ($i = 0; $i -lt 4; $i++)
    {
        $a = $i * [Math]::PI / 2
        $b = $a + [Math]::PI / 2
        $m = $a + [Math]::PI / 4
        $from = New-Object System.Drawing.PointF (($centre + $radius * [Math]::Sin($a)), ($centre - $radius * [Math]::Cos($a)))
        $to   = New-Object System.Drawing.PointF (($centre + $radius * [Math]::Sin($b)), ($centre - $radius * [Math]::Cos($b)))
        $mid  = New-Object System.Drawing.PointF (($centre + $waist * [Math]::Sin($m)), ($centre - $waist * [Math]::Cos($m)))
        $p.AddBezier($from, $mid, $mid, $to)
    }
    $p.CloseFigure()
    return $p
}

# The small version has fewer, thicker trails and a bigger star, to stay clear at 16-24 px
function New-Drawing ([bool] $isSmall)
{
    $bitmap = New-Object System.Drawing.Bitmap ($size, $size, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bitmap)
    $g.SmoothingMode      = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $g.CompositingQuality = [System.Drawing.Drawing2D.CompositingQuality]::HighQuality

    # Rounded tile: night sky
    $margin = if ($isSmall) { 4 } else { 16 }
    $tile = New-RoundedRect $margin $margin ($size - 2 * $margin) ($size - 2 * $margin) 96
    $sky  = New-Object System.Drawing.Drawing2D.LinearGradientBrush ((New-Object System.Drawing.Rectangle 0, 0, $size, $size),
                                                                       (New-Colour 255 '#10131c'), (New-Colour 255 '#22304a'),
                                                                       [System.Drawing.Drawing2D.LinearGradientMode]::Vertical)
    $g.FillPath($sky, $tile)

    # Star trails: radius, start angle, length (degrees), width, opacity
    $trails = if ($isSmall) { @((190, -75, 120, 40, 255), (190, 105, 120, 40, 255)) }
              else { @((206, -70, 105, 12, 255), (206, 115, 95, 12, 220), (172, -10, 85, 10, 170), (172, 165, 110, 10, 200),
                       (138, -80, 80, 9, 200), (138, 90, 95, 9, 150)) }

    foreach ($t in $trails)
    {
        $pen = New-Object System.Drawing.Pen ((New-Colour $t[4] '#3ec8e0'), $t[3])
        $pen.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
        $pen.EndCap   = [System.Drawing.Drawing2D.LineCap]::Round
        $g.DrawArc($pen, [float] (256 - $t[0]), [float] (256 - $t[0]), [float] (2 * $t[0]), [float] (2 * $t[0]), [float] $t[1], [float] $t[2])
        $pen.Dispose()
    }

    # Soft glow, then the star itself
    $glow = New-Object System.Drawing.Drawing2D.GraphicsPath
    $glow.AddEllipse(126, 126, 260, 260)
    $glowBrush = New-Object System.Drawing.Drawing2D.PathGradientBrush ($glow)
    $glowBrush.CenterColor    = New-Colour 150 '#3ec8e0'
    $glowBrush.SurroundColors = [System.Drawing.Color[]] @((New-Colour 0 '#3ec8e0'))
    $g.FillPath($glowBrush, $glow)

    $star = if ($isSmall) { New-Star 256 165 50 } else { New-Star 256 128 22 }
    $g.FillPath((New-Object System.Drawing.SolidBrush (New-Colour 255 '#f4fbff')), $star)

    if (! $isSmall)
    {
        $g.DrawPath((New-Object System.Drawing.Pen ((New-Colour 90 '#3ec8e0'), 4)), $tile)
    }

    $g.Dispose()
    return $bitmap
}

$large = New-Drawing $false
$small = New-Drawing $true

# One icon size, scaled down from the drawing, as PNG data
function Get-PngBytes ([int] $px)
{
    $source = if ($px -le 24) { $small } else { $large }
    $scaled = New-Object System.Drawing.Bitmap ($px, $px, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($scaled)
    $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $g.PixelOffsetMode   = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
    $g.DrawImage($source, 0, 0, $px, $px)
    $g.Dispose()
    $stream = New-Object System.IO.MemoryStream
    $scaled.Save($stream, [System.Drawing.Imaging.ImageFormat]::Png)
    $scaled.Dispose()
    return ,$stream.ToArray()
}

# .ico: a header, one 16-byte entry per size, then the PNG data of each
$sizes  = 16, 20, 24, 32, 40, 48, 64, 128, 256
$images = @($sizes | ForEach-Object { ,(Get-PngBytes $_) })
$file   = New-Object System.IO.MemoryStream
$w      = New-Object System.IO.BinaryWriter ($file)
$w.Write([UInt16] 0); $w.Write([UInt16] 1); $w.Write([UInt16] $sizes.Count)
$offset = 6 + 16 * $sizes.Count
for ($i = 0; $i -lt $sizes.Count; $i++)
{
    $px = $sizes[$i] % 256   # 0 means 256
    $w.Write([byte] $px); $w.Write([byte] $px); $w.Write([byte] 0); $w.Write([byte] 0)
    $w.Write([UInt16] 1); $w.Write([UInt16] 32)
    $w.Write([UInt32] $images[$i].Length); $w.Write([UInt32] $offset)
    $offset += $images[$i].Length
}
foreach ($bytes in $images) { $w.Write([byte[]] $bytes) }
$w.Flush()
[System.IO.File]::WriteAllBytes((Join-Path $PSScriptRoot 'Polaris.ico'), $file.ToArray())

if ($Preview -ne '')
{
    [System.IO.File]::WriteAllBytes($Preview, (Get-PngBytes 256))
}

"Wrote Resources\Polaris.ico ($($sizes -join ', ') px)"
