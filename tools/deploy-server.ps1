# Build and install noggit-server on a Linux VPS from this checkout.
#
#   powershell -ExecutionPolicy Bypass -File tools\deploy-server.ps1 [-Server 50.6.22.242] [-User root]
#
# Uploads ONLY the server's sources (src/noggit-server + src/noggit/collab/CollabProtocol.*), builds
# them on the VPS with the build number of the last editor build, installs the binary to
# /usr/local/bin and restarts the noggit-server systemd service (map stores and ServerConfig in
# /var/lib/noggit-server are kept). ssh asks for the password itself: once for upload + build,
# once for install + restart (plus sudo's password when -User is not root).
# The VPS needs: build-essential cmake qtbase5-dev (or qt6-base-dev).
param(
  [string]$Server = "50.6.22.242",
  [string]$User = "root"
)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

# build_number.txt holds the NEXT number; the last numbered build is one less.
$build = [int](Get-Content build_number.txt -Raw).Trim() - 1
$target = "$User@$Server"
$dir = "noggit-server-src"
Write-Host "Deploying noggit-server build $build to $target" -ForegroundColor Cyan

$stage = Join-Path $env:TEMP "noggit-server-deploy"
Remove-Item -Recurse -Force $stage -ErrorAction SilentlyContinue
New-Item -ItemType Directory $stage | Out-Null

$build_sh = @"
set -e
cd ~/$dir
cmake -S src/noggit-server -B build-server -DCMAKE_BUILD_TYPE=Release -DNOGGIT_SERVER_BUILD_NUMBER=$build > /dev/null
cmake --build build-server -j"`$(nproc)" 2>&1 | grep -E ' error |error:|Built target' || true
test -x build-server/noggit-server
echo "built noggit-server $build"
"@
$install_sh = @"
set -e
S=""; [ "`$(id -u)" = 0 ] || S=sudo
`$S install -m 755 ~/$dir/build-server/noggit-server /usr/local/bin/noggit-server
if systemctl cat noggit-server > /dev/null 2>&1; then
  `$S systemctl restart noggit-server
  sleep 2
  echo "service: `$(systemctl is-active noggit-server)"
  `$S journalctl -u noggit-server -n 12 --no-pager
else
  echo "No noggit-server systemd service: binary installed to /usr/local/bin/noggit-server."
  echo "Run ~/$dir/src/noggit-server/deploy/setup.sh once to set the service up."
fi
"@
# Unix line endings, no BOM
[IO.File]::WriteAllText((Join-Path $stage "build.sh"), ($build_sh -replace "`r", ""))
[IO.File]::WriteAllText((Join-Path $stage "install.sh"), ($install_sh -replace "`r", ""))

# Windows PowerShell 5.1 corrupts binary pipes between native programs: let cmd pipe tar into ssh.
$tar = "tar -czf - --exclude=*.bat src/noggit-server src/noggit/collab/CollabProtocol.cpp src/noggit/collab/CollabProtocol.hpp -C `"$stage`" build.sh install.sh"
$remote = "rm -rf ~/$dir && mkdir -p ~/$dir && tar -xzf - -C ~/$dir && bash ~/$dir/build.sh"
cmd /c "$tar | ssh $target `"$remote`""
if ($LASTEXITCODE -ne 0) { throw "Upload / build on the VPS failed (exit $LASTEXITCODE)" }

ssh -t $target "bash ~/$dir/install.sh"
if ($LASTEXITCODE -ne 0) { throw "Install / restart on the VPS failed (exit $LASTEXITCODE)" }
Write-Host "Done: noggit-server build $build installed on $Server" -ForegroundColor Green
