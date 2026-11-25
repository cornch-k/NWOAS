@echo off
rem 1-2 T6 (read only): event 41 BugcheckCode values and a parse check of C:\NWOAS\s264\D28-boot.ps1
echo 1-2 T6 CHECK
powershell -NoProfile -NonInteractive -Command "$e=@(Get-WinEvent -FilterHashtable @{LogName='System';Id=41;StartTime=(Get-Date).AddDays(-10)} -ErrorAction SilentlyContinue); foreach($x in $e){ 'T6 EV41 '+$x.TimeCreated.ToString('s')+' BugcheckCode='+$x.Properties[0].Value+' P1='+$x.Properties[1].Value }; $w=@(Get-WinEvent -FilterHashtable @{LogName='System';Id=1001;StartTime=(Get-Date).AddDays(-10)} -ErrorAction SilentlyContinue); foreach($x in $w){ 'T6 EV1001 '+$x.TimeCreated.ToString('s')+' '+$x.ProviderName }; $f='C:\NWOAS\s264\D28-boot.ps1'; if(Test-Path $f){ $er=$null; $tk=$null; [void][System.Management.Automation.Language.Parser]::ParseFile($f,[ref]$tk,[ref]$er); 'T6 PARSE errors='+$er.Count; foreach($x in $er){ 'T6 PERR '+$x.Message } } else { 'T6 no script' }"
echo 1-2 T6 DONE
exit /b 0
