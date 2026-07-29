# share_pxe.ps1 - Automate folder sharing for PXE server
# Requires Administrator privileges to configure SMB shares and NTFS permissions.

$PxeDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$TftpRoot = Join-Path $PxeDir "tftpboot"
$ShareName = "PXE"

# 1. Check for Administrator privileges
if (-Not ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    Write-Host "[PXE] Requesting Administrator rights for folder sharing..." -ForegroundColor Yellow
    Start-Process powershell.exe "-NoProfile -ExecutionPolicy Bypass -File `"$PSCommandPath`"" -Verb RunAs
    exit
}

Write-Host "[PXE] Configuring folder sharing for: $TftpRoot" -ForegroundColor Cyan

# 2. Enable File and Printer Sharing and Service
Write-Host "[PXE] Enabling File and Printer Sharing..." -ForegroundColor Cyan
# Set File and Printer Sharing rules
Set-NetFirewallRule -DisplayGroup "@FirewallAPI.dll,-28502" -Enabled True -ErrorAction SilentlyContinue 
# Ensure sharing services are running
Get-Service -Name LanmanServer | Start-Service -ErrorAction SilentlyContinue
Get-Service -Name LanmanWorkstation | Start-Service -ErrorAction SilentlyContinue
Write-Host "[PXE]   File and Printer Sharing services ensured." -ForegroundColor Green

# 3. Turn OFF Password protected sharing (All Networks)
#    Control Panel > Network > Advanced Sharing > All Networks > Password protected sharing = OFF
#    LimitBlankPasswordUse = 0 allows connections without a password
#    LimitBlankPasswordUse = 1 requires credentials (Windows default)
Write-Host "[PXE] Disabling password protected sharing..." -ForegroundColor Cyan
Set-ItemProperty -Path "HKLM:\SYSTEM\CurrentControlSet\Control\Lsa" `
    -Name "LimitBlankPasswordUse" -Value 0 -Type DWord -Force
Write-Host "[PXE]   Password protected sharing disabled." -ForegroundColor Green

# 4. Ensure tftpboot directory exists
if (-Not (Test-Path $TftpRoot)) {
    Write-Host "[PXE] Creating tftpboot directory..." -ForegroundColor Cyan
    New-Item -ItemType Directory -Path $TftpRoot -Force | Out-Null
}

# 5. SMB Share Setup
# We ensure both 'PXE' and 'tftpboot' share names exist and point to the correct folder.
$ShareNames = @("PXE", "tftpboot")

foreach ($Name in $ShareNames) {
    $ExistingShare = Get-SmbShare -Name $Name -ErrorAction SilentlyContinue
    if ($ExistingShare) {
        # If the share exists but points elsewhere, we must remove and recreate it.
        # Set-SmbShare does not support changing the Path parameter.
        if ($ExistingShare.Path -ne $TftpRoot) {
            Write-Host "[PXE] Share '$Name' points to a different path ($($ExistingShare.Path)). Recreating..." -ForegroundColor Yellow
            Remove-SmbShare -Name $Name -Force
            New-SmbShare -Name $Name -Path $TftpRoot -FullAccess "Everyone"
        } else {
            Write-Host "[PXE] Share '$Name' is already correctly configured." -ForegroundColor Green
            # Ensure 'Everyone' has Full Access in case it was restricted
            Grant-SmbShareAccess -Name $Name -AccountName "Everyone" -AccessRight Full -Force -Confirm:$false
        }
    } else {
        Write-Host "[PXE] Creating SMB share '$Name'..." -ForegroundColor Cyan
        New-SmbShare -Name $Name -Path $TftpRoot -FullAccess "Everyone"
    }
}

# 6. NTFS Permissions Setup (Modify access for Everyone)
Write-Host "[PXE] Setting NTFS permissions for 'Everyone' on $(Split-Path $TftpRoot -Leaf)..." -ForegroundColor Cyan
try {
    $Acl = Get-Acl $TftpRoot
    $Ar = New-Object System.Security.AccessControl.FileSystemAccessRule("Everyone", "Modify", "ContainerInherit,ObjectInherit", "None", "Allow")
    $Acl.SetAccessRule($Ar)
    Set-Acl $TftpRoot $Acl
    Write-Host "[PXE] NTFS permissions applied successfully." -ForegroundColor Green
} catch {
    Write-Host "[Error] Failed to set NTFS permissions: $($_.Exception.Message)" -ForegroundColor Red
}

Write-Host "[PXE] '$ShareName' share configured with Read/Write access for Everyone." -ForegroundColor Green
Write-Host "[PXE] You can now access this folder via: \\$env:COMPUTERNAME\$ShareName" -ForegroundColor White
Write-Host "[PXE] PXE server started. Ready for client boot."