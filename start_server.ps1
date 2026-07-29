# start_server.ps1 - Windows PXE Server Launcher
# Requires Administrator privileges to configure IP and start DHCP.

param (
    [string]$CustomIP = "192.168.10.1",
    [string]$CustomSubnet = "255.255.255.0"
)

if (-Not ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    Write-Host "[PXE] Requesting Administrator rights..." -ForegroundColor Yellow
    Start-Process powershell.exe "-NoProfile -ExecutionPolicy Bypass -File `"$PSCommandPath`" -CustomIP `"$CustomIP`" -CustomSubnet `"$CustomSubnet`"" -Verb RunAs
    exit
}

$PxeDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$BinDir = Join-Path $PxeDir "bin"
$PxeSrvBin = Join-Path $BinDir "pxesrv.exe"
$ConfigFile = Join-Path $BinDir "config.ini"
$NetworkStateFile = Join-Path $PxeDir ".pxe_network_state.json"

# --- DIAGNOSTICS & CLEANUP ---
Write-Host "[PXE] Ensuring a clean environment..." -ForegroundColor Cyan

# Stop potentially conflicting services (ICS and WDS)
$ServicesToStop = @("SharedAccess", "WDSServer")
foreach ($Service in $ServicesToStop) {
    if (Get-Service -Name $Service -ErrorAction SilentlyContinue) {
        Write-Host "[PXE] Stopping service: $Service" -ForegroundColor Yellow
        Stop-Service -Name $Service -Force -Confirm:$false -ErrorAction SilentlyContinue
    }
}

$Conflicts = @("pxesrv", "dnsmasq", "tftpd32", "tftpd64")
foreach ($Service in $Conflicts) {
    $Procs = Get-Process -Name $Service -ErrorAction SilentlyContinue
    if ($Procs) {
        Write-Host "[PXE] Terminating conflicting process: $Service" -ForegroundColor Yellow
        $Procs | Stop-Process -Force -ErrorAction SilentlyContinue
    }
}
Start-Sleep -Seconds 1

# Check for Port Conflicts (UDP 67 - DHCP, UDP 4011 - ProxyDHCP)
Write-Host "[PXE] Checking for port conflicts (UDP 67, 4011)..." -ForegroundColor Cyan
$Conflict67 = Get-NetUDPEndpoint -LocalPort 67 -ErrorAction SilentlyContinue
$Conflict4011 = Get-NetUDPEndpoint -LocalPort 4011 -ErrorAction SilentlyContinue

if ($Conflict67 -or $Conflict4011) {
    Write-Host "[Error] Port conflict detected!" -ForegroundColor Red
    if ($Conflict67) {
        $Owner = Get-Process -Id $Conflict67.OwningProcess -ErrorAction SilentlyContinue
        Write-Host "[PXE] Port 67 is held by: $($Owner.ProcessName) (PID: $($Owner.Id))" -ForegroundColor Red
    }
    if ($Conflict4011) {
        $Owner = Get-Process -Id $Conflict4011.OwningProcess -ErrorAction SilentlyContinue
        Write-Host "[PXE] Port 4011 is held by: $($Owner.ProcessName) (PID: $($Owner.Id))" -ForegroundColor Red
    }
    Write-Host "[PXE] Please stop the conflicting service (e.g., Internet Connection Sharing) and try again." -ForegroundColor Yellow
    # Don't exit yet, we might be able to override or at least the user knows why it might fail.
}

# --- NETWORK CONFIGURATION ---
# Derive subnet, broadcast, and prefix length
$IPOctets = $CustomIP.Split('.')
$MaskOctets = $CustomSubnet.Split('.')
if ($IPOctets.Count -ne 4 -or $MaskOctets.Count -ne 4) {
    Write-Host "[Error] Invalid IP ($CustomIP) or Subnet ($CustomSubnet)." -ForegroundColor Red
    exit 1
}

$NetOctets = @(0,0,0,0)
$BcastOctets = @(0,0,0,0)
for ($i=0; $i -lt 4; $i++) {
    $NetOctets[$i] = [int]$IPOctets[$i] -band [int]$MaskOctets[$i]
    $BcastOctets[$i] = $NetOctets[$i] -bor (-bnot [int]$MaskOctets[$i] -band 255)
}

