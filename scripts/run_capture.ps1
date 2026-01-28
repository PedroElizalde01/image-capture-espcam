param(
  [Parameter(Mandatory = $true)]
  [string]$BaseUrl,

  [Parameter(Mandatory = $true)]
  [int]$NumImages,

  [int]$SettleMs = 450,
  [string]$OutDir = "frames",
  [double]$TimeoutS = 5.0,
  [int]$Retries = 3
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot
$hostDir = Join-Path $repoRoot "host"

Push-Location $hostDir
try {
  if (!(Test-Path ".\.venv\Scripts\Activate.ps1")) {
    python -m venv .venv
  }
  .\.venv\Scripts\Activate.ps1
  pip install -r requirements.txt

  python .\capture_sync.py `
    --base-url $BaseUrl `
    --num-images $NumImages `
    --settle-ms $SettleMs `
    --out-dir (Join-Path $repoRoot $OutDir) `
    --timeout-s $TimeoutS `
    --retries $Retries
}
finally {
  Pop-Location
}

