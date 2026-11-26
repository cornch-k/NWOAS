@echo off
echo APPS A2 LIST (read-only): C:\NWT and C:\S231RC contents, hibernate state
powershell -NoProfile -Command "gci C:\NWT,C:\S231RC -Recurse -Force -File -EA 0 | sort Length -desc | select -first 40 | %%{ '{0,12:N0} {1:yyyy-MM-dd} {2}' -f $_.Length,$_.LastWriteTime,$_.FullName }; 'COUNT NWT ' + (gci C:\NWT -Recurse -File -Force -EA 0).Count; 'COUNT S231RC ' + (gci C:\S231RC -Recurse -File -Force -EA 0).Count"
powercfg /a
echo APPS A2 DONE
