# One-time: a pristine copy of the game for rhost (never the user's saves/config).
#   C:\de-rhost\game\<edition>\  ← the Steam install (exe, common.ini, release\; no saves, no
#   Steam/GOG DLLs — rhost whites those out anyway; no Material Collection)
param([string]$Edition = 'dx9')
$ErrorActionPreference = 'Stop'
$src = 'C:\Program Files (x86)\Steam\steamapps\common\Ys VI'
$dst = "C:\de-rhost\game\$Edition"
New-Item -ItemType Directory -Force $dst | Out-Null
foreach ($f in @('ys6_win_dx9.exe', 'common.ini')) {
    $d = Join-Path $dst $f
    if (!(Test-Path $d) -or (Get-Item $d).Length -ne (Get-Item (Join-Path $src $f)).Length) { Copy-Item (Join-Path $src $f) $d }
}
robocopy (Join-Path $src 'release') (Join-Path $dst 'release') /E /NFL /NDL /NJH /NJS /NP | Out-Null
(Get-FileHash (Join-Path $dst 'ys6_win_dx9.exe')).Hash
Get-ChildItem $dst | Select Name,Length | ft -AutoSize
