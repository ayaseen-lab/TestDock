#Requires -RunAsAdministrator
<#
.SYNOPSIS
    Builds a WinPE ISO with LaptopDiag pre-installed.
.DESCRIPTION
    Uses Windows ADK WinPE tools to create a bootable ISO containing LaptopDiag.exe.
.PARAMETER LaptopDiagExe
    Path to the built LaptopDiag.exe (WinPE build with -DWINPE_BUILD=ON).
.PARAMETER OutputIso
    Output ISO file path.
.PARAMETER AdkPath
    Windows ADK installation path (default: standard location).
#>
param(
    [Parameter(Mandatory = $true)]
    [string]$LaptopDiagExe,

    [string]$OutputIso = ".\LaptopDiag-WinPE.iso",

    [string]$AdkPath = "${env:ProgramFiles(x86)}\Windows Kits\10\Assessment and Deployment Kit\Windows Preinstallation Environment"
)

$ErrorActionPreference = "Stop"

if (-not (Test-Path $LaptopDiagExe)) {
    throw "LaptopDiag.exe not found at: $LaptopDiagExe"
}

$Copype = Join-Path $AdkPath "copype.cmd"
if (-not (Test-Path $Copype)) {
    throw "WinPE copype.cmd not found. Install Windows ADK with WinPE add-on."
}

$WorkDir = Join-Path $env:TEMP "LaptopDiag-WinPE"
if (Test-Path $WorkDir) { Remove-Item -Recurse -Force $WorkDir }

Write-Host "Creating WinPE workspace..."
& $Copype amd64 $WorkDir

$BootWim = Join-Path $WorkDir "media\sources\boot.wim"
$MountDir = Join-Path $WorkDir "mount"

Write-Host "Mounting boot.wim..."
Dism /Mount-Image /ImageFile:$BootWim /Index:1 /MountDir:$MountDir

$ToolsDir = Join-Path $MountDir "Tools"
New-Item -ItemType Directory -Path $ToolsDir -Force | Out-Null
Copy-Item $LaptopDiagExe (Join-Path $ToolsDir "LaptopDiag.exe")

$StartNet = Join-Path $MountDir "Windows\System32\startnet.cmd"
$LaunchScript = @"
@echo off
wpeinit
echo Starting LaptopDiag...
X:\Tools\LaptopDiag.exe
wpeutil shutdown
"@
Set-Content -Path $StartNet -Value $LaunchScript -Encoding ASCII

Write-Host "Unmounting boot.wim..."
Dism /Unmount-Image /MountDir:$MountDir /Commit

$Oscdimg = Join-Path $AdkPath "..\..\Deployment Tools\amd64\Oscdimg\oscdimg.exe"
if (-not (Test-Path $Oscdimg)) {
  $Oscdimg = Get-ChildItem -Path "${env:ProgramFiles(x86)}\Windows Kits" -Filter "oscdimg.exe" -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty FullName
}

if ($Oscdimg) {
    $Etfw = Join-Path $WorkDir "efisys.bin"
    $EtfwPath = Join-Path (Split-Path $Oscdimg) "efisys.bin"
    if (Test-Path $EtfwPath) { Copy-Item $EtfwPath $Etfw }

    & $Oscdimg -m -o -u2 -udfver102 -bootdata:2#p0,e,b$($WorkDir)\media\boot\etfsboot.com#pEF,e,b$Etfw `
        $WorkDir\media $OutputIso
    Write-Host "ISO created: $OutputIso"
} else {
    Write-Warning "oscdimg.exe not found. WinPE files are in: $($WorkDir)\media"
}
