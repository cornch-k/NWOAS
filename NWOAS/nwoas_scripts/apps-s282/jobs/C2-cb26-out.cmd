@echo off
echo APPS C2 read: Cinebench output of C1 (first 12, last 25 lines), refusal lines of the UMD trace
powershell -NoProfile -Command "$o=Get-Content C:\NWOAS\apps\c1-out.txt; $o | select -First 12 | %%{ 'H '+$_ }; $o | select -Last 25 | %%{ 'T '+$_ }; $l=Get-Content C:\NWOAS\apps\c1-umd.log; $l | ?{ $_ -match '^reject|set-error|removed' } | select -First 12 | %%{ 'R '+($_ -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+','') }; 'first '+($l[0] -split ' ')[5]+' last '+($l[-1] -split ' ')[5]"
echo APPS C2 DONE
