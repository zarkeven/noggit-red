<# :
@echo off
rem Noggit Live Session server setup. Double-click it in the Server folder (next to
rem noggit-server.exe). The rest of this file is PowerShell; this batch part only starts it.
setlocal
set "NOGGIT_SETUP_SELF=%~f0"
set "NOGGIT_SETUP_DIR=%~dp0"
title Noggit Live Session server setup
powershell -NoProfile -ExecutionPolicy Bypass -Command "Invoke-Expression ([IO.File]::ReadAllText($env:NOGGIT_SETUP_SELF))"
set "RC=%ERRORLEVEL%"
echo.
pause
exit /b %RC%
#>

$ErrorActionPreference = 'Stop'
$TaskName = 'Noggit Live Session Server'
$dir = $env:NOGGIT_SETUP_DIR.TrimEnd('\')
$exe = Join-Path $dir 'noggit-server.exe'
$cfgDir = Join-Path $dir 'ServerConfig'
$serverJson = Join-Path $cfgDir 'server.json'
$opsJson = Join-Path $cfgDir 'ops.json'
$serviceCmd = Join-Path $cfgDir 'service.cmd'
$utf8 = New-Object System.Text.UTF8Encoding($false)

function Write-Title($text) { Write-Host ''; Write-Host "== $text ==" -ForegroundColor Cyan }

function Ask-YesNo($question)
{
  while ($true)
  {
    $a = (Read-Host "$question (yes/no)").Trim().ToLower()
    if ($a -in 'y', 'yes') { return $true }
    if ($a -in 'n', 'no') { return $false }
    Write-Host '  Please answer yes or no.' -ForegroundColor Yellow
  }
}

function New-RandomHex($bytes)
{
  $b = New-Object byte[] $bytes
  [Security.Cryptography.RandomNumberGenerator]::Create().GetBytes($b)
  return (($b | ForEach-Object { $_.ToString('x2') }) -join '')
}

function New-Passkey
{
  # 20 characters, letters and digits without look-alikes (0/O, 1/l/I)
  $alphabet = 'abcdefghijkmnpqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ23456789'
  $b = New-Object byte[] 20
  [Security.Cryptography.RandomNumberGenerator]::Create().GetBytes($b)
  return (($b | ForEach-Object { $alphabet[$_ % $alphabet.Length] }) -join '')
}

# Must match the server: lower-case hex of sha256(UTF-8(salt + secret)).
function Get-SecretHash($salt, $secret)
{
  $sha = [Security.Cryptography.SHA256]::Create()
  $hash = $sha.ComputeHash([Text.Encoding]::UTF8.GetBytes($salt + $secret))
  return (($hash | ForEach-Object { $_.ToString('x2') }) -join '')
}

function Read-Secret($prompt)
{
  $s = Read-Host $prompt -AsSecureString
  $p = [Runtime.InteropServices.Marshal]::SecureStringToBSTR($s)
  try { return [Runtime.InteropServices.Marshal]::PtrToStringBSTR($p) }
  finally { [Runtime.InteropServices.Marshal]::ZeroFreeBSTR($p) }
}

function Test-Admin
{
  $id = [Security.Principal.WindowsIdentity]::GetCurrent()
  return (New-Object Security.Principal.WindowsPrincipal($id)).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}

# schtasks, elevated (one UAC prompt) when this window is not already an administrator.
function Invoke-Schtasks($arguments)
{
  if (Test-Admin)
  {
    $p = Start-Process schtasks.exe -ArgumentList $arguments -NoNewWindow -Wait -PassThru
  }
  else
  {
    Write-Host '  Windows will ask for administrator rights for this step.' -ForegroundColor Yellow
    try { $p = Start-Process schtasks.exe -ArgumentList $arguments -Verb RunAs -WindowStyle Hidden -Wait -PassThru }
    catch { Write-Host '  Administrator rights were not granted.' -ForegroundColor Yellow; return 1 }
  }
  return $p.ExitCode
}

Write-Host 'Noggit Live Session server setup' -ForegroundColor Green
Write-Host "Server folder: $dir"
if (-not (Test-Path -LiteralPath $exe))
{
  Write-Host "noggit-server.exe was not found in $dir. Run this file from the Server folder." -ForegroundColor Red
  exit 1
}
New-Item -ItemType Directory -Force -Path $cfgDir | Out-Null

$old = $null
if (Test-Path -LiteralPath $serverJson)
{
  try { $old = Get-Content -LiteralPath $serverJson -Raw | ConvertFrom-Json } catch { $old = $null }
}

# ------------------------------------------------------------------ port and password
Write-Title 'Port and password'
$defaultPort = 4810
if ($old -and $old.port) { $defaultPort = [int]$old.port }
while ($true)
{
  $answer = (Read-Host "TCP port editors connect to (Enter = $defaultPort)").Trim()
  if ($answer -eq '') { $port = $defaultPort; break }
  $n = 0
  if ([int]::TryParse($answer, [ref]$n) -and $n -ge 1 -and $n -le 65535) { $port = $n; break }
  Write-Host '  Enter a number from 1 to 65535.' -ForegroundColor Yellow
}

$passwordSalt = ''
$passwordHash = ''
$hadPassword = $old -and $old.password_sha256
while ($true)
{
  $hint = if ($hadPassword) { 'Enter = keep the current password' } else { 'Enter = no password (not recommended)' }
  $pw = Read-Secret "Server password ($hint)"
  if ($pw -eq '')
  {
    if ($hadPassword) { $passwordSalt = $old.password_salt; $passwordHash = $old.password_sha256 }
    else { Write-Host '  No password: anyone who can reach the port can join and edit.' -ForegroundColor Yellow }
    break
  }
  $again = Read-Secret 'Type the password again'
  if ($pw -ne $again) { Write-Host '  The passwords do not match. Try again.' -ForegroundColor Yellow; continue }
  $passwordSalt = New-RandomHex 16
  $passwordHash = Get-SecretHash $passwordSalt $pw
  break
}

# ------------------------------------------------------------------ 1. subdomain
Write-Title 'Domain'
$publicAddress = ''
if (Ask-YesNo 'Will it run under a subdomain (for example noggit.example.com)?')
{
  while ($true)
  {
    $publicAddress = (Read-Host 'Domain').Trim().TrimEnd('.').ToLower()
    $publicAddress = $publicAddress -replace '^[a-z]+://', '' -replace '[:/].*$', ''
    if ($publicAddress -match '^(?=.{1,253}$)([a-z0-9]([a-z0-9-]{0,61}[a-z0-9])?\.)+[a-z][a-z0-9-]{0,62}$') { break }
    Write-Host '  That is not a valid domain name. Example: noggit.example.com' -ForegroundColor Yellow
  }
  try
  {
    $ips = [Net.Dns]::GetHostAddresses($publicAddress) | ForEach-Object { $_.IPAddressToString }
    Write-Host "  $publicAddress points to: $($ips -join ', ')"
    Write-Host '  It should be this machine''s public IP (or your router''s, with the port forwarded).'
  }
  catch
  {
    Write-Host "  $publicAddress does not resolve yet. Add a DNS A record pointing to this machine's public IP." -ForegroundColor Yellow
  }
  Write-Host "  Editors will join with: ${publicAddress}:$port"
}

# ------------------------------------------------------------------ 2. operators
Write-Title 'Operators'
Write-Host 'Operators can kick, ban and force check-in anyone''s tiles. Each one gets a unique passkey,'
Write-Host 'which they type in Noggit''s Join dialog under "Host key / passkey" (with their name).'
$ops = New-Object System.Collections.ArrayList
$newKeys = @{}
$existing = @()
if (Test-Path -LiteralPath $opsJson)
{
  try { $existing = @(Get-Content -LiteralPath $opsJson -Raw | ConvertFrom-Json) } catch { $existing = @() }
}
if (Ask-YesNo 'Do you want to set up Operators?')
{
  if ($existing.Count -gt 0)
  {
    $names = $existing | ForEach-Object { if ($_ -is [string]) { $_ } else { $_.name } }
    Write-Host "  Current operators: $($names -join ', ')"
    if (Ask-YesNo '  Keep the current operators?')
    {
      foreach ($e in $existing)
      {
        if ($e -is [string]) { [void]$ops.Add([ordered]@{ name = $e }) }
        else
        {
          $entry = [ordered]@{ name = $e.name }
          if ($e.passkey_sha256) { $entry.salt = $e.salt; $entry.passkey_sha256 = $e.passkey_sha256 }
          [void]$ops.Add($entry)
        }
      }
    }
  }
  while ($true)
  {
    $name = (Read-Host 'Operator name, as they type it in Noggit (Enter = done)').Trim()
    if ($name -eq '') { break }
    if ($ops | Where-Object { $_.name -ieq $name })
    {
      Write-Host "  $name is already an operator." -ForegroundColor Yellow
      continue
    }
    while ($true)
    {
      $key = (Read-Host "Passkey for $name (Enter = generate one)").Trim()
      if ($key -eq '') { $key = New-Passkey }
      if ($key.Length -lt 8) { Write-Host '  Use at least 8 characters.' -ForegroundColor Yellow; continue }
      if ($key -match '\s') { Write-Host '  No spaces, please.' -ForegroundColor Yellow; continue }
      $taken = $newKeys.ContainsValue($key)
      foreach ($o in $ops)
      {
        if ($o.passkey_sha256 -and (Get-SecretHash $o.salt $key) -eq $o.passkey_sha256) { $taken = $true }
      }
      if ($taken) { Write-Host '  Another operator already has that passkey. Each one must be unique.' -ForegroundColor Yellow; continue }
      break
    }
    $salt = New-RandomHex 16
    [void]$ops.Add([ordered]@{ name = $name; salt = $salt; passkey_sha256 = (Get-SecretHash $salt $key) })
    $newKeys[$name] = $key
    Write-Host "  Added $name."
  }
}
else
{
  foreach ($e in $existing)
  {
    if ($e -is [string]) { [void]$ops.Add([ordered]@{ name = $e }) }
    else
    {
      $entry = [ordered]@{ name = $e.name }
      if ($e.passkey_sha256) { $entry.salt = $e.salt; $entry.passkey_sha256 = $e.passkey_sha256 }
      [void]$ops.Add($entry)
    }
  }
}

# ------------------------------------------------------------------ write the config
$settings = [ordered]@{ port = $port }
if ($passwordHash) { $settings.password_salt = $passwordSalt; $settings.password_sha256 = $passwordHash }
if ($publicAddress) { $settings.public_address = $publicAddress }
[IO.File]::WriteAllText($serverJson, (ConvertTo-Json -InputObject $settings) + "`n", $utf8)
[IO.File]::WriteAllText($opsJson, (ConvertTo-Json -InputObject @($ops) -Depth 3) + "`n", $utf8)

# ------------------------------------------------------------------ 3. start with Windows
Write-Title 'Start with Windows'
$service = @"
@echo off
rem Written by Setup Server.bat: runs the server in the background, restarting it if it stops
rem with an error. Output goes to ServerData\server.log.
cd /d "%~dp0.."
if not exist ServerData mkdir ServerData
:run
noggit-server.exe >> ServerData\server.log 2>&1
if %ERRORLEVEL%==0 exit /b 0
ping -n 6 127.0.0.1 >nul
goto run
"@
$autoStart = Ask-YesNo 'Do you want to have the server restart on computer restart?'
$null = cmd.exe /c "schtasks /Query /TN `"$TaskName`" >nul 2>&1"
$taskExists = $LASTEXITCODE -eq 0
if ($autoStart)
{
  [IO.File]::WriteAllText($serviceCmd, ($service -replace "`r?`n", "`r`n") + "`r`n", [Text.Encoding]::ASCII)
  $taskArgs = "/Create /F /TN `"$TaskName`" /SC ONSTART /RU SYSTEM /RL HIGHEST /TR `"\`"$serviceCmd\`"`""
  $rc = Invoke-Schtasks $taskArgs
  if ($rc -eq 0)
  {
    Write-Host "  The server now starts when the computer starts (task `"$TaskName`")."
    Write-Host '  It runs in the background; its output goes to ServerData\server.log.'
    if (Ask-YesNo '  Start it in the background now?')
    {
      if ((Invoke-Schtasks "/Run /TN `"$TaskName`"") -eq 0) { Write-Host '  Started.' }
    }
  }
  else
  {
    Write-Host '  Could not create the startup task (administrator rights are needed).' -ForegroundColor Yellow
  }
}
elseif ($taskExists)
{
  if ((Invoke-Schtasks "/Delete /F /TN `"$TaskName`"") -eq 0) { Write-Host '  Removed the old startup task.' }
}

# ------------------------------------------------------------------ summary
Write-Title 'Done'
Write-Host "Config written to $cfgDir"
Write-Host "  server.json  port $port$(if ($publicAddress) { ", domain $publicAddress" })$(if ($passwordHash) { ', password set (stored hashed)' } else { ', no password' })"
Write-Host "  ops.json     $($ops.Count) operator(s)"
if ($newKeys.Count -gt 0)
{
  Write-Host ''
  Write-Host 'New operator passkeys. Give each one to that person privately; they are stored only' -ForegroundColor Yellow
  Write-Host 'as hashes, so this is the only time they are shown:' -ForegroundColor Yellow
  foreach ($k in $newKeys.Keys) { Write-Host ("  {0,-24} {1}" -f $k, $newKeys[$k]) }
}
Write-Host ''
Write-Host "Open TCP port $port in the firewall (and forward it on your router if needed). As administrator:"
Write-Host "  netsh advfirewall firewall add rule name=`"$TaskName`" dir=in action=allow protocol=TCP localport=$port"
if (-not $autoStart) { Write-Host 'Start the server with "Start Server.bat" in this folder.' }
