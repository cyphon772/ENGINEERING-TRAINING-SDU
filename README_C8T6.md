# 挖掘机免焊面包板主控固件使用与调试指南 — STM32F103C8T6 版 (README_C8T6.md)

本工程专为 **免焊双拼面包板 + 单块 `STM32F103C8T6` 核心板 + 2 块紫色 `D24A` (TB6612)** 方案全新生成与编写（目录：`excavator_c8t6_firmware/`），严格遵循 `hardware (simplified).md` 的全部引脚定义（已开启 `Serial Wire` 自动禁用 JTAG 释放 `PA15 / PB3 / PB4`），同时保留原有 `VET6` 工程（`excavator_firmware/`）互不干扰。

---

## 1. 模块化代码结构（一个元件/功能 = 一组 `.h` + `.c`）

所有手写模块位于 `excavator_c8t6_firmware/Modules/`：

| 模块文件 | 职责与对应硬件 |
| :--- | :--- |
| `tb6612_channel.h/.c` | 单路 TB6612FNG 底层驱动（18kHz PWM `-1000~+1000`、滑行/刹车、软件方向反转） |
| `track_motor.h/.c` | 左右履带 JGB37-520 (12V 60RPM)：左 `PA6 / PA2,PA3 / TIM2(PA0,PA1)`，右 `PA7 / PA4,PA5 / TIM1(PA8,PA9)` |
| `turret_motor.h/.c` | 云台 12V N20 倒插 + 双齿轮反向补偿：`PB0 / PA10,PA11`（俯视顺时针为正） |
| `linear_actuator.h/.c` | 3 路电动推杆（`IP60-12V-75mm-15S-W`）：A1 `PB1/PA12,PA15*`，A2 `PB6/PB3*,PB4*`，A3 `PB7/PB5,PB8` |
| `ps2_controller.h/.c` | 2.4GHz PS2 手柄软件 SPI：`PB10(DAT上拉) / PB11(CMD) / PB12(CS) / PB13(CLK)`，主动断连检测 |
| `oled_ssd1306.h/.c` | 4 针 I2C OLED 软件模拟 I2C：`PB15(SCL) / PB14(SDA)`，1024B 显存缓冲防闪烁 |
| `chassis_control.h/.c` | F1 风格九档加速度控制 + 左摇杆线性差速转向 / P 档原地自转 |
| `arm_control.h/.c` | 挖臂三推杆协同挖土/抬起程序 + 基于行程时间的软限位保护 |
| `excavator_ui.h/.c` | 80 年代复古质感 OLED 仪表盘（开机自检、闪屏、F1 挡位、参数同屏、P 档滚动警示） |
| `excavator_app.h/.c` | 顶层调度（50Hz 手柄与运动控制 + 10Hz 复古仪表盘刷新 + `PC13` LED 状态指示 + 电气安全急停） |
| `edf_fan.h/.c` | 独立供电航模涵道风扇（无刷电调 ESC，`PB9` 标准 50Hz `1000~2000µs` 信号，正挡位按油门联动加速） |
| `excavator_cmd.h/.c` | 统一结构化指令分发接口（预留给未来可选 `HC-05` 蓝牙扩展） |

---

## 2. PS2 手柄操控逻辑（仿《F1 25》手感）

| 手柄操作 | 功能说明 |
| :--- | :--- |
| **方块键 (Square)** | 升档（`-4 → -3 → -2 → -1 → P → 1 → 2 → 3 → 4`，单次按下升 1 档） |
| **叉号键 (Cross / X)** | 降档（`4 → 3 → 2 → 1 → P → -1 → -2 → -3 → -4`，单次按下降 1 档） |
| **RT (R2)** | 油门（非 P 档时按当前挡位【加速度梯度】线性增速至满速） |
| **LT (L2)** | 刹车（强力减速至 0；P 档下按下为双履带电子抱死驻车） |
| **左摇杆 X 轴** | **P 档**：左摆原地左转、右摆原地右转（左右履带等速反转）；**非 P 档**：行进间转向，内侧履带 = 原速 − 速度差，最低钳位为 `0` 不反转 |
| **右摇杆 X 轴** | 云台线性旋转（右摆 = 俯视顺时针，自动补偿倒插 N20 + 双齿轮反向使电机逆时针转；左摆 = 俯视逆时针） |
| **左十字键 下 (DOWN)** | **挖土程序**：A1(大臂) 缩短 + A2(小臂) 伸长 + A3(挖斗) 伸长 |
| **左十字键 上 (UP)** | **挖土后抬起程序**：A1(大臂) 伸长 + A2(小臂) 缩短 + A3(挖斗) 缩短 |

---

## 3. 核心可调参数速查表（均已在源码中用 `★` 标出）

### A. 挖臂三推杆联动参数（`excavator_c8t6_firmware/Modules/arm_control.h`）
以下参数同时实时显示在 OLED 右侧面板，方便边测边调：

