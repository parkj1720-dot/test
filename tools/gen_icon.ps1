# tools/gen_icon.ps1
#
# Generates src/app.ico from System.Drawing primitives so that no binary
# blob needs to live in the repo. Matches the visual identity of the
# original Python skeleton: blue filled circle with a white inner dot.
#
# Usage:
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools/gen_icon.ps1 -Out src/app.ico

[CmdletBinding()]
param(
    [string]$Out = "src/app.ico"
)

Add-Type -AssemblyName System.Drawing

function New-RoundIcon {
    param(
        [int]$Size,
        [System.Drawing.Color]$Background,
        [System.Drawing.Color]$Foreground
    )

    $bmp = New-Object System.Drawing.Bitmap $Size, $Size
    $g   = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode    = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic

    $bgBrush = New-Object System.Drawing.SolidBrush $Background
    $fgBrush = New-Object System.Drawing.SolidBrush $Foreground

    $g.FillEllipse($bgBrush, 1, 1, $Size - 2, $Size - 2)
    $inner = [int]($Size * 0.4)
    $off   = [int](($Size - $inner) / 2)
    $g.FillEllipse($fgBrush, $off, $off, $inner, $inner)

    $bgBrush.Dispose()
    $fgBrush.Dispose()
    $g.Dispose()
    return $bmp
}

$OutDir = Split-Path -Parent $Out
if ($OutDir -and -not (Test-Path $OutDir)) {
    New-Item -ItemType Directory -Path $OutDir | Out-Null
}

$blue  = [System.Drawing.Color]::FromArgb(255, 30, 144, 255)
$white = [System.Drawing.Color]::FromArgb(255, 255, 255, 255)

# 256px PNG-embedded entry gives Windows crisp scaling on HiDPI; supplement
# with a couple of native-size bitmaps for older shells.
$sizes = @(16, 32, 48, 64, 256)
$bitmaps = @()
foreach ($s in $sizes) {
    $bitmaps += ,(New-RoundIcon -Size $s -Background $blue -Foreground $white)
}

# Build an ICO container manually. Structure:
#   ICONDIR (6 bytes)       : reserved=0, type=1, count=N
#   ICONDIRENTRY * N (16 B) : width, height, colorcount, reserved,
#                             planes, bitcount, bytesInRes, imageOffset
#   Image payloads          : for 256px we store PNG; others store BMP (DIB).
$ms  = New-Object System.IO.MemoryStream
$bw  = New-Object System.IO.BinaryWriter $ms

$bw.Write([UInt16]0)            # reserved
$bw.Write([UInt16]1)            # type = icon
$bw.Write([UInt16]$bitmaps.Count)

# Pre-encode payloads so we know sizes/offsets.
$payloads = @()
foreach ($bmp in $bitmaps) {
    $p = New-Object System.IO.MemoryStream
    if ($bmp.Width -ge 256) {
        $bmp.Save($p, [System.Drawing.Imaging.ImageFormat]::Png)
    } else {
        # BMP (DIB) without the 14-byte file header, with doubled height to
        # carry the AND mask. Simpler path: save as PNG too — Vista+ accepts
        # PNG payloads for any size. Keeping PNG for all to minimise code.
        $bmp.Save($p, [System.Drawing.Imaging.ImageFormat]::Png)
    }
    $payloads += ,$p
}

$offset = 6 + (16 * $bitmaps.Count)
for ($i = 0; $i -lt $bitmaps.Count; $i++) {
    $bmp = $bitmaps[$i]
    $len = [int]$payloads[$i].Length

    $w = if ($bmp.Width  -ge 256) { 0 } else { [byte]$bmp.Width }
    $h = if ($bmp.Height -ge 256) { 0 } else { [byte]$bmp.Height }

    $bw.Write([byte]$w)         # width  (0 = 256)
    $bw.Write([byte]$h)         # height (0 = 256)
    $bw.Write([byte]0)          # color count
    $bw.Write([byte]0)          # reserved
    $bw.Write([UInt16]1)        # color planes
    $bw.Write([UInt16]32)       # bits per pixel
    $bw.Write([UInt32]$len)     # bytes in resource
    $bw.Write([UInt32]$offset)  # offset to image data

    $offset += $len
}

foreach ($p in $payloads) {
    $bw.Write($p.ToArray())
    $p.Dispose()
}
foreach ($bmp in $bitmaps) { $bmp.Dispose() }

[System.IO.File]::WriteAllBytes($Out, $ms.ToArray())
$ms.Dispose()
$bw.Dispose()

Write-Host "Wrote $Out ($($ms.Length) bytes, $($bitmaps.Count) frames)"
