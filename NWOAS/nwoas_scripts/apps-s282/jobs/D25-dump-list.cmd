@echo off
echo APPS D25 dump file lists and zips of the small files
set P=C:\NWOAS\apps\p54
for %%D in (g12-dump g13a-dump g13b-dump) do powershell -NoProfile -Command "Get-ChildItem C:\NWOAS\apps\p54\%%D | sort Name | %%{ 'F %%D '+$_.Name+' '+$_.Length }"
del /q %P%\g13a-vs.zip %P%\g12-vs.zip %P%\g13b-vs.zip 2>nul
powershell -NoProfile -Command "foreach($d in 'g12','g13a','g13b'){ $f=Get-ChildItem ('C:\NWOAS\apps\p54\'+$d+'-dump') | ?{ $_.Name -match '-s0-|info' -and $_.Length -lt 700000 }; if($f){ Compress-Archive -Path $f.FullName -DestinationPath ('C:\NWOAS\apps\p54\'+$d+'-vs.zip'); 'ZIP '+$d+' '+(Get-Item ('C:\NWOAS\apps\p54\'+$d+'-vs.zip')).Length } }"
echo APPS D25 DONE
