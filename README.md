# 挖掘机主控固件操作与参数调试指南 (README.md)

本工程基于 **STM32F103VET6**（STM32CubeMX + HAL 库 + `arm-none-eabi-gcc`）开发，采用**高度模块化 C 语言架构**（一个硬件元件/功能模块对应一组 `.h` / `.c` 文件），位于 `excavator_firmware/Modules/` 目录下。

---

## 1. 模块文件总览

| 模块文件 | 功能说明 |
| :--- | :--- |
| `tb6612_channel.h/.c` | 单路 TB6612FNG 底层驱动（PWM 占空比 `-1000~+1000`、方向反转、滑行/刹车） |
| `track_motor.h/.c` | 2 × 威恒传动 JGB37-520 (12V 60RPM) 履带电机 + TIM1/TIM2 硬件正交编码器 |
| `turret_motor.h/.c` | 12V N20 云台旋转电机（内置双齿轮反向补偿，俯视顺时针为正） |
| `linear_actuator.h/.c` | 3 路电动推杆（IP60-12V-75mm-15S-W）底层独立驱动 |
| `ps2_controller.h/.c` | 2.4GHz 无线 PS2 手柄软件 SPI 驱动 + 主动断连检测（`SIGNAL LOST`） |
| `oled_ssd1306.h/.c` | 0.96 寸 128×64 OLED 软件 I2C 驱动 + 显存缓冲 + 复古点阵字库 |
| `chassis_control.h/.c` | F1 风格九档加速度控制 + 左摇杆线性差速转向 / P 档原地自转 |
| `arm_control.h/.c` | 挖臂三推杆协同挖土/抬起程序 + 软限位行程估算 |
| `excavator_ui.h/.c` | 80 年代复古质感 OLED 仪表盘（开机自检、闪屏、F1 挡位、参数同屏、P 档滚动警示） |
| `excavator_app.h/.c` | 顶层调度（50Hz 控制循环 + 10Hz 屏幕刷新 + 电气安全自检与断连保护） |
| `excavator_cmd.h/.c` | USB 串口（USART1）/ HC-05 蓝牙（USART2）中断接收与调试命令接口 |

---

## 2. PS2 手柄操作说明

| 手柄按键 / 摇杆 | 控制功能 |
| :--- | :--- |
| **方块键 (Square)** | 升档（`-4 → -3 → -2 → -1 → P → 1 → 2 → 3 → 4`，单次按压升 1 档） |
| **叉号键 (Cross / X)** | 降档（`4 → 3 → 2 → 1 → P → -1 → -2 → -3 → -4`，单次按压降 1 档） |
| **RT 键 (R2)** | 油门（非 P 档下按当前档位加速度力度逐步加速） |
| **LT 键 (L2)** | 刹车（强力减速至 0；P 档下按下为电子抱死驻车） |
| **左摇杆 X 轴** | **P 档**：原地左转/右转（左右履带反向等速）；**非 P 档**：行进间线性降速差转向（内侧履带最低为 0 不反转） |
| **右摇杆 X 轴** | 云台线性旋转（向右摆 = 俯视顺时针转，N20 电机自动逆时针转；向左摆 = 俯视逆时针转） |
| **左十字键 下 (DOWN)** | **挖土程序**：大臂推杆(A1)缩短 + 小臂推杆(A2)伸长 + 挖斗推杆(A3)伸长 |
| **左十字键 上 (UP)** | **挖土后抬起程序**：大臂推杆(A1)伸长 + 小臂推杆(A2)缩短 + 挖斗推杆(A3)缩短 |

---

## 3. 挖臂三推杆联动参数表（重点调试区）

所有挖臂程序参数集中定义在 **`excavator_firmware/Modules/arm_control.h`**（第 34~68 行），并且会**实时显示在 OLED 屏幕右侧**，方便边看屏幕边实测微调：

