# Builds the native Windows installer: dist\yuukii-<version>-setup-win64.exe
$ErrorActionPreference = "Stop"

$Root = Resolve-Path (Join-Path $PSScriptRoot "..\..")
$PkgText = Get-Content -Raw (Join-Path $Root "package.blood")
if ($PkgText -match 'version:\s*"([^"]+)"') {
  $Version = $Matches[1]
} else {
  $Version = "0.1.0"
}

$ExePath = Join-Path $Root "dist\yuukii\yuukii.exe"
if (-not (Test-Path -LiteralPath $ExePath)) {
  throw "Missing $ExePath. Run 'python release.py' first."
}

$IsccCandidates = @(
  (Get-Command iscc -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Source),
  "C:\Program Files (x86)\Inno Setup 6\ISCC.exe",
  "C:\Program Files\Inno Setup 6\ISCC.exe",
  "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe"
) | Where-Object { $_ -and (Test-Path -LiteralPath $_) }

$Iscc = $IsccCandidates | Select-Object -First 1
if (-not $Iscc) {
  throw "Inno Setup 6 (ISCC.exe) not found. Install with: winget install JRSoftware.InnoSetup"
}

$IssPath = Join-Path $PSScriptRoot "yuukii.iss"
Write-Output "Building yuukii $Version Windows installer with $Iscc..."
& $Iscc "/DAppVersion=$Version" $IssPath
if ($LASTEXITCODE -ne 0) {
  throw "ISCC failed with exit code $LASTEXITCODE"
}

$OutExe = Join-Path $Root "dist\yuukii-$Version-setup-win64.exe"
if (Test-Path -LiteralPath $OutExe) {
  $Item = Get-Item -LiteralPath $OutExe
  Write-Output ("OK: {0} ({1:N0} bytes)" -f $Item.FullName, $Item.Length)
} else {
  throw "Expected installer not found at $OutExe"
}
