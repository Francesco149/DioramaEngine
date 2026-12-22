# One-time: a pristine copy of the game for rhost (never the user's saves/config).
#   C:\de-rhost\game\<edition>\  ← the Steam install (exe, common.ini, release\; no saves, no
#   Steam/GOG DLLs — rhost whites those out anyway; no Material Collection)
#   -Edition dx9 = Ys VI, ysf = Felghana. The Steam folder is only read.
param([ValidateSet('dx9', 'ysf')][string]$Edition = 'dx9')
$ErrorActionPreference = 'Stop'
$name, $exe = @{ dx9 = @('Ys VI', 'ys6_win_dx9.exe'); ysf = @('Ys The Oath in Felghana', 'ysf_win_dx9.exe') }[$Edition]
$src = "C:\Program Files (x86)\Steam\steamapps\common\$name"
$dst = "C:\de-rhost\game\$Edition"
New-Item -ItemType Directory -Force $dst | Out-Null
foreach ($f in @($exe, 'common.ini')) {
    $d = Join-Path $dst $f
    if (!(Test-Path $d) -or (Get-Item $d).Length -ne (Get-Item (Join-Path $src $f)).Length) { Copy-Item (Join-Path $src $f) $d }
}
robocopy (Join-Path $src 'release') (Join-Path $dst 'release') /E /NFL /NDL /NJH /NJS /NP | Out-Null
if ($LASTEXITCODE -ge 8) { throw "robocopy failed ($LASTEXITCODE)" }
(Get-FileHash (Join-Path $dst $exe)).Hash
Get-ChildItem $dst | Select Name,Length | ft -AutoSize
exit 0
