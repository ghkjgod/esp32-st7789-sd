# Serial monitor script for ESP32
# Usage: .\monitor.ps1 [COM_PORT] [BAUD_RATE]
# Example: .\monitor.ps1 COM4 115200

param(
    [string]$Port = "COM4",
    [int]$BaudRate = 115200
)

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "ESP32 Serial Monitor" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Port: $Port" -ForegroundColor Yellow
Write-Host "Baud Rate: $BaudRate" -ForegroundColor Yellow
Write-Host ""
Write-Host "Press Ctrl+C to exit" -ForegroundColor Gray
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# ESP-IDF Python environment
$PYTHON = "d:\workspace\idftools\python_env\idf5.5_py3.11_env\Scripts\python.exe"

# Run serial monitor
& $PYTHON -m serial.tools.miniterm $Port $BaudRate --eol LF --raw

