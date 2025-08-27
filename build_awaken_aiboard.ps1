#!/usr/bin/env powershell
# Awaken_aiboard 编译脚本
# 使用方法: .\build_awaken_aiboard.ps1

Write-Host "开始编译 Awaken_aiboard..." -ForegroundColor Green

# 设置环境变量
$env:BOARD_TYPE = "Awaken_aiboard"

# 清理旧的构建文件
if (Test-Path "build") {
    Write-Host "清理旧的构建文件..." -ForegroundColor Yellow
    Remove-Item -Recurse -Force "build"
}

# 设置配置
Write-Host "设置构建配置..." -ForegroundColor Yellow
idf.py set-target esp32s3

# 配置项目
Write-Host "配置项目..." -ForegroundColor Yellow
idf.py -B build -C main/boards/Awaken_aiboard reconfigure

# 编译项目
Write-Host "开始编译..." -ForegroundColor Yellow
idf.py -B build build

if ($LASTEXITCODE -eq 0) {
    Write-Host "编译成功！" -ForegroundColor Green
    Write-Host "固件位置: build/xiaozhi.bin" -ForegroundColor Cyan
    Write-Host "使用以下命令烧录:" -ForegroundColor Cyan
    Write-Host "idf.py -B build flash monitor" -ForegroundColor Cyan
} else {
    Write-Host "编译失败！错误代码: $LASTEXITCODE" -ForegroundColor Red
    exit $LASTEXITCODE
}
