$frames=0..159 | ForEach-Object {"build/frames/frame{0:D3}.ppm" -f $_}
magick -limit thread 3 -delay 5 -loop 0 @frames +dither -colors 96 -fuzz 3% -layers OptimizeTransparency docs/images/demo.gif
if ($LASTEXITCODE) {throw 'GIF encoding failed'}
magick $frames[37] -scale 300% docs/images/scene.png
if ($LASTEXITCODE) {throw 'PNG encoding failed'}