| 参数宏 | 默认值 | 含义与调试建议 |
| :--- | :--- | :--- |
| `ARM_DIG_SPEED_1` | `750` (75%) | **挖土程序** 大臂 (A1) 缩短下摆速度（略慢防砸地） |
| `ARM_DIG_SPEED_2` | `850` (85%) | **挖土程序** 小臂 (A2) 伸长收拢速度 |
| `ARM_DIG_SPEED_3` | `900` (90%) | **挖土程序** 挖斗 (A3) 伸长切土速度（给足推力） |
| `ARM_LIFT_SPEED_1` | `950` (95%) | **抬起程序** 大臂 (A1) 伸长抬升速度（满斗负载最大，给足推力） |
| `ARM_LIFT_SPEED_2` | `800` (80%) | **抬起程序** 小臂 (A2) 缩短展开速度 |
| `ARM_LIFT_SPEED_3` | `750` (75%) | **抬起程序** 挖斗 (A3) 缩短复位速度 |
| `ARM_SOFT_LIMIT_ENABLE` | `1` | 软件行程限位开关（`1`=启用，`0`=完全依赖推杆内部自带硬件限位开关） |
| `ARM_LIMIT_MIN_1 / 2 / 3` | `5` (5%) | 三路推杆缩回软限位下限（`0~100%`） |
| `ARM_LIMIT_MAX_1 / 2 / 3` | `95` (95%) | 三路推杆伸出软限位上限（`0~100%`） |
| `ARM_FULL_STROKE_MS` | `15000` ms | 推杆全行程估算时间（对应 `IP60-12V-75mm-15S-W` 的 15 秒行程） |

> **方向反转微调**：如果装车测试发现某根推杆伸缩方向与预期相反，无需改接线，直接修改 `excavator_firmware/Modules/linear_actuator.h` 中的 `ACTUATOR1_INVERT_DIR` / `ACTUATOR2_INVERT_DIR` / `ACTUATOR3_INVERT_DIR`（`0` 改 `1`）。

---

## 4. 其他常用微调参数速查

* **底盘九档加速度梯度与转向参数**：`excavator_firmware/Modules/chassis_control.h`（详见 `hardware.md` 第 5 节）
* **左右履带方向反转**：`excavator_firmware/Modules/track_motor.h`（`TRACK_LEFT_INVERT_DIR` / `TRACK_RIGHT_INVERT_DIR`）
* **云台最大转速与双齿轮反向补偿**：
  * 最大转速：`excavator_firmware/Modules/excavator_app.h` → `APP_TURRET_MAX_SPEED`（默认 `800`）
  * 双齿轮反向：`excavator_firmware/Modules/turret_motor.h` → `TURRET_GEAR_INVERT`（默认 `1`）
* **PS2 摇杆死区与断连超时**：`excavator_firmware/Modules/ps2_controller.h` → `PS2_STICK_DEADZONE`（默认 `14`）、`PS2_SIGNAL_LOST_TIMEOUT_MS`（默认 `350ms`）

---

## 5. 电气安全与 80 年代复古 OLED 显示说明

1. **开机启动**：拨动船型开关上电后，屏幕立即显示复古终端界面 `STARTING UP` 并检测所有动力通道及 PS2 手柄握手信号（未打开手柄前板载 `PC13` LED 闪烁提示等待手柄）。
2. **自检通过**：收到 PS2 有效信号后，屏幕硬件反显闪烁一次，显示 `RUN AS USUAL, STANDING BY`，随后自动进入默认 **`P` 档**。
3. **主仪表盘同屏布局**：
   * 左侧大框：F1 赛车风格大号挡位（`P`、`1~4`、`-1~-4`）+ 当前加速度步进值 `A:xx`；
   * 右侧面板：`ARM:IDL/DIG/LFT` + 软限位范围 + `1/2/3` 号推杆 `挖土%/抬起% 当前估算行程%` + 底盘/云台实时速度；
   * 底部状态栏：**`P` 档时滚动显示 `On duty, don't get close`**；非 `P` 档时显示 `THR / BRK / CST` 与速度条。
4. **信号丢失失控保护 (Failsafe)**：若 PS2 手柄关机或超出距离超过 `350ms`，系统立刻切断全部 6 路电机/推杆输出，并闪烁显示 `!! SIGNAL LOST !!`；信号恢复后自动安全复位回 **`P` 档**，防止车辆突然窜动。

---

## 6. 一键重新编译命令（PowerShell）

修改任意参数后，运行以下命令即可重新生成 `.hex` / `.bin` / `.elf`（输出在 `excavator_firmware/build/`）：

```powershell
& "E:\STM32\STM32CubeIDE_1.19.0\STM32CubeIDE\plugins\com.st.stm32cube.ide.mcu.externaltools.make.win32_2.2.0.202409170845\tools\bin\make.exe" -C "F:\self\excavator_firmware" -j8 GCC_PATH="E:/STM32/STM32CubeIDE_1.19.0/STM32CubeIDE/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.13.3.rel1.win32_1.0.0.202411081344/tools/bin"
```