$Broadcast = "$($BcastOctets[0]).$($BcastOctets[1]).$($BcastOctets[2]).$($BcastOctets[3])"

# Dynamic DHCP Range: Start 10 addresses after the Network ID or at .100 if space permits
$PoolStartOctets = $NetOctets.Clone()
if ([int]$IPOctets[3] -lt 100 -and ($BcastOctets[3] -gt 100)) {
    $PoolStartOctets[3] = 100
} else {
    $PoolStartOctets[3] = ([int]$IPOctets[3] + 1) % 255
    if ($PoolStartOctets[3] -eq 0) { $PoolStartOctets[3] = 1 }
}
$PoolStart = "$($PoolStartOctets[0]).$($PoolStartOctets[1]).$($PoolStartOctets[2]).$($PoolStartOctets[3])"
$PoolSize = [Math]::Min(100, ($BcastOctets[3] - $PoolStartOctets[3]))
if ($PoolSize -le 0) { $PoolSize = 1 }

$PrefixLength = 0
foreach ($Octet in $MaskOctets) {
    $Val = [int]$Octet
    for ($i=0; $i -lt 8; $i++) {
        if (($Val -band 128) -eq 128) { $PrefixLength++; $Val = ($Val -shl 1) -band 255 } else { break }
    }
}
if ($PrefixLength -eq 0) { $PrefixLength = 24 }

# --- INTERFACE DETECTION ---
Write-Host "[PXE] Detecting wired Ethernet adapters with cable connected..." -ForegroundColor Cyan

function Test-PxeWiredAdapter {
    param($Adapter)
    if ($Adapter.Virtual) { return $false }
    if ($Adapter.MediaType -eq "802.11") { return $false }
    if ($Adapter.InterfaceDescription -match "(?i)(wi-?fi|wireless|802\.11|wlan)") { return $false }
    $isWired = $Adapter.MediaType -eq "802.3" -or
        $Adapter.PhysicalMediaType -match "802\.3" -or
        $Adapter.InterfaceDescription -match "(?i)(ethernet|USB.*NIC|USB.*LAN|USB.*Network|ASIX|AX88|Realtek.*USB|r8152|CDC|NCM|ECM|DisplayLink)"
    if (-not $isWired) { return $false }
    if ($Adapter.MediaConnectionState -and $Adapter.MediaConnectionState -ne "Connected") { return $false }
    return $true
}

$Adapters = @(Get-NetAdapter | Where-Object { Test-PxeWiredAdapter $_ })

if ($Adapters.Count -eq 0) {
    Write-Host "[Error] Ethernet cable not detected." -ForegroundColor Red
    exit 1
}

Write-Host "[PXE] Found $($Adapters.Count) wired adapter(s) with link up:" -ForegroundColor Cyan
foreach ($a in $Adapters) {
    Write-Host "  - $($a.InterfaceAlias) | MediaType=$($a.MediaType) | Link=$($a.MediaConnectionState) | Desc=$($a.InterfaceDescription)" -ForegroundColor Gray
}

# Priority 1: prefer adapter already on the PXE subnet (matches CustomIP first 3 octets)
$SelectedAdapter = $null

foreach ($adapter in $Adapters) {
    $ipInfo = $adapter | Get-NetIPAddress -AddressFamily IPv4 -ErrorAction SilentlyContinue
    if ($ipInfo) {
        foreach ($ip in $ipInfo) {
            $CustomSubnetCheck = $CustomIP.Split('.')[0..2] -join '.'
            if ($ip.IPAddress -match "^$([regex]::Escape($CustomSubnetCheck))\.") {
                $SelectedAdapter = $adapter
                break
            }
        }
        if ($SelectedAdapter) { break }
    }
}

# Priority 2: any adapter with an IPv4 address
if (-not $SelectedAdapter) {
    foreach ($adapter in $Adapters) {
        $ipInfo = $adapter | Get-NetIPAddress -AddressFamily IPv4 -ErrorAction SilentlyContinue
        if ($ipInfo) {
            $SelectedAdapter = $adapter
            break
        }
    }
}

