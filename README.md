# MCU 串口调试助手

一个基于 Qt Widgets 和 Qt SerialPort 的 MCU 串口调试工具。

## 功能

- 自动枚举串口，支持刷新设备列表
- 支持常见波特率、数据位、校验位、停止位和流控配置
- 支持文本接收、HEX 接收显示
- 支持文本发送、HEX 发送
- 支持发送内容追加 `\r\n`
- 支持定时发送
- 支持接收/发送日志带时间戳

## 编译

本工程使用 qmake，已在 Qt 5.14.2 MinGW 环境下验证通过。

```powershell
qmake mcu_serial_assistant.pro
mingw32-make -j4
```

生成文件：

```text
release\McuSerialAssistant.exe
```

## HEX 发送格式

HEX 模式下可输入空格或换行分隔的数据：

```text
01 03 00 00 00 02 C4 0B
```

也支持 `0x` 前缀：

```text
0x01 0x03 0x00 0x00
```

## 独立部署

如果需要拷贝到没有 Qt 环境的电脑上运行，可使用 Qt 自带的 `windeployqt`：

```powershell
windeployqt release\McuSerialAssistant.exe
```
