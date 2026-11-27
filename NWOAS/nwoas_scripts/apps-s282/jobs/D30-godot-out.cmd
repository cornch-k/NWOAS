@echo off
echo APPS D30 godot out
powershell -NoProfile -Command "Get-Content C:\NWOAS\apps\godot\d29-out.txt -TotalCount 40"
dir C:\NWOAS\apps\godot\proj
echo APPS D30 DONE
