@echo off
echo 开始编译 Awaken_aiboard...

rem 设置环境变量
set BOARD_TYPE=Awaken_aiboard

rem 清理旧的构建文件
if exist build (
    echo 清理旧的构建文件...
    rmdir /s /q build
)

rem 设置配置
echo 设置构建配置...
idf.py set-target esp32s3

rem 使用板子特定的配置进行编译
echo 配置项目...
idf.py -C main/boards/Awaken_aiboard reconfigure

rem 编译项目
echo 开始编译...
idf.py build

if %errorlevel% equ 0 (
    echo 编译成功！
    echo 固件位置: build\xiaozhi.bin
    echo 使用以下命令烧录:
    echo idf.py flash monitor
) else (
    echo 编译失败！错误代码: %errorlevel%
    pause
    exit /b %errorlevel%
)

pause
