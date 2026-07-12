# Flash script for ESP32
# Usage: .\flash.ps1 [COM_PORT]
# Example: .\flash.ps1 COM4

param(
    [string]$Port = "COM4"
)

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "ESP32 Flash Tool" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# ESP-IDF Python environment (v6.0.1)
$PYTHON = "C:\Espressif\tools\python\v6.0.1\venv\Scripts\python.exe"
$ESPTOOL = "D:\workspace\esp\v6.0.1\esp-idf\components\esptool_py\esptool\esptool.py"

# Check if build exists
if (-not (Test-Path "build\btc-esp.bin")) {
    Write-Host "[ERROR] Build files not found. Please run build.ps1 first." -ForegroundColor Red
    exit 1
}

# Check python
if (-not (Test-Path $PYTHON)) {
    Write-Host "[ERROR] Python not found: $PYTHON" -ForegroundColor Red
    exit 1
}

Write-Host "Flashing to $Port..." -ForegroundColor Yellow
Write-Host ""

# Flash command - prefer flash_args if available (more robust), else use explicit offsets
if (Test-Path "build\flash_args") {
    Write-Host "Using build\flash_args" -ForegroundColor Gray
    & $PYTHON $ESPTOOL -p $Port write_flash @build\flash_args
} else {
    Write-Host "Using explicit offsets" -ForegroundColor Gray
    & $PYTHON $ESPTOOL -p $Port write_flash `
        --flash_mode dio `
        --flash_freq 40m `
        --flash_size 2MB `
        0x1000 build\bootloader\bootloader.bin `
        0x10000 build\btc-esp.bin `
        0x8000 build\partition_table\partition-table.bin
}

if ($LASTEXITCODE -eq 0) {
    Write-Host ""
    Write-Host "========================================" -ForegroundColor Green
    Write-Host "Flash Success!" -ForegroundColor Green
    Write-Host "========================================" -ForegroundColor Green
    Write-Host ""
    Write-Host "To monitor serial output, run:" -ForegroundColor Yellow
    Write-Host "  .\monitor.ps1 $Port" -ForegroundColor Cyan
} else {
    Write-Host ""
    Write-Host "========================================" -ForegroundColor Red
    Write-Host "Flash Failed!" -ForegroundColor Red
    Write-Host "========================================" -ForegroundColor Red
    Write-Host ""
    Write-Host "Troubleshooting:" -ForegroundColor Yellow
    Write-Host "  1. Make sure $Port is not in use by other programs" -ForegroundColor White
    Write-Host "  2. Check if the ESP32 is properly connected" -ForegroundColor White
    Write-Host "  3. Try pressing the BOOT button while flashing" -ForegroundColor White
    exit 1
}
