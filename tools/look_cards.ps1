# The three pictures on the Definitive edition's Graphics page: the same place in the Original, HD and Remake look, taken from the player's
# own levels with the level viewer. Cuts them to the cards' shape and puts them in the game folder (never in git).
#   look_cards.ps1 -Game <folder> -Pictures <original.png>,<hd.png>,<remake.png>
param([Parameter(Mandatory)][string]$Game, [Parameter(Mandatory)][string[]]$Pictures)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$W = 652; $H = 408; $Round = 32                     # twice a card's size on a 1080p screen; round at the top, as the card is
$dir = Join-Path $Game 'bin_win32\textures\ui'
if ($Pictures.Count -ne 3 -or -not (Test-Path $dir)) { throw 'three pictures and a game folder are needed' }
for ($i = 0; $i -lt 3; $i++) {
    $src = [Drawing.Image]::FromFile($Pictures[$i])
    $bmp = New-Object Drawing.Bitmap $W, $H, ([Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [Drawing.Graphics]::FromImage($bmp)
    $g.InterpolationMode = 'HighQualityBicubic'; $g.SmoothingMode = 'AntiAlias'; $g.PixelOffsetMode = 'Half'
    $b = 1.55; $s = 1.05; $r = 0.213 * (1 - $s); $n = 0.715 * (1 - $s); $l = 0.072 * (1 - $s)      # the night is dark on a small picture: brighter
    $m = New-Object Drawing.Imaging.ColorMatrix
    $m.Matrix00 = $b * ($r + $s); $m.Matrix10 = $b * $n; $m.Matrix20 = $b * $l
    $m.Matrix01 = $b * $r; $m.Matrix11 = $b * ($n + $s); $m.Matrix21 = $b * $l
    $m.Matrix02 = $b * $r; $m.Matrix12 = $b * $n; $m.Matrix22 = $b * ($l + $s)
    $a = New-Object Drawing.Imaging.ImageAttributes
    $a.SetColorMatrix($m); $a.SetWrapMode('TileFlipXY')
    $cut = New-Object Drawing.Bitmap $W, $H, ([Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $c = [Drawing.Graphics]::FromImage($cut)
    $c.InterpolationMode = 'HighQualityBicubic'; $c.PixelOffsetMode = 'Half'
    $w0 = $src.Width / 1.5; $h0 = $w0 * $H / $W
    $c.DrawImage($src, (New-Object Drawing.Rectangle 0, 0, $W, $H), [single](($src.Width - $w0) * 0.62), [single]($src.Height - $h0), [single]$w0, [single]$h0, 'Pixel', $a)
    $c.Dispose()
    $path = New-Object Drawing.Drawing2D.GraphicsPath
    $path.AddArc(0, 0, 2 * $Round, 2 * $Round, 180, 90); $path.AddArc($W - 2 * $Round, 0, 2 * $Round, 2 * $Round, 270, 90)
    $path.AddLine($W, $H, 0, $H); $path.CloseFigure()
    $g.FillPath((New-Object Drawing.TextureBrush $cut), $path)
    $g.Dispose(); $src.Dispose()
    $d = $bmp.LockBits((New-Object Drawing.Rectangle 0, 0, $W, $H), 'ReadOnly', 'Format32bppArgb')
    $px = New-Object byte[] ($W * $H * 4)
    [Runtime.InteropServices.Marshal]::Copy($d.Scan0, $px, 0, $px.Length)
    $bmp.UnlockBits($d)
    # An uncompressed 32-bit DDS, blue first.
    $head = New-Object 'uint32[]' 32
    $head[0] = 0x20534444; $head[1] = 124; $head[2] = 0x100F; $head[3] = $H; $head[4] = $W; $head[5] = $W * 4
    $head[19] = 32; $head[20] = 0x41; $head[22] = 32; $head[23] = 0xFF0000; $head[24] = 0xFF00; $head[25] = 0xFF; $head[26] = [uint32]4278190080; $head[27] = 0x1000
    $out = New-Object byte[] (128 + $px.Length)
    [Buffer]::BlockCopy($head, 0, $out, 0, 128)
    [Buffer]::BlockCopy($px, 0, $out, 128, $px.Length)
    [IO.File]::WriteAllBytes((Join-Path $dir "look_$i.dds"), $out)
}
"three pictures in $dir"
