@echo off
echo APPS H6 read gm d3d11 tail
powershell -NoProfile -Command "Get-Content C:\NWOAS\apps\h5-d3d11-out.txt | select -Last 22"
echo APPS H6 DONE
