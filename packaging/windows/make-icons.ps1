# Generates PNG and ICO icons for packaging from the brand mark.
# Usage: pwsh -File packaging/windows/make-icons.ps1 [-OutputDir ..\assets]
param(
    [string]$OutputDir = (Join-Path $PSScriptRoot "..\assets")
)

Add-Type -AssemblyName System.Drawing

$ErrorActionPreference = "Stop"
New-Item -ItemType Directory -Force -Path $OutputDir | Out-Null

$bg = [System.Drawing.ColorTranslator]::FromHtml("#5B5BD6")
$fg = [System.Drawing.Color]::White

function New-IconBitmap {
    param([int]$Size)

    $bmp = New-Object System.Drawing.Bitmap($Size, $Size, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $g.Clear([System.Drawing.Color]::Transparent)

    $scale = $Size / 256.0
    $radius = 48.0 * $scale
    $stroke = [Math]::Max(1.0, 20.0 * $scale)

    # Rounded background
    $path = New-Object System.Drawing.Drawing2D.GraphicsPath
    $d = $radius * 2.0
    $path.AddArc(0, 0, $d, $d, 180, 90)
    $path.AddArc($Size - $d, 0, $d, $d, 270, 90)
    $path.AddArc($Size - $d, $Size - $d, $d, $d, 0, 90)
    $path.AddArc(0, $Size - $d, $d, $d, 90, 90)
    $path.CloseFigure()
    $brush = New-Object System.Drawing.SolidBrush($bg)
    $g.FillPath($brush, $path)

    $pen = New-Object System.Drawing.Pen($fg, $stroke)
    $pen.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
    $pen.EndCap = [System.Drawing.Drawing2D.LineCap]::Round
    $pen.LineJoin = [System.Drawing.Drawing2D.LineJoin]::Round

    # Vertical stem
    $x = 128.0 * $scale
    $g.DrawLine($pen, $x, 56 * $scale, $x, 152 * $scale)
    # Arrow head
    $g.DrawLine($pen, 88 * $scale, 116 * $scale, $x, 152 * $scale)
    $g.DrawLine($pen, 168 * $scale, 116 * $scale, $x, 152 * $scale)
    # Tray bar
    $g.DrawLine($pen, 64 * $scale, 176 * $scale, 192 * $scale, 176 * $scale)

    $g.Dispose()
    return $bmp
}

$sizes = @(16, 24, 32, 48, 64, 128, 256)
foreach ($s in $sizes) {
    $b = New-IconBitmap -Size $s
    $out = Join-Path $OutputDir "icon-$s.png"
    $b.Save($out, [System.Drawing.Imaging.ImageFormat]::Png)
    $b.Dispose()
    Write-Host "wrote $out"
}

# Build a multi-size ICO (PNG-compressed entries, supported on Vista+).
$ms = New-Object System.IO.MemoryStream
$bw = New-Object System.IO.BinaryWriter($ms)
$bw.Write([UInt16]0)          # reserved
$bw.Write([UInt16]1)          # type: icon
$bw.Write([UInt16]$sizes.Count)

$offset = 6 + 16 * $sizes.Count
foreach ($s in $sizes) {
    $b = New-IconBitmap -Size $s
    $tmp = New-Object System.IO.MemoryStream
    $b.Save($tmp, [System.Drawing.Imaging.ImageFormat]::Png)
    $bytes = $tmp.ToArray()
    $b.Dispose(); $tmp.Dispose()

    $width = if ($s -ge 256) { 0 } else { $s }
    $height = $width
    $bw.Write([byte]$width)
    $bw.Write([byte]$height)
    $bw.Write([byte]0)   # palette
    $bw.Write([byte]0)   # reserved
    $bw.Write([UInt16]1) # color planes
    $bw.Write([UInt16]32)# bits per pixel
    $bw.Write([UInt32]$bytes.Length)
    $bw.Write([UInt32]$offset)
    $offset += $bytes.Length
}
foreach ($s in $sizes) {
    $b = New-IconBitmap -Size $s
    $tmp = New-Object System.IO.MemoryStream
    $b.Save($tmp, [System.Drawing.Imaging.ImageFormat]::Png)
    $bytes = $tmp.ToArray()
    $bw.Write($bytes)
    $b.Dispose(); $tmp.Dispose()
}
$ico = Join-Path $OutputDir "icon.ico"
[System.IO.File]::WriteAllBytes($ico, $ms.ToArray())
$bw.Dispose(); $ms.Dispose()
Write-Host "wrote $ico"
