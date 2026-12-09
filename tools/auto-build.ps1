# Auto-build with a sequential build number (tools/auto-build.ps1).
# Runs as a Claude Code Stop hook (and from the Cursor stop hook), i.e. after every agent iteration.
#
#   build_number.txt  number the NEXT build gets (started at 4000); advanced only on success
#   build/build_number_output/noggit_build_number.h   rewritten before each build
#   build/.auto_build_stamp   time of the last successful build, used to skip when nothing changed
#
# Exit 0 = done / skipped. Exit 2 = build failed; stderr goes back to Claude so it can fix the errors.

$ErrorActionPreference = "Continue"

# Hook input (JSON on stdin). stop_hook_active = Claude is already continuing because of this hook.
$stopHookActive = $false
try {
  if ([Console]::IsInputRedirected) {
    $raw = [Console]::In.ReadToEnd()
    if ($raw) { $stopHookActive = [bool](($raw | ConvertFrom-Json).stop_hook_active) }
  }
} catch { }

$repoRoot   = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$buildDir   = Join-Path $repoRoot "build"
$numberFile = Join-Path $repoRoot "build_number.txt"
$stampFile  = Join-Path $buildDir ".auto_build_stamp"
$headerDir  = Join-Path $buildDir "build_number_output"
$headerFile = Join-Path $headerDir "noggit_build_number.h"

if (-not (Test-Path $buildDir)) {
  Write-Output "Auto-build: skipped (no build/ directory; run 'cmake -S . -B build' first)."
  exit 0
}

# Skip when no source/resource/cmake file changed since the last successful build.
$lastBuild = [DateTime]::MinValue
if (Test-Path $stampFile) {
  try { $lastBuild = [DateTime]::Parse((Get-Content $stampFile -Raw).Trim(), $null, [Globalization.DateTimeStyles]::RoundtripKind) } catch { }
}
$watched = @("src", "resources", "cmake") | ForEach-Object { Join-Path $repoRoot $_ } | Where-Object { Test-Path $_ }
$changed = $false
if ((Get-Item (Join-Path $repoRoot "CMakeLists.txt")).LastWriteTimeUtc -gt $lastBuild) { $changed = $true }
if (-not $changed) {
  $newer = Get-ChildItem -Path $watched -Recurse -File -ErrorAction SilentlyContinue |
           Where-Object { $_.LastWriteTimeUtc -gt $lastBuild } | Select-Object -First 1
  if ($newer) { $changed = $true }
}
if (-not $changed) {
  Write-Output "Auto-build: no source changes since the last build, skipped."
  exit 0
}

# Next build number.
$buildNumber = 4000
if (Test-Path $numberFile) {
  $parsed = 0
  if ([int]::TryParse((Get-Content $numberFile -Raw).Trim(), [ref]$parsed) -and $parsed -gt 0) { $buildNumber = $parsed }
}

New-Item -ItemType Directory -Force -Path $headerDir | Out-Null
$header = "#pragma once`n#define NOGGIT_BUILD_NUMBER $buildNumber`n"
Set-Content -Path $headerFile -Value $header -NoNewline -Encoding ASCII

$startedUtc = [DateTime]::UtcNow
Write-Output "Auto-build: building $buildNumber (cmake --build build --target noggit --config Release)"
Push-Location $repoRoot
try {
  $output = & cmake --build build --target noggit --config Release 2>&1 | ForEach-Object { "$_" }
  $exitCode = $LASTEXITCODE
} finally {
  Pop-Location
}

if ($exitCode -eq 0) {
  Set-Content -Path $numberFile -Value ($buildNumber + 1) -Encoding ASCII
  Set-Content -Path $stampFile -Value $startedUtc.ToString("o") -Encoding ASCII
  Write-Output "Auto-build: Build $buildNumber succeeded."
  exit 0
}

# Keep only real compiler/linker diagnostics, shortened (repo-relative paths, no "[...vcxproj]" suffix)
# and de-duplicated: MSBuild repeats each error in its summary, and long lists cost the agent tokens.
$rootPrefix = [regex]::Escape($repoRoot.TrimEnd('\') + '\')
$errors = $output |
  Where-Object { $_ -match '(fatal )?error [A-Z]+\d+|: error:|LINK : fatal' } |
  ForEach-Object { ($_ -replace $rootPrefix, '' -replace '\s*\[[^\]]+\.vcxproj\]\s*$', '').Trim() } |
  Select-Object -Unique |
  Select-Object -First 25
if (-not $errors) { $errors = $output | Select-Object -Last 30 }
[Console]::Error.WriteLine("Auto-build: Build $buildNumber FAILED (exit $exitCode). The number was not used. Errors:")
$errors | ForEach-Object { [Console]::Error.WriteLine($_) }

if ($stopHookActive) {
  # Already retried once after a failed build; stop here instead of looping.
  exit 0
}
[Console]::Error.WriteLine("Fix these compile/link errors; the build will run again when you finish.")
exit 2