| 宏名称 | 默认值 | 说明 |
| :--- | :---: | :--- |
| `ARM_DIG_SPEED_1 / 2 / 3` | `750 / 850 / 900` | 挖土程序（十字键下）A1 大臂 / A2 小臂 / A3 挖斗速度（`0~1000`） |
| `ARM_LIFT_SPEED_1 / 2 / 3` | `950 / 800 / 750` | 抬起程序（十字键上）A1 大臂 / A2 小臂 / A3 挖斗速度（`0~1000`） |
| `ARM_SOFT_LIMIT_ENABLE` | `1` | `1` = 启用软件估算行程限位；`0` = 完全依靠推杆内部自带硬件限位开关 |
| `ARM_LIMIT_MIN_1 / 2 / 3` | `5` (5%) | 三路推杆缩回软限位下限（`0~100%`） |
| `ARM_LIMIT_MAX_1 / 2 / 3` | `95` (95%) | 三路推杆伸出软限位上限（`0~100%`） |
| `ARM_FULL_STROKE_MS` | `15000` ms | 满行程估算时间（对应 `IP60-12V-75mm-15S-W`） |

### B. 底盘加速度梯度与转向参数（`excavator_c8t6_firmware/Modules/chassis_control.h`）
详见 `hardware (simplified).md` 第 7 节（`CHASSIS_ACCEL_STEP_G1~G4` 默认 `5 / 10 / 18 / 30`）。

### C. 航模涵道风扇（无刷电调 ESC）参数与接线（`Modules/edf_fan.h`）
* **引脚接线**：电调 3P 杜邦线中，**白/黄信号线 → `PB9`**，**黑/棕地线 → 公共 `GND`**（必须共地！），**中间红线 (`+5V BEC`) 悬空绝不接入**；电调粗线独立接航模电池。
* **四档转速梯度**：正挡位（`1 / 2 / 3 / 4`）按住油门 `RT` 时，默认对应 `EDF_THROTTLE_G1~G4 = 25% / 50% / 75% / 100%`（4 档直接满转速）；松油门 / 刹车 / P 档 / 倒挡 / 丢信号立即输出 `1000µs (0%)` 停转。

### D. 电机/推杆装车方向反转微调（无需拆改杜邦线！）
* 左/右履带：`excavator_c8t6_firmware/Modules/track_motor.h` → `TRACK_LEFT_INVERT_DIR` / `TRACK_RIGHT_INVERT_DIR`
* 云台 N20：`excavator_c8t6_firmware/Modules/turret_motor.h` → `TURRET_GEAR_INVERT`（默认 `1`）
* 云台最大转速：`excavator_c8t6_firmware/Modules/excavator_app.h` → `APP_TURRET_MAX_SPEED`（默认 `800`）
* 三路推杆：`excavator_c8t6_firmware/Modules/linear_actuator.h` → `ACTUATOR1/2/3_INVERT_DIR`
* PS2 死区与丢信号超时：`excavator_c8t6_firmware/Modules/ps2_controller.h` → `PS2_STICK_DEADZONE` (`14`)、`PS2_SIGNAL_LOST_TIMEOUT_MS` (`350ms`)

---

## 4. 电气安全流程与 80 年代复古 OLED 说明

1. **上电启动**：拨动电源开关上电后，屏幕显示复古界面 `EXCAVATOR C8T6-86` + `> STARTING UP`，检测 TIM1~4 动力与编码器通道就绪，同时轮询 PS2 手柄信号（未打开手柄前板载 `PC13` LED 闪烁）。
2. **自检通过**：收到 PS2 有效握手后，OLED 硬件反显闪屏一次，显示 `RUN AS USUAL, STANDING BY`，随后自动转入默认 **`P` 档**，`PC13` LED 常亮。
3. **主界面同屏显示**：左侧大框为 F1 挡位与当前加速度步进值 `A:xx`；右侧为 `ARM` 状态及三路推杆速度/行程/软限位；底部在 **`P` 档下滚动显示 `On duty, don't get close`**，非 P 档显示实时油门/刹车速度条。
4. **主动丢信号保护**：PS2 断连超过 `350ms`，立即切断全部 6 路输出，`PC13` 快闪，屏幕闪烁 `!! SIGNAL LOST !!`；恢复连接后自动安全复位至 **`P` 档**。

---

## 5. 编译与 ST-Link 烧录方法

### 一键重新编译（PowerShell）
修改任何参数后运行以下命令，产物位于 `excavator_c8t6_firmware/build/`（`excavator_c8t6_firmware.hex` / `.bin` / `.elf`）：

```powershell
& "E:\STM32\STM32CubeIDE_1.19.0\STM32CubeIDE\plugins\com.st.stm32cube.ide.mcu.externaltools.make.win32_2.2.0.202409170845\tools\bin\make.exe" -C "F:\self\excavator_c8t6_firmware" -j8 GCC_PATH="E:/STM32/STM32CubeIDE_1.19.0/STM32CubeIDE/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.13.3.rel1.win32_1.0.0.202411081344/tools/bin"
```

### ST-Link 烧录要点
1. 确认 C8T6 核心板黄色跳线帽 `BOOT0 = 0`、`BOOT1 = 0`。
2. 接好顶部 4 针 SWD 口（`SWDIO / SWCLK / GND / 3V3`）到 ST-Link。
3. 使用 **STM32CubeProgrammer** 或 **ST-Link Utility** 打开 `excavator_c8t6_firmware/build/excavator_c8t6_firmware.hex` 点击烧录即可（固件仅占 `16.2 KB / 64 KB Flash`、`3.5 KB / 20 KB RAM`）。
