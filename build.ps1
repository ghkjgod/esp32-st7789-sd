# ESP32 ST7789 + SD Card Demo 编译脚本
# 基于ESP-IDF v5.5

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "ESP32 ST7789 + SD Card Demo" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# 设置ESP-IDF环境变量
$env:IDF_PATH = "d:\workspace\esp\v5.5\esp-idf"
$env:IDF_TOOLS_PATH = "d:\workspace\idftools"
$env:PYTHON = "d:\workspace\idftools\python_env\idf5.5_py3.11_env\Scripts\python.exe"
$env:PYTHONPATH = "d:\workspace\esp\v5.5\esp-idf\tools"

# 工具路径
$cmake_path = "d:\workspace\idftools\tools\cmake\3.30.2\bin\cmake.exe"
$ninja_path = "d:\workspace\idftools\tools\ninja\1.12.1\ninja.exe"
$gcc_path = "d:\workspace\idftools\tools\xtensa-esp-elf\esp-14.2.0_20241119\xtensa-esp-elf\bin\xtensa-esp32-elf-gcc.exe"

# Check tools
Write-Host "Checking build tools..." -ForegroundColor Yellow
$tools_ok = $true

if (!(Test-Path $cmake_path)) {
    Write-Host "[ERROR] CMake not found: $cmake_path" -ForegroundColor Red
    $tools_ok = $false
} else {
    Write-Host "[OK] CMake" -ForegroundColor Green
}

if (!(Test-Path $ninja_path)) {
    Write-Host "[ERROR] Ninja not found: $ninja_path" -ForegroundColor Red
    $tools_ok = $false
} else {
    Write-Host "[OK] Ninja" -ForegroundColor Green
}

if (!(Test-Path $gcc_path)) {
    Write-Host "[ERROR] GCC not found: $gcc_path" -ForegroundColor Red
    $tools_ok = $false
} else {
    Write-Host "[OK] GCC" -ForegroundColor Green
}

if (!(Test-Path $env:PYTHON)) {
    Write-Host "[ERROR] Python not found: $env:PYTHON" -ForegroundColor Red
    $tools_ok = $false
} else {
    Write-Host "[OK] Python" -ForegroundColor Green
}

if (!$tools_ok) {
    Write-Host ""
    Write-Host "Build tools check failed!" -ForegroundColor Red
    exit 1
}

Write-Host ""
Write-Host "Hardware Config:" -ForegroundColor Yellow
Write-Host "  TFT: MOSI=23 SCLK=18 CS=NC DC=5 RST=4 BL=22" -ForegroundColor White
Write-Host "  SD:  MOSI=13 MISO=12 SCLK=14 CS=15" -ForegroundColor White
Write-Host ""

# 添加工具到PATH
$env:PATH = "d:\workspace\idftools\tools\ninja\1.12.1;d:\workspace\idftools\tools\xtensa-esp-elf\esp-14.2.0_20241119\xtensa-esp-elf\bin;d:\workspace\idftools\tools\cmake\3.30.2\bin;$env:PATH"

# Clean old build (optional)
if ($args -contains "clean") {
    Write-Host "Cleaning build directory..." -ForegroundColor Yellow
    if (Test-Path "build") {
        Remove-Item -Recurse -Force "build"
    }
    Write-Host "Clean complete" -ForegroundColor Green
    Write-Host ""
}

# Configure project
Write-Host "Configuring project..." -ForegroundColor Yellow
& $cmake_path -G "Ninja" -DPYTHON_DEPS_CHECKED=1 -DESP_PLATFORM=1 -DIDF_TARGET=esp32 -B "build" -S "."

if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "Configuration failed! Exit code: $LASTEXITCODE" -ForegroundColor Red
    exit $LASTEXITCODE
}

Write-Host "Configuration successful" -ForegroundColor Green
Write-Host ""

# Build project
Write-Host "Building project..." -ForegroundColor Yellow
& $cmake_path --build "build"

if ($LASTEXITCODE -eq 0) {
    Write-Host ""
    Write-Host "========================================" -ForegroundColor Green
    Write-Host "Build Success!" -ForegroundColor Green
    Write-Host "========================================" -ForegroundColor Green
    Write-Host ""
    Write-Host "Flash command:" -ForegroundColor Yellow
    Write-Host "  esptool.py -p COM3 write_flash @build/flash_args" -ForegroundColor White
    Write-Host ""
} else {
    Write-Host ""
    Write-Host "========================================" -ForegroundColor Red
    Write-Host "Build Failed! Exit code: $LASTEXITCODE" -ForegroundColor Red
    Write-Host "========================================" -ForegroundColor Red
    Write-Host ""
}

exit $LASTEXITCODE

