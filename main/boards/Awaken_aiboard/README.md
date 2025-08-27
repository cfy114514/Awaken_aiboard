# Awaken_aiboard 开发板

这是基于 DOIT ESP32S3 EYE 6824 的自定义开发板配置，专门优化为音频AI设备。

## 硬件特性

- **处理器**: ESP32-S3 (双核 Xtensa LX7，主频 240MHz)
- **内存**: 8MB PSRAM + 8MB Flash
- **音频编解码器**: VB6824
- **连接方式**: WiFi 802.11 b/g/n
- **按键**: Boot 按键 (GPIO 0)
- **LED**: 内置 LED (GPIO 7)
- **电源管理**: 支持省电模式

## 软件特性

- ✅ **开机按钮保护**: 5秒保护期，防止误触进入配网模式
- ✅ **自动唤醒**: 首次进入空闲状态时自动唤醒AI助手
- ✅ **音频处理**: 支持 Opus 编码/解码
- ✅ **语音唤醒**: 支持"你好小智"唤醒词
- ✅ **WiFi配网**: 支持按键快速配网
- ✅ **OTA升级**: 支持空中固件升级
- ❌ **LCD显示**: 已禁用以节省资源

## 引脚配置

| 功能 | GPIO |
|------|------|
| 音频编解码器 TX | 17 |
| 音频编解码器 RX | 18 |
| Boot 按键 | 0 |
| 内置 LED | 7 |
| 睡眠控制 | 9 |

## 编译和烧录

### 使用批处理脚本 (推荐)
```bash
# Windows
build_awaken_aiboard.bat

# PowerShell
.\build_awaken_aiboard.ps1
```

### 手动编译
```bash
# 设置目标芯片
idf.py set-target esp32s3

# 使用板子配置进行编译
idf.py -C main/boards/Awaken_aiboard build

# 烧录固件
idf.py flash monitor
```

## 按键操作

- **单击**: 切换聊天状态
- **双击**: 进入OTA升级模式 (仅在开机20秒内有效)
- **长按3次**: 重新进入WiFi配网模式
- **语音"开始配网"**: 重新进入WiFi配网模式

## 配置选项

在 `sdkconfig.defaults.board` 中可以配置：

- `CONFIG_AWAKEN_AIBOARD_DISABLE_LCD=y`: 禁用LCD显示功能 (默认启用)
- `CONFIG_USE_EYE_STYLE_VB6824=y`: 启用VB6824音频处理
- `CONFIG_VB6824_OTA_SUPPORT=y`: 启用OTA升级支持

## 注意事项

1. 此板子配置已禁用LCD显示功能，专注于音频AI应用
2. 开机后有5秒按钮保护期，避免误操作
3. 首次启动会自动唤醒AI助手进行欢迎交互
4. 支持节能模式，长时间不使用会自动进入低功耗状态

## 故障排除

如果遇到编译错误，请检查：
1. ESP-IDF 环境是否正确安装
2. 目标芯片是否设置为 esp32s3
3. 板子配置文件是否正确加载

如果设备无法启动，请检查：
1. 烧录是否成功
2. 串口连接是否正常
3. 引脚配置是否与硬件匹配
