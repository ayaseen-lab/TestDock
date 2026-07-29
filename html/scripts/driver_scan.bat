@echo off
echo ========================================================
echo        PXE Server - Missing Driver Detector
echo ========================================================
echo.
echo Scanning system for devices with errors...
echo.

:: List devices where ConfigManagerErrorCode is not 0 (0 means working fine)
wmic path Win32_PnPEntity where "ConfigManagerErrorCode<>0" get Caption, DeviceID, ConfigManagerErrorCode

echo.
echo ========================================================
echo If you see devices above, note their "DeviceID".
echo You will need to download drivers for these IDs.
echo ========================================================
echo.
pause