# Priority 3: first available adapter
if (-not $SelectedAdapter) {
    $SelectedAdapter = $Adapters[0]
}
$InterfaceAlias = $SelectedAdapter.InterfaceAlias
$ExistingIPs = @(Get-NetIPAddress -InterfaceAlias "$InterfaceAlias" -AddressFamily IPv4 -ErrorAction SilentlyContinue)
$HadPxeIp = [bool]($ExistingIPs | Where-Object { $_.IPAddress -eq $CustomIP })
$HostInternetIPs = @($ExistingIPs | Where-Object {
    $_.IPAddress -ne $CustomIP -and $_.IPAddress -notlike '169.254.*'
})
$KeepHostIp = ($HostInternetIPs.Count -gt 0)
$HostIp = if ($KeepHostIp) { $HostInternetIPs[0].IPAddress } else { $null }
$UseProxyDhcp = $KeepHostIp
$ServerIp = if ($UseProxyDhcp) { $HostIp } else { $CustomIP }

Write-Host "[PXE] Adapter: $InterfaceAlias ($(if ($HostIp) { $HostIp } elseif ($HadPxeIp) { $CustomIP } else { 'No IP' }))" -ForegroundColor Green

if ($UseProxyDhcp) {
    Write-Host "[PXE] Router network detected - using proxy DHCP on $ServerIp (host IP will NOT change)." -ForegroundColor Cyan
    if ($HadPxeIp) {
        Write-Host "[PXE] Removing stale PXE IP $CustomIP that breaks routing..." -ForegroundColor Yellow
        Remove-NetIPAddress -InterfaceAlias "$InterfaceAlias" -IPAddress "$CustomIP" -Confirm:$false -ErrorAction SilentlyContinue
        Start-Sleep -Seconds 1
    }
} else {
    if (-not $KeepHostIp -and -not $HadPxeIp) {
        Write-Host "[PXE] No IP on adapter - resetting link..." -ForegroundColor Cyan
        Disable-NetAdapter -InterfaceAlias "$InterfaceAlias" -Confirm:$false
        Start-Sleep -Seconds 1
        Enable-NetAdapter -InterfaceAlias "$InterfaceAlias" -Confirm:$false
        Start-Sleep -Seconds 5
    }
    if (-not $HadPxeIp) {
        Write-Host "[PXE] Setting static IP to $CustomIP..." -ForegroundColor Cyan
        try {
            New-NetIPAddress -InterfaceAlias "$InterfaceAlias" -IPAddress "$CustomIP" -PrefixLength $PrefixLength -ErrorAction Stop | Out-Null
            Write-Host "[PXE] Static IP $CustomIP assigned." -ForegroundColor Green
        } catch {
            Write-Host "[Warning] Failed to set IP: $($_.Exception.Message)" -ForegroundColor Yellow
        }
        Start-Sleep -Seconds 2
    } else {
        Write-Host "[PXE] PXE IP $CustomIP already present." -ForegroundColor Green
    }
    Set-NetConnectionProfile -InterfaceAlias "$InterfaceAlias" -NetworkCategory Private -ErrorAction SilentlyContinue
}

@{
    InterfaceAlias = $InterfaceAlias
    CustomIP = $CustomIP
    UseProxyDhcp = $UseProxyDhcp
    AddedPxeIp = (-not $UseProxyDhcp -and -not $HadPxeIp)
    KeepHostIp = $KeepHostIp
} | ConvertTo-Json | Set-Content -Path $NetworkStateFile -Encoding UTF8

$ClientDns = "8.8.8.8"
$GwRoute = Get-NetRoute -DestinationPrefix "0.0.0.0/0" -InterfaceAlias $InterfaceAlias -ErrorAction SilentlyContinue | Select-Object -First 1
if ($GwRoute -and $GwRoute.NextHop) { $ClientDns = $GwRoute.NextHop }

