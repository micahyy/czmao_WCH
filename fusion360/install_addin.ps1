# Fusion 装好并首次启动后运行此脚本，把 DC22Case 插件装进 Scripts 目录
#   powershell -NoProfile -ExecutionPolicy Bypass -File install_addin.ps1
$src = $PSScriptRoot
$cands = @(
  (Join-Path $env:APPDATA 'Autodesk\Autodesk Fusion 360\API\Scripts'),
  (Join-Path $env:APPDATA 'Autodesk\Fusion 360\API\Scripts'),
  (Join-Path $env:LOCALAPPDATA 'Autodesk\webdeploy\production\API\Scripts')
)
$dstRoot = $cands | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $dstRoot) {
  $dstRoot = $cands[0]
  New-Item -ItemType Directory -Force -Path $dstRoot | Out-Null
}
$dst = Join-Path $dstRoot 'DC22Case'
New-Item -ItemType Directory -Force -Path $dst | Out-Null
Copy-Item (Join-Path $src 'DC22Case.py')     -Destination $dst -Force
Copy-Item (Join-Path $src 'board_data.json') -Destination $dst -Force
Write-Host "INSTALLED: $dst"
Write-Host 'Fusion -> Utilities -> Scripts and Add-Ins -> Scripts -> DC22Case -> Run'
