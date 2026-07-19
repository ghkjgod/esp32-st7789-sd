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

# Use paths rooted at the project directory. Entries in build/flash_args are
# relative to build/, so passing that response file from here would resolve
# bootloader/bootloader.bin against the wrong directory.
& $PYTHON -m esptool -p $Port write-flash `
    --flash-mode dio `
    --flash-freq 40m `
    --flash-size 2MB `
    0x1000 build\bootloader\bootloader.bin `
    0x8000 build\partition_table\partition-table.bin `
    0x10000 build\btc-esp.bin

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
