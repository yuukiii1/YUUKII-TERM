# Builds the bespoke frameless native Win32 installer: dist\yuukii-<version>-installer-win64.exe
$ErrorActionPreference = "Stop"

$Root = Resolve-Path (Join-Path $PSScriptRoot "..\..")
$AgentText = Get-Content -Raw (Join-Path $Root "agent.blood")
$PkgText = Get-Content -Raw (Join-Path $Root "package.blood")
if ($AgentText -match 'APP_VERSION:\s*str\s*=\s*"([^"]+)"') { $Version = $Matches[1] } elseif ($PkgText -match 'version:\s*"([^"]+)"') { $Version = $Matches[1] } else { $Version = "0.1.0" }

$ExePath = Join-Path $Root "dist\yuukii\yuukii.exe"
if (-not (Test-Path -LiteralPath $ExePath)) {
  throw "Missing $ExePath. Run 'python release.py' first."
}

$VcVars = Get-ChildItem "C:\Program Files*\Microsoft Visual Studio" -Recurse -Filter "vcvars64.bat" -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty FullName
if (-not $VcVars) {
  throw "Visual Studio vcvars64.bat not found."
}

$OutExe = Join-Path $Root "dist\yuukii-$Version-installer-win64.exe"
$Work = $PSScriptRoot

$cmd = "`"$VcVars`" && rc /nologo /fo `"$Work\setup.res`" `"$Work\setup.rc`" && cl /nologo /utf-8 /O2 /MT /W3 /Fe:`"$OutExe`" `"$Work\setup.c`" `"$Work\setup.res`" /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib ole32.lib advapi32.lib uuid.lib"
cmd.exe /c $cmd
if ($LASTEXITCODE -ne 0) {
  throw "Build failed with exit code $LASTEXITCODE"
}

$Item = Get-Item -LiteralPath $OutExe
Write-Output ("OK: {0} ({1:N0} bytes)" -f $Item.FullName, $Item.Length)
