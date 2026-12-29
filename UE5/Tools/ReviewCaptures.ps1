# Display QA contact sheets from UE's screenshots. Does not modify captures.
param([string]$Kind="Roster")
$ErrorActionPreference="Stop"
Add-Type -AssemblyName System.Drawing
$project=Split-Path -Parent $PSScriptRoot
$directory=Join-Path $project 'Saved\Screenshots\WindowsEditor'
$names=Get-ChildItem -LiteralPath $directory -Filter "$Kind*.png" | Sort-Object Name
if(!$names){throw "No matching capture."}
$columns=6
$rows=6
$w=210
$h=185
for($page=0; $page*$columns*$rows -lt $names.Count; $page++) {
    $canvas=[Drawing.Bitmap]::new($columns*$w,$rows*($h+23))
    $graphics=[Drawing.Graphics]::FromImage($canvas)
    $graphics.Clear([Drawing.Color]::FromArgb(19,24,27))
    $graphics.InterpolationMode=[Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    for ($i=0; $i -lt $columns*$rows;$i++){
        $index=$page*$columns*$rows+$i
        if($index -ge $names.Count){break}
        $pic=[Drawing.Image]::FromFile($names[$index].FullName)
        $x=($i%$columns)*$w
        $y=[math]::Floor($i/$columns)*($h+23)
        $box=[Drawing.Rectangle]::new($x,$y,$w,$h)
        $source=[Drawing.Rectangle]::new(0,0,$pic.Width,$pic.Height)
        if($Kind -eq "Roster"){
            if($index -lt 33){$source=[Drawing.Rectangle]::new(358,150,470,434)}
            elseif($index -lt 73){$source=[Drawing.Rectangle]::new(351,132,450,433)}
            else{$source=[Drawing.Rectangle]::new(248,0,784,720)}
        }else{
            $box=[Drawing.Rectangle]::new($x,$y+25,$w,118)
        }
        $graphics.DrawImage($pic,$box,$source,[Drawing.GraphicsUnit]::Pixel)
        $graphics.DrawString($names[$index].BaseName,[Drawing.SystemFonts]::CaptionFont,[Drawing.Brushes]::White,$x,$y+$h)
        $pic.Dispose()
    }
    $canvas.Save((Join-Path $project "Verification\$Kind-$page.jpg"),[Drawing.Imaging.ImageFormat]::Jpeg)
    $graphics.Dispose()
    $canvas.Dispose()
}
