#!/bin/bash

# start_server.sh - macOS PXE Server Launcher
# Ported from user-provided script with dynamic IP and DHCP support.

# Configuration
PXE_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
TFTP_ROOT="$PXE_DIR/tftpboot"
CONFIG_FILE="$PXE_DIR/dnsmasq.conf"
HTTP_PORT=8000

# Colors
GREEN='\033[0;32m'
RED='\033[0;31m'
NC='\033[0m'

# Fallback paths
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"

# Parameters
CUSTOM_IP="${1:-192.168.10.1}"
CUSTOM_SUBNET="${2:-255.255.255.0}"

echo -e "${GREEN}[PXE] Starting macOS PXE Server...${NC}"

# Find dnsmasq
DNSMASQ_BIN=""
if [ -f "$PXE_DIR/bin/dnsmasq" ]; then
    DNSMASQ_BIN="$PXE_DIR/bin/dnsmasq"
elif command -v dnsmasq >/dev/null 2>&1; then
    DNSMASQ_BIN=$(command -v dnsmasq)
else
    echo -e "${RED}Error: dnsmasq not found.${NC}"
    echo "Please install it with 'brew install dnsmasq' or place it in $PXE_DIR/bin/"
    exit 1
fi

chmod +x "$DNSMASQ_BIN" 2>/dev/null

# Detect Interface
P_INTERFACE=""
echo "Scanning for active Ethernet interfaces..."
for dev in $(networksetup -listallhardwareports | grep "Device: en" | awk '{print $2}'); do
    # Check if this interface is Wi-Fi (exclude)
    IS_WIFI=$(networksetup -listallhardwareports | grep -B 1 "Device: $dev" | grep "Wi-Fi")
    if [ -z "$IS_WIFI" ]; then
        # Check if cable is plugged in (status)
        STATUS=$(ifconfig "$dev" | grep "status: active")
        if [ ! -z "$STATUS" ]; then
            P_INTERFACE="$dev"
            echo "Auto-selected Active Wired Interface: $P_INTERFACE"
            break
        fi
    fi
done

if [ -z "$P_INTERFACE" ]; then
    echo -e "${RED}Error: Ethernet cable not detected.${NC}"
    exit 1
fi

CURRENT_IP=$(ipconfig getifaddr "$P_INTERFACE")

# Force Static IP if mismatched
if [ "$CURRENT_IP" != "$CUSTOM_IP" ]; then
    echo -e "${RED}[PXE] Current IP ($CURRENT_IP) does not match requested IP ($CUSTOM_IP).${NC}"
    echo -e "${GREEN}[PXE] Setting static IP to $CUSTOM_IP on $P_INTERFACE...${NC}"
    sudo ipconfig set "$P_INTERFACE" MANUAL "$CUSTOM_IP" "$CUSTOM_SUBNET"
    # Delay for interface to settle
    sleep 2
    CURRENT_IP=$(ipconfig getifaddr "$P_INTERFACE")
fi

echo -e "Server IP: ${GREEN}$CURRENT_IP${NC}"

# Dynamic DHCP Range Calculation
# A simple way to get a range: if IP is x.y.z.w, use x.y.z.100 to x.y.z.200
BASE_IP=$(echo "$CURRENT_IP" | cut -d. -f1-3)
DHCP_START="$BASE_IP.100"
DHCP_END="$BASE_IP.200"

# Generate dnsmasq.conf dynamically
echo "[PXE] Generating dnsmasq configuration..."
cat > "$CONFIG_FILE" <<EOF
# Auto-generated dnsmasq config for $CURRENT_IP
interface=$P_INTERFACE
listen-address=$CURRENT_IP
bind-interfaces
user=$(whoami)
port=0
dhcp-range=$DHCP_START,$DHCP_END,$CUSTOM_SUBNET,1h
enable-tftp
tftp-root=$TFTP_ROOT

# iPXE Chainloading Logic
dhcp-match=set:ipxe,175
dhcp-match=set:uefi,option:client-arch,7
dhcp-match=set:uefi,option:client-arch,9
dhcp-match=set:bios,option:client-arch,0

# Boot file assignment
dhcp-boot=undionly.kpxe
dhcp-boot=tag:uefi,ipxe.efi
dhcp-boot=tag:ipxe,boot.ipxe

log-dhcp
EOF

# Port 67 Cleanup
echo -e "${GREEN}[PXE] Cleaning up UDP Port 67...${NC}"
sudo killall bootpd 2>/dev/null
DHCP_PIDS=$(sudo lsof -ti udp:67)
if [ ! -z "$DHCP_PIDS" ]; then
    for PID in $DHCP_PIDS; do
        if [ "$PID" -ne 1 ]; then
            echo "Killing background process $PID holding DHCP port 67..."
            sudo kill -9 $PID 2>/dev/null
        fi
    done
fi

# Start HTTP Server
echo -e "${GREEN}[PXE] Starting HTTP Server on port $HTTP_PORT...${NC}"
PID_ON_PORT=$(lsof -ti tcp:$HTTP_PORT)
if [ ! -z "$PID_ON_PORT" ]; then
    kill -9 $PID_ON_PORT 2>/dev/null || sudo kill -9 $PID_ON_PORT
fi
cd "$PXE_DIR" && python3 -m http.server "$HTTP_PORT" >/dev/null 2>&1 &
HTTP_PID=$!

# Start dnsmasq
echo -e "${GREEN}[PXE] Starting dnsmasq...${NC}"
sudo "$DNSMASQ_BIN" -d --conf-file="$CONFIG_FILE" --log-facility=- &

DNSMASQ_PID=$!

echo -e "${GREEN}[PXE] PXE Server is RUNNING!${NC}"
echo "Press Ctrl+C to stop servers."

# Trap Ctrl+C to kill background processes
trap "echo 'Stopping servers...'; sudo kill $DNSMASQ_PID; kill $HTTP_PID; exit" SIGINT SIGTERM

wait $DNSMASQ_PID
