@echo off
echo APPS H2 GRAVITYMARK FIND: download links on gravitymark.tellusim.com
powershell -NoProfile -Command "try{ $h=(Invoke-WebRequest -UseBasicParsing -TimeoutSec 40 'https://gravitymark.tellusim.com/').Content; [regex]::Matches($h,'https?://[^\x22\x27 >]+\.(msi|zip|exe|run|dmg|apk)') | %%{ $_.Value } | sort -Unique | %%{ 'H2 '+$_ }; [regex]::Matches($h,'href=\x22([^\x22]*(arm|win|Win)[^\x22]*)\x22') | %%{ 'H2 href '+$_.Groups[1].Value } | select -First 12 } catch { 'H2 ERR '+$_.Exception.Message }"
echo APPS H2 DONE
