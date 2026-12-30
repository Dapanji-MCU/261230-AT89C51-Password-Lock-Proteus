# 基于 AT89C51 的简易电子密码锁（Proteus 8.17 仿真）

4 位数字密码 + 4×4 矩阵键盘 + 三色 LED 与蜂鸣器，支持密码校验与修改，Proteus 仿真验证通过。

## 1. 运行环境

| 项 | 版本 / 参数 |
|---|---|
| 仿真 | Proteus 8.17（`.pdsprj` RELEASE 817） |
| 编译 | Keil uVision C51（MCS-51 工具链） |
| 主控 | AT89C51，晶振 11.0592 MHz |
| 串口 | 9600 bps，仅输出调试日志 |

## 2. 快速复现

1. 打开 `1 仿真文件/电子密码锁制作.pdsprj`
2. 给 AT89C51 载入 `2 code/电子密码锁代码/Objects/电子密码锁.hex`
3. 运行仿真，串口终端设为 9600 bps
4. 输入默认密码 `1234`，短按 `*` → 绿灯亮 2 s，串口输出 `Password Correct!`
5. 输错任意 4 位后短按 `*` → 黄灯常亮 + 蜂鸣器 5 声，约 1.5 s 后自动复位
6. 长按 `*` 约 1.5 s → 修改模式，输入两次一致的新密码即生效；`#` 随时清空

如需重新编译：Keil 打开 `2 code/电子密码锁代码/电子密码锁.uvproj`。

## 3. 功能一览

| 功能 | 实现 |
|---|---|
| 密码录入 | 4 位数字 `0`-`9`，默认 `1234`，串口以 `*` 掩码回显 |
| 确认 / 清空 | `*` 短按校验；`#` 任意状态清空并回到待输入 |
| 修改密码 | `*` 长按约 1.5 s 进入，新密码输入两次一致才写入 |
| 输入指示 | 红灯 500 ms 间隔闪烁 |
| 校验正确 | 绿灯亮 2 s，串口 `Password Correct!` |
| 校验错误 | 黄灯常亮 + 蜂鸣器 5 声短滴，1.5 s 后自动复位 |
| 修改指示 | 红/黄灯 300 ms 交替；成功绿灯闪 3 次，失败黄灯闪 3 次 |
| 按键音 | 任意有效按键 50 ms 短提示 |

`A`/`B`/`C`/`D` 键已映射但无功能绑定。

## 4. 硬件与引脚

- `P1^0` 红灯、`P1^1` 绿灯、`P1^2` 黄灯（共阳极，`0` 点亮）；`P1^3` 蜂鸣器（`1` 响）
- `P2` 接 4×4 矩阵键盘，行扫描 + `Key_Map[row][3-col]`
- Timer0：`TH0=0xFC`、`TL0=0x66`，1 ms 时基；Timer1：`TH1=TL1=0xFD`，9600 bps

## 5. 核心逻辑

8 状态状态机由 `SysState` 驱动，`Key_Scan()` 负责按键扫描与长短按识别：

```
IDLE → INPUT → CHECK → SUCCESS / FAIL → IDLE
'*' 长按 → MODIFY_1 → MODIFY_2 → MODIFY_SAVE → IDLE
'#' 任意状态 → ClearInput() → IDLE
```

校验由 `CheckPassword()` 完成，清零由 `ClearInput()` 完成，延时基于 Timer0 中断计数 `ms_count`。

## 6. 目录与说明

```
├── 1 仿真文件/电子密码锁制作.pdsprj      # Proteus 8.17 仿真工程
├── 2 code/电子密码锁代码/
│   ├── main.c / STARTUP.A51              # 源码与启动代码
│   ├── 电子密码锁.uvproj / .uvopt         # Keil C51 工程
│   └── Objects/电子密码锁.hex            # 可直接载入仿真
├── docs/                                 # 演示截图
├── LICENSE.md
└── README.md
```

- 局限：密码存于 RAM，掉电复位回 `1234`；仅做仿真，未做实物验证。
- 许可：源码 MIT；文档与仿真工程禁止转售，详见 `LICENSE.md`。
- 仓库：[GitHub](https://github.com/Dapanji-MCU/261230-AT89C51-Password-Lock-Proteus) ｜ [Gitee](https://gitee.com/dapanji-mcu/261230-at89-c51-password-lock-proteus)
