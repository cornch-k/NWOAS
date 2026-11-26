@echo off
echo APPS montage of the eight shadow stills
powershell -NoProfile -Command "Add-Type -AssemblyName System.Drawing; $n=@('sun','point','spot','area'); $b=New-Object Drawing.Bitmap 2560,720; $g=[Drawing.Graphics]::FromImage($b); for($i=0;$i -lt 4;$i++){ foreach($e in 0,1){ $f='C:\NWOAS\apps\bl3\'+$n[$i]+@('-eevee','-cycles')[$e]+'.png'; if(Test-Path $f){ $im=[Drawing.Image]::FromFile($f); $g.DrawImage($im,$i*640,$e*360,640,360); $im.Dispose() } } }; $b.Save('C:\NWOAS\apps\bl3\montage.png'); 'montage ok'"
echo APPS DONE
