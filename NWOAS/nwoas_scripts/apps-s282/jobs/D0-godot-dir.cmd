@echo off
if not exist C:\NWOAS\apps\godot\proj md C:\NWOAS\apps\godot\proj
icacls C:\NWOAS\apps\godot /grant *S-1-5-32-545:(OI)(CI)M /T >nul
echo D0 ok
