@echo off
echo APPS P1 D3D11 TRACE SUMMARY (streamed, GravityMark d3d11 run of 02:35, refusals-only trace 61 MB): line names, samples
powershell -NoProfile -Command "$h=@{}; $s=@{}; foreach($l in [IO.File]::ReadLines('C:\NWOAS\apps\big\h5-d3d11-umd.log')){ $i=$l.IndexOf(' '); if($i -lt 1){continue}; $j=$l.IndexOf(' ',$i+1); $k=$l.Substring(0,$j); $h[$k]++; if($h[$k] -in 1,2000,200000){ $s[$k+'#'+$h[$k]]=($l -replace ' pid=\d+ tid=\d+ session=1','') } }; $h.GetEnumerator() | sort Value -desc | select -First 28 | %%{ 'N '+$_.Value+' '+$_.Key }; $s.GetEnumerator() | sort Name | select -First 50 | %%{ ('S '+$_.Name+' :: '+$_.Value+(' '*10)).Substring(0,[Math]::Min(250,$_.Name.Length+$_.Value.Length+7)) }"
echo APPS P1 DONE
