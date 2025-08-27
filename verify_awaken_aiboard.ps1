#!/usr/bin/env powershell
# Awaken_aiboard 配置验证脚本

Write-Host "验证 Awaken_aiboard 配置..." -ForegroundColor Green

# 检查必要的文件是否存在
$files = @(
    "main/boards/Awaken_aiboard/Awaken_aiboard.cc",
    "main/boards/Awaken_aiboard/config.h",
    "main/boards/Awaken_aiboard/build.cfg",
    "main/boards/Awaken_aiboard/Kconfig.projbuild",
    "main/boards/Awaken_aiboard/sdkconfig.defaults.board",
    "main/boards/Awaken_aiboard/README.md"
)

$missing = @()
foreach ($file in $files) {
    if (-not (Test-Path $file)) {
        $missing += $file
    } else {
        Write-Host "✓ $file" -ForegroundColor Green
    }
}

if ($missing.Count -gt 0) {
    Write-Host "缺少以下文件:" -ForegroundColor Red
    foreach ($file in $missing) {
        Write-Host "✗ $file" -ForegroundColor Red
    }
    exit 1
}

# 检查 CMakeLists.txt 中的配置
$cmake_content = Get-Content "main/CMakeLists.txt" -Raw
if ($cmake_content -match "BOARD_TYPE_AWAKEN_AIBOARD") {
    Write-Host "✓ CMakeLists.txt 配置正确" -ForegroundColor Green
} else {
    Write-Host "✗ CMakeLists.txt 配置缺失" -ForegroundColor Red
    exit 1
}

# 检查 Kconfig.projbuild 中的配置
$kconfig_content = Get-Content "main/Kconfig.projbuild" -Raw
if ($kconfig_content -match "BOARD_TYPE_AWAKEN_AIBOARD") {
    Write-Host "✓ Kconfig.projbuild 配置正确" -ForegroundColor Green
} else {
    Write-Host "✗ Kconfig.projbuild 配置缺失" -ForegroundColor Red
    exit 1
}

Write-Host "所有配置验证通过！" -ForegroundColor Green
Write-Host "现在可以使用以下命令编译:" -ForegroundColor Cyan
Write-Host "idf.py set-target esp32s3" -ForegroundColor Yellow
Write-Host "idf.py -C main/boards/Awaken_aiboard menuconfig" -ForegroundColor Yellow
Write-Host "idf.py -C main/boards/Awaken_aiboard build" -ForegroundColor Yellow
