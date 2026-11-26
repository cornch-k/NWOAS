@echo off
echo APPS B1 BLENDER FIND: official download listing (arm64 zips)
powershell -NoProfile -Command "foreach($v in '4.5','5.0'){ try{ $h=(Invoke-WebRequest -UseBasicParsing -TimeoutSec 40 ('https://download.blender.org/release/Blender'+$v+'/')).Content; [regex]::Matches($h,'blender-[0-9.]+-windows-arm64\.zip') | %%{ $_.Value } | sort -Unique | select -Last 3 | %%{ 'B1 '+$v+' '+$_ } } catch { 'B1 '+$v+' ERR '+$_.Exception.Message } }"
echo APPS B1 DONE
