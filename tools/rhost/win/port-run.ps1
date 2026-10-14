# Run the PORT (diorama-debug.exe) on the desktop for N Presents: a separate game dir with
# UserProfileHere=1 (never the user's %APPDATA% profile), the rhost ini template, release\ as a
# junction to the staged pristine copy. Prints the exit code + the port's DIORAMA_LOG output.
param([int]$Frames = 300)
$ErrorActionPreference = 'Continue'
$g = 'C:\de-rhost\portgame'
New-Item -ItemType Directory -Force $g | Out-Null
if (!(Test-Path "$g\release")) { cmd /c mklink /J "$g\release" "C:\de-rhost\game\dx9\release" | Out-Null }
Set-Content -Path "$g\common.ini" -Value "BaseDir=`"`"`r`nUserProfileHere=1"
$u = "$g\user\$env:USERNAME"
New-Item -ItemType Directory -Force $u | Out-Null
Copy-Item 'C:\de-rhost\bin\ys6_win.ini' "$u\ys6_win.ini" -Force
Copy-Item 'C:\de-rhost\bin\diorama-debug.exe' "$g\" -Force
$env:DIORAMA_FRAMES = "$Frames"; $env:DIORAMA_LOG = '1'
$p = Start-Process -FilePath "$g\diorama-debug.exe" -WorkingDirectory $g -PassThru -Wait -RedirectStandardError "$g\stderr.txt" -RedirectStandardOutput "$g\stdout.txt"
"exit=$($p.ExitCode)"
Get-Content "$g\stderr.txt"
