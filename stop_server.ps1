# stop_pxe_server.ps1 - Windows PXE Server Stopper
# Requires Administrator privileges to remove firewall rules and SMB share.

if (-Not ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    Write-Host "[Error] Administrator privileges required. Elevating..." -ForegroundColor Yellow
    Start-Process powershell.exe "-NoProfile -ExecutionPolicy Bypass -File `"$PSCommandPath`"" -Verb RunAs
    exit
}

Write-Host "[PXE] Stopping server..." -ForegroundColor Cyan

# ------------------------------
# Kill pxesrv.exe Process
# ------------------------------
$PxeProcesses = Get-Process -Name "pxesrv" -ErrorAction SilentlyContinue

if ($PxeProcesses) {
    foreach ($proc in $PxeProcesses) {
        Write-Host "[PXE] Terminating process (PID: $($proc.Id))..." -ForegroundColor Yellow
        Stop-Process -Id $proc.Id -Force
    }
    Write-Host "[PXE] Server process terminated." -ForegroundColor Green
} else {
    Write-Host "[PXE] No active server process found." -ForegroundColor Gray
}

# ------------------------------
# Remove SMB Shares
# ------------------------------
$SharesToRemove = @("PXE", "tftpboot", "Drivers")
foreach ($ShareName in $SharesToRemove) {
    if (Get-SmbShare -Name $ShareName -ErrorAction SilentlyContinue) {
        Write-Host "[PXE] Removing SMB share: $ShareName" -ForegroundColor Yellow
        Remove-SmbShare -Name $ShareName -Force
    }
}

# ------------------------------
# Restore network changes
# ------------------------------
$PxeDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$NetworkStateFile = Join-Path $PxeDir ".pxe_network_state.json"
if (Test-Path $NetworkStateFile) {
    try {
        $NetState = Get-Content $NetworkStateFile -Raw | ConvertFrom-Json
        if ($NetState.AddedPxeIp -and $NetState.InterfaceAlias -and $NetState.CustomIP) {
            $PxeIp = Get-NetIPAddress -InterfaceAlias $NetState.InterfaceAlias -IPAddress $NetState.CustomIP -ErrorAction SilentlyContinue
            if ($PxeIp) {
                Write-Host "[PXE] Removing PXE IP $($NetState.CustomIP)..." -ForegroundColor Yellow
                Remove-NetIPAddress -InterfaceAlias $NetState.InterfaceAlias -IPAddress $NetState.CustomIP -Confirm:$false -ErrorAction SilentlyContinue
            }
        }
        if ($NetState.KeepHostIp -and $NetState.InterfaceAlias) {
            Write-Host "[PXE] Refreshing DHCP on $($NetState.InterfaceAlias)..." -ForegroundColor Yellow
            ipconfig /renew "$($NetState.InterfaceAlias)" 2>$null | Out-Null
        }
        Remove-Item $NetworkStateFile -Force -ErrorAction SilentlyContinue
    } catch {
        Write-Host "[Warning] Could not restore network: $($_.Exception.Message)" -ForegroundColor Yellow
    }
}

if (Get-NetNat -Name "PXE_NAT" -ErrorAction SilentlyContinue) {
    Write-Host "[PXE] Removing client internet NAT..." -ForegroundColor Yellow
    Remove-NetNat -Name "PXE_NAT" -Confirm:$false
}

# ------------------------------
# Re-enable Firewall & Cleanup
# ------------------------------
Write-Host "[PXE] Re-enabling firewall on all profiles..." -ForegroundColor Cyan
Set-NetFirewallProfile -Profile Private,Public,Domain -Enabled True -ErrorAction SilentlyContinue
netsh advfirewall set allprofiles state on 2>$null | Out-Null
netsh advfirewall firewall delete rule name="Tiny_PXE_Srv_Bypass" 2>$null | Out-Null
netsh advfirewall firewall delete rule name="Tiny_PXE_Srv_Bypass_Out" 2>$null | Out-Null
Write-Host "[PXE] Firewall restored." -ForegroundColor Green

Write-Host ""
Write-Host "[PXE] Server stopped successfully." -ForegroundColor Green