# --- FIREWALL ---
Write-Host "[PXE] Updating firewall rules..." -ForegroundColor Cyan

# Disable firewall on ALL profiles to guarantee DHCP and TFTP work.
# After adapter reset, Windows may classify the connection as Public ("Unidentified network")
# rather than Private, so we must disable all profiles.
Write-Host "[PXE] Disabling firewall on all profiles for PXE operation..." -ForegroundColor Yellow
Set-NetFirewallProfile -Profile Private,Public,Domain -Enabled False -ErrorAction SilentlyContinue
netsh advfirewall set allprofiles state off 2>$null | Out-Null

# Inbound rules
$Ports = @(
    @{Name="PXE_DHCP"; Port=67; Protocol="UDP"}
    @{Name="PXE_DHCP_Client"; Port=68; Protocol="UDP"}
    @{Name="PXE_TFTP"; Port=69; Protocol="UDP"}
    @{Name="PXE_HTTP"; Port=80; Protocol="TCP"}
    @{Name="PXE_SMB"; Port=445; Protocol="TCP"}
    @{Name="PXE_PROXYDHCP"; Port=4011; Protocol="UDP"}
)
foreach ($Rule in $Ports) {
    # Inbound
    $InName = "$($Rule.Name)_IN"
    if (Get-NetFirewallRule -DisplayName $InName -ErrorAction SilentlyContinue) {
        Set-NetFirewallRule -DisplayName $InName -Profile Any -Action Allow -Enabled True | Out-Null
    } else {
        New-NetFirewallRule -DisplayName $InName -Direction Inbound -LocalPort $Rule.Port -Protocol $Rule.Protocol -Action Allow -Profile Any | Out-Null
    }
    # Outbound
    $OutName = "$($Rule.Name)_OUT"
    if (Get-NetFirewallRule -DisplayName $OutName -ErrorAction SilentlyContinue) {
        Set-NetFirewallRule -DisplayName $OutName -Profile Any -Action Allow -Enabled True | Out-Null
    } else {
        New-NetFirewallRule -DisplayName $OutName -Direction Outbound -LocalPort $Rule.Port -Protocol $Rule.Protocol -Action Allow -Profile Any | Out-Null
    }
}

# TFTP data channels use ephemeral high ports (1024-65535)
$TftpDataRules = @(
    @{Name="PXE_TFTP_DATA_IN"; Dir="Inbound"}
    @{Name="PXE_TFTP_DATA_OUT"; Dir="Outbound"}
)
foreach ($R in $TftpDataRules) {
    if (Get-NetFirewallRule -DisplayName $R.Name -ErrorAction SilentlyContinue) {
        Set-NetFirewallRule -DisplayName $R.Name -Profile Any -Action Allow -Enabled True | Out-Null
    } else {
        New-NetFirewallRule -DisplayName $R.Name -Direction $R.Dir -LocalPort "1024-65535" -Protocol UDP -Action Allow -Profile Any | Out-Null
    }
}

# Program-level allow rules for pxesrv.exe (both directions)
netsh advfirewall firewall delete rule name="Tiny_PXE_Srv_Bypass" 2>$null | Out-Null
netsh advfirewall firewall add rule name="Tiny_PXE_Srv_Bypass" dir=in action=allow program="$PxeSrvBin" enable=yes profile=any protocol=any | Out-Null
netsh advfirewall firewall add rule name="Tiny_PXE_Srv_Bypass_Out" dir=out action=allow program="$PxeSrvBin" enable=yes profile=any protocol=any | Out-Null

Write-Host "[PXE] Firewall rules ensured (All profiles disabled)." -ForegroundColor Green

# Settling delay after network changes
Start-Sleep -Seconds 2

# --- CONFIG GENERATION ---
Write-Host "[PXE] Generating config.ini on $ServerIp..." -ForegroundColor Cyan
if ($UseProxyDhcp) {
    Write-Host "[PXE] Mode: proxy DHCP (router assigns client IPs, host keeps $ServerIp)." -ForegroundColor Cyan
} else {
    Write-Host "[PXE] Mode: full DHCP (isolated PXE subnet $CustomIP)." -ForegroundColor Cyan
}
$TftpRoot = Join-Path $PxeDir "tftpboot"

