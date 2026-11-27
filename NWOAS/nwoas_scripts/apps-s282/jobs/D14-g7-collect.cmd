@echo off
echo APPS D14 G7 collect: zip the tagged shader dumps, GPU-side lines around one colour-pass submit
set P=C:\NWOAS\apps\p54
del /q %P%\g7-shaders.zip 2>nul
powershell -NoProfile -Command "$f=Get-ChildItem C:\NWOAS\apps\p54\shaders | ?{ $_.Name -match '^pso-.*(eb0d061f|2c296d4b|0f61f582|38203963)|index.txt' -and $_.Name -notmatch 'pso-\d+-1[45]-' }; Compress-Archive -Path $f.FullName -DestinationPath C:\NWOAS\apps\p54\g7-shaders.zip; 'ZIP '+(Get-Item C:\NWOAS\apps\p54\g7-shaders.zip).Length"
echo ---- INDEX
type %P%\shaders\index.txt
echo ---- GPU LINES
powershell -NoProfile -Command "$q=New-Object 'Collections.Generic.Queue[string]'; $after=-1; $out=@(); foreach($l in [IO.File]::ReadLines('C:\NWOAS\apps\p54\g7-trace.log')){ if($after -lt 0){ $q.Enqueue($l); if($q.Count -gt 400){[void]$q.Dequeue()}; if($l -match 'measure-perf-reason' -and $l -match 'dmany ca lZ zy'){ $n++; if($n -eq 40){ $out+=$q.ToArray(); $after=400 } } } elseif($after -gt 0){ $out+=$l; $after-- } else { break } }; $out | ?{ $_ -match '^(measure-perf-reason|measure-umd-submit|measure-gpu-completion|measure-gpu-stages|measure-gpu-tvb|measure-render-tile-layout)' } | %%{ $_ -replace ' pid=\d+ tid=\d+ session=1',''  }"
echo APPS D14 DONE
