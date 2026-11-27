@echo off
echo APPS U1 USB-C state: controllers, devices on them, recent PnP events
powershell -NoProfile -Command "Get-PnpDevice -Class USB -PresentOnly | sort InstanceId | %%{ 'USB '+$_.Status+' | '+$_.FriendlyName+' | '+$_.InstanceId }; Get-PnpDevice -PresentOnly | ?{ $_.Class -in 'Monitor','HIDClass','Image','Media' -and $_.InstanceId -match 'USB' } | %%{ 'DEV '+$_.Class+' | '+$_.Status+' | '+$_.FriendlyName+' | '+$_.InstanceId }; Get-PnpDevice | ?{ $_.InstanceId -match 'PNP0D15|PNP0D10|XHC' } | %%{ 'XHC '+$_.Status+' | '+$_.Problem+' | '+$_.FriendlyName+' | '+$_.InstanceId }"
powershell -NoProfile -Command "Get-WinEvent -LogName 'Microsoft-Windows-Kernel-PnP/Configuration' -MaxEvents 12 -EA 0 | %%{ 'EV '+$_.TimeCreated.ToString('HH:mm:ss')+' '+$_.Id+' '+($_.Message -replace '\s+',' ').Substring(0,[Math]::Min(150,($_.Message -replace '\s+',' ').Length)) }"
echo APPS U1 DONE