# UEFI boot file selection (DESK-13530):
# - snponly.efi uses UEFI SNP (Simple Network Protocol) which works with BOTH
#   built-in and USB Ethernet adapters on the CLIENT machine.
# - ipxe.efi uses UNDI which does NOT work with USB Ethernet on the client,
#   causing "iPXE initialising devices..." hang.
# - snponly.efi must be downloaded from https://boot.ipxe.org/snponly.efi
#   and placed in the tftpboot folder.
$SnpPath = Join-Path $TftpRoot "snponly.efi"
if (Test-Path $SnpPath) {
    $UefiBootFile = "snponly.efi"
    Write-Host "[PXE] Using SNP-based iPXE (snponly.efi) for UEFI clients - supports USB Ethernet adapters." -ForegroundColor Cyan
} else {
    $UefiBootFile = "ipxe.efi"
    Write-Host "[Warning] snponly.efi not found. Falling back to ipxe.efi (USB Ethernet clients may not boot)." -ForegroundColor Yellow
}

if ($UseProxyDhcp) {
    $ConfigLines = @(
        "[dhcp]",
        "root=$TftpRoot",
        "ip=$ServerIp",
        "bind=0",
        "proxydhcp=1",
        "filename=undionly.kpxe",
        "altfilename=boot.ipxe",
        "nextserver=$ServerIp",
        "next-server=$ServerIp",
        "opt66=$ServerIp",
        "opt67=undionly.kpxe",
        "smb=0",
        "httpd=1",
        "tftpd=1",
        "syslog=127.0.0.1",
        "start=1",
        "wsMinimized=1",
        "verbose=1",
        "log=1",
        "",
        "[arch]",
        "00000=undionly.kpxe",
        "00006=$UefiBootFile",
        "00007=$UefiBootFile",
        "00009=$UefiBootFile",
        "00011=$UefiBootFile"
    )
} else {
    $ConfigLines = @(
        "[dhcp]",
        "root=$TftpRoot",
        "ip=$ServerIp",
        "bind=0",
        "proxydhcp=0",
        "poolstart=$PoolStart",
        "poolsize=$PoolSize",
        "filename=undionly.kpxe",
        "altfilename=boot.ipxe",
        "nextserver=$ServerIp",
        "next-server=$ServerIp",
        "opt1=$CustomSubnet",
        "opt3=$ServerIp",
        "opt6=$ClientDns",
        "opt28=$Broadcast",
        "opt54=$ServerIp",
        "opt66=$ServerIp",
        "opt67=undionly.kpxe",
        "smb=0",
        "httpd=1",
        "tftpd=1",
        "syslog=127.0.0.1",
        "start=1",
        "wsMinimized=1",
        "verbose=1",
        "log=1",
        "",
        "[arch]",
        "00000=undionly.kpxe",
        "00006=$UefiBootFile",
        "00007=$UefiBootFile",
        "00009=$UefiBootFile",
        "00011=$UefiBootFile"
    )
}
$ConfigContent = $ConfigLines -join "`r`n"

[System.IO.File]::WriteAllText($ConfigFile, $ConfigContent, [System.Text.Encoding]::ASCII)
Write-Host "[PXE] Config written. Verifying arch section:" -ForegroundColor Cyan
Get-Content $ConfigFile | Select-String "snponly" | ForEach-Object { Write-Host "  $_" -ForegroundColor Gray }

# --- LAUNCH ---
Write-Host "[PXE] Starting PXE Server executable..." -ForegroundColor Green
Start-Process -FilePath $PxeSrvBin -ArgumentList "-d" -WorkingDirectory $BinDir -WindowStyle Minimized

# SMB Shares
$ShareScript = Join-Path $PxeDir "share_pxe.ps1"
if (Test-Path $ShareScript) {
    Write-Host "[PXE] Running folder sharing script..." -ForegroundColor Cyan
    & $ShareScript
}

Write-Host "[PXE] PXE Server started successfully." -ForegroundColor Green
