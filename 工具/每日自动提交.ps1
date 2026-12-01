$ErrorActionPreference='Continue'
$env:HTTPS_PROXY='http://127.0.0.1:7897'
$env:HTTP_PROXY='http://127.0.0.1:7897'
$repo = Split-Path $PSScriptRoot -Parent
$log  = "$env:TEMP\auto_commit.log"
function Log($m){ "$(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')  $m" | Out-File $log -Append -Encoding utf8 }
Set-Location $repo
Log '--- start ---'
git add -A 2>&1 | ForEach-Object { Log $_ }
if (-not (git status --porcelain)) { Log 'no changes, skip'; exit 0 }
git commit -m "chore: daily auto commit $(Get-Date -Format 'yyyy-MM-dd HH:mm')" 2>&1 | ForEach-Object { Log $_ }
git push origin main 2>&1 | ForEach-Object { Log $_ }
if ($LASTEXITCODE -eq 0) { Log 'push ok' } else { Log "push FAILED exit=$LASTEXITCODE" }