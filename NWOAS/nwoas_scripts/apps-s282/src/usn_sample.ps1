# usn_sample.ps1: after 25 idle seconds, list which files changed on C: during 6 seconds (NTFS change journal, csv), grouped by name.
Start-Sleep 25
$q = (fsutil usn queryjournal C:) -join ' '
$all = [regex]::Matches($q, '0x[0-9a-fA-F]+')
$next = $all[2].Value            # journal id, first usn, NEXT usn
Start-Sleep 6
$r = fsutil usn readjournal C: startusn=$next csv
$h = @{}; $rs = @{}; $n = 0
foreach ($l in $r) { $c = $l -split ','; if ($c.Count -lt 5 -or $c[0] -notmatch '^\d') { continue }; $n++; $h[$c[1]]++; $rs[$c[3]]++ }
$o = @('NEXT ' + $next + ' lines=' + @($r).Count + ' records=' + $n)
$o += ($h.GetEnumerator() | sort Value -desc | select -First 18 | % { 'F ' + $_.Value + ' ' + $_.Name })
$o += ($rs.GetEnumerator() | sort Value -desc | select -First 6 | % { 'R ' + $_.Value + ' reason=' + $_.Name })
$o += ($r | select -First 6 | % { 'L ' + $_ })
$o | Out-File C:\NWOAS\apps\usn-out2.txt -Encoding ascii
