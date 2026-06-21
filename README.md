# FreeRTOS 内核单任务实现 — SRAM 静态内存分配

> **项目规范名称**：`02_FreeRTOS_创建单任务_SRAM静态内存`
>
> **说明**：当前目录名因文件被占用未能自动重命名，建议手动将文件夹重命名为 `02_FreeRTOS_创建单任务_SRAM静态内存`，以符合项目命名规范（章节号 + 框架名 + 功能描述 + 内存方式，使用下划线分隔，便于管理和检索）。

---

## 一、项目与教程章节对应关系

| 项目 | 内容 |
|------|------|
| **教程书籍** | 《FreeRTOS 内核实现与应用开发实战指南》 |
| **对应章节** | 第 14 章第 2 节 — "创建单任务 — SRAM 静态内存" |
| **项目编号** | 实验项目 02 |
| **核心主题** | FreeRTOS 任务管理 · 静态内存分配方式（`xTaskCreateStatic()`） |
| **教学目标** | 掌握基于静态内存分配的 FreeRTOS 任务创建方法，理解任务堆栈、TCB、空闲任务及定时器任务的内存分配机制 |

### 14.2 节关键知识点对应清单

| 教程知识点 | 本项目对应实现 | 文件位置 |
|-----------|----------------|---------|
| 静态任务创建函数 `xTaskCreateStatic()` | 用于创建 `AppTaskCreate` 和 `LED_Task` | `User/main.c:84-90, 108-114` |
| 任务堆栈（StackType_t 静态数组） | `LED_Task_Stack[128]`、`AppTaskCreate_Stack[128]` | `User/main.c:44-46` |
| 任务控制块（StaticTask_t） | `LED_Task_TCB`、`AppTaskCreate_TCB` | `User/main.c:49-51` |
| 启动调度器 `vTaskStartScheduler()` | 创建空闲任务 + 定时器任务，启动调度 | `User/main.c:93` |
| `vApplicationGetIdleTaskMemory()` 回调 | 提供空闲任务的 TCB 和堆栈内存 | `User/main.c:172-179` |
| `vApplicationGetTimerTaskMemory()` 回调 | 提供定时器任务的 TCB 和堆栈内存 | `User/main.c:192-199` |
| `configSUPPORT_STATIC_ALLOCATION` 宏 | 在配置文件中置 1，启用静态分配支持 | `User/FreeRTOSConfig.h:105` |

---

## 二、硬件环境说明

### 开发板信息

| 项目 | 规格 |
|------|------|
| **开发板型号** | 江协科技 STM32 开发板 |
| **主控芯片** | STM32F103C8 / STM32F103ZET6（Cortex-M3 内核） |
| **CPU 主频** | 72 MHz |
| **SRAM 容量** | 20 KB / 64 KB |
| **Flash 容量** | 128 KB / 512 KB |
| **板载外设** | LED、按键、OLED 显示屏、USB 串口 |
| **调试接口** | J-Link / ST-Link（支持 SWD / JTAG） |

### 硬件资源占用

| 硬件资源 | 功能 | 引脚 |
|----------|------|------|
| **LED1** | 任务运行指示，周期性闪烁 | PB5 / PC13（根据开发板版本） |
| **USART1** | 串口调试输出（波特率 115200，8-N-1） | PA9(TX)、PA10(RX) |
| **SysTick** | FreeRTOS 系统滴答定时器（1ms/次） | — |
| **SRAM** | 任务堆栈、TCB 静态分配区 | 0x20000000 起始 |

### 开发环境

| 项目 | 内容 |
|------|------|
| **IDE** | Keil MDK5（μVision5） |
| **编译器** | ARMCC（RVDS） |
| **下载器** | J-Link / ST-Link V2 |
| **串口助手** | 任意串口调试工具（波特率 115200） |
| **FreeRTOS 版本** | V9.0.0+ |
| **STM32 标准库** | V3.5.0 |

---

## 三、项目核心功能与实现要点

### 系统架构

```
┌─────────────────────────────────────┐
│        用户任务层 (User Tasks)        │
│  ┌─────────────┐  ┌──────────────┐  │
│  │ AppTaskCreate│  │  LED_Task    │  │
│  │ (创建LED任务) │  │ (LED闪烁)    │  │
│  └─────────────┘  └──────────────┘  │
├─────────────────────────────────────┤
│         FreeRTOS 内核层               │
│  任务调度器 · 链表管理 · 内存管理      │
│  空闲任务(Idle) · 定时器任务(Timer)   │
├─────────────────────────────────────┤
│         硬件驱动层 (Hardware)         │
│  LED · 按键 · OLED · 串口 · 延时      │
├─────────────────────────────────────┤
│    STM32 标准外设库 (Libraries)       │
├─────────────────────────────────────┤
│      Cortex-M3 硬件平台（江协科技）    │
└─────────────────────────────────────┘
```

### 核心功能流程

1. **板级初始化（BSP_Init）**
   - 设置 NVIC 优先级分组为 4（全抢占优先级）
   - 初始化 LED 硬件（GPIO 时钟使能 + 引脚配置）
   - 初始化 USART1 串口（115200 波特率，用于调试输出）

2. **AppTaskCreate 任务（优先级 3）**
   - 系统启动后运行的第一个用户任务
   - 负责创建 `LED_Task` 任务（采用静态内存分配）
   - 创建完成后调用 `vTaskDelete(NULL)` 删除自身，释放执行权

3. **LED_Task 任务（优先级 4）**
   - LED1 周期性闪烁（亮 500ms，灭 500ms）
   - 每次状态切换时通过串口打印运行状态日志
   - 使用 `vTaskDelay(500)` 实现阻塞式精确延时（不占用 CPU）

4. **空闲任务与定时器任务（系统任务，静态分配）**
   - 当 `configSUPPORT_STATIC_ALLOCATION = 1` 时，这两个系统任务的内存必须由用户提供
   - 通过实现 `vApplicationGetIdleTaskMemory()` 提供空闲任务的 TCB 和堆栈
   - 通过实现 `vApplicationGetTimerTaskMemory()` 提供定时器任务的 TCB 和堆栈

### 静态内存分配的核心实现要点

**关键点 1：任务堆栈与 TCB 必须在编译时静态分配**

```c
// 任务堆栈（单位：word，1 word = 4 bytes）
static StackType_t AppTaskCreate_Stack[128];   // 128 * 4 = 512 bytes
static StackType_t LED_Task_Stack[128];         // 128 * 4 = 512 bytes

// 任务控制块（TCB）
static StaticTask_t AppTaskCreate_TCB;
static StaticTask_t LED_Task_TCB;
```

**关键点 2：使用 `xTaskCreateStatic()` 创建任务**

```c
LED_Task_Handle = xTaskCreateStatic(
    (TaskFunction_t)LED_Task,   // 任务函数指针
    (const char*)"LED_Task",    // 任务名称（调试用，最大 16 字符）
    (uint32_t)128,              // 堆栈大小（单位：word）
    (void*)NULL,                // 传递给任务的参数
    (UBaseType_t)4,             // 任务优先级（数值越大优先级越高）
    (StackType_t*)LED_Task_Stack,  // 堆栈起始地址
    (StaticTask_t*)&LED_Task_TCB   // TCB 地址
);
```

**关键点 3：必须实现两个静态内存回调函数**

```c
// 为空闲任务提供内存
void vApplicationGetIdleTaskMemory(
    StaticTask_t **ppxIdleTaskTCBBuffer,
    StackType_t **ppxIdleTaskStackBuffer,
    uint32_t *pulIdleTaskStackSize
) {
    *ppxIdleTaskTCBBuffer = &Idle_Task_TCB;
    *ppxIdleTaskStackBuffer = Idle_Task_Stack;
    *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
}

// 为定时器任务提供内存（当 configUSE_TIMERS = 1 时需要）
void vApplicationGetTimerTaskMemory(
    StaticTask_t **ppxTimerTaskTCBBuffer,
    StackType_t **ppxTimerTaskStackBuffer,
    uint32_t *pulTimerTaskStackSize
) {
    *ppxTimerTaskTCBBuffer = &Timer_Task_TCB;
    *ppxTimerTaskStackBuffer = Timer_Task_Stack;
    *pulTimerTaskStackSize = configTIMER_TASK_STACK_DEPTH;
}
```

### FreeRTOS 配置文件关键宏

`User/FreeRTOSConfig.h` 中的核心配置：

| 宏定义 | 值 | 说明 |
|--------|-----|------|
| `configSUPPORT_STATIC_ALLOCATION` | **1** | **启用静态内存分配（本项目核心配置）** |
| `configSUPPORT_DYNAMIC_ALLOCATION` | 1 | 同时支持动态内存分配 |
| `configUSE_PREEMPTION` | 1 | 启用抢占式调度器 |
| `configTICK_RATE_HZ` | 1000 | 系统滴答频率 = 1000 Hz（1 ms/次） |
| `configMAX_PRIORITIES` | 32 | 最大支持 32 级优先级 |
| `configMINIMAL_STACK_SIZE` | 128 | 空闲任务最小堆栈 = 128 words |
| `configUSE_TIMERS` | 1 | 启用软件定时器 |
| `configTIMER_TASK_PRIORITY` | 31 | 定时器任务优先级 = 最高优先级 - 1 |
| `configTIMER_TASK_STACK_DEPTH` | 256 | 定时器任务堆栈 = 2 * 最小堆栈 |
| `configTOTAL_HEAP_SIZE` | 36*1024 | 动态堆大小 = 36 KB（用于动态分配） |
| `configPRIO_BITS` | 4 | Cortex-M3 使用 4 位优先级（共 16 级） |

### 静态 vs 动态内存分配对比

| 特性 | 静态分配（本项目） | 动态分配 |
|------|-------------------|---------|
| **创建函数** | `xTaskCreateStatic()` | `xTaskCreate()` |
| **内存来源** | 用户定义的全局数组（位于 .bss 段） | FreeRTOS 管理的 heap（`heap_x.c`） |
| **分配时机** | 编译时确定，链接时分配 | 运行时调用 `pvPortMalloc()` 分配 |
| **释放方式** | 静态内存不支持释放 | `vTaskDelete()` 可调用 `vPortFree()` 释放 |
| **内存碎片** | 无碎片问题 | 频繁创建/删除可能产生碎片 |
| **确定性** | 完全确定，不会失败 | 运行时可能因 heap 不足而失败 |
| **适用场景** | 资源紧张、高可靠性嵌入式系统 | 需要灵活创建/删除任务的场景 |

---

## 四、编译与烧录步骤

### 步骤 1：打开 Keil 工程

1. 启动 **Keil MDK5**（μVision5）
2. 菜单选择 **Project → Open Project...**
3. 导航至项目目录，选择 `Project/Project.uvprojx` 文件并打开

### 步骤 2：编译工程

| 方法 | 操作 |
|------|------|
| **快捷键** | 按 **F7** 编译当前目标 |
| **工具栏** | 点击工具栏中的 **Build** 按钮（🛠） |
| **菜单** | **Project → Build target** |

编译完成后，查看 Build Output 窗口，确认：
- 无错误（0 Error(s)）
- 警告可忽略（如无功能性问题）
- 显示 Program Size（Code + RO Data + RW Data + ZI Data）

### 步骤 3：配置下载器（首次使用需配置）

1. 点击工具栏的 **魔法棒图标**（Options for Target），或按 **Alt+F7**
2. 切换到 **Debug** 标签页
3. 选择你的下载器：
   - **J-Link / J-Trace**：使用 J-Link 调试器
   - **ST-Link Debugger**：使用 ST-Link 调试器
4. 点击 **Settings**，确认能识别到目标芯片（SW Device 显示 Cortex-M3）
5. 切换到 **Flash Download** 标签页
6. 确认已添加正确的 Flash 编程算法（STM32F10x 128KB / 512KB）
7. 勾选 **Reset and Run**（可选，下载后自动运行）
8. 点击 **OK** 保存设置

### 步骤 4：下载程序到开发板

1. 通过 USB 线连接 **江协科技 STM32 开发板** 到电脑
2. 连接 **J-Link / ST-Link** 调试器到开发板的 SWD 接口
3. 确保开发板供电正常（电源指示灯亮起）

| 方法 | 操作 |
|------|------|
| **快捷键** | 按 **F8** 下载程序 |
| **工具栏** | 点击 **Download** 按钮（⬇） |
| **菜单** | **Flash → Download** |

下载成功后，Build Output 窗口将显示：
```
Flash Programming Done!
```

### 步骤 5：复位并运行

1. 按开发板上的 **RESET 按键**，或点击 Keil 中的复位按钮
2. 观察开发板上的 LED1，应开始以 500ms 间隔闪烁
3. 打开串口调试助手，配置参数并连接：
   - 串口号：选择开发板对应的 COM 口
   - 波特率：**115200**
   - 数据位：**8**
   - 校验位：**None**
   - 停止位：**1**

### 预期运行结果

**LED 现象**：
- LED1 以 **500ms 亮 → 500ms 灭** 的周期持续闪烁

**串口输出**：
```
This is an STM32 FreeRTOS static task creation demo!
LED_Task created successfully!
led1_task running,LED1_ON
led1_task running,LED1_OFF
led1_task running,LED1_ON
led1_task running,LED1_OFF
...
```

---

## 五、已知问题与注意事项

### 1. 关于项目文件夹名称

> ⚠️ **当前状态**：原文件夹名称为 `02FreeRTOS_mode创建单任务—SRAM静态内存`，建议重命名为 `02_FreeRTOS_创建单任务_SRAM静态内存`。
>
> **手动重命名步骤**：
> 1. 关闭 Keil（如工程已打开）
> 2. 关闭 IDE 中的相关文件
> 3. 在资源管理器中右键文件夹 → 重命名，或按 **F2**
> 4. 输入新名称 `02_FreeRTOS_创建单任务_SRAM静态内存`
> 5. 重新打开 `Project/Project.uvprojx` 工程文件

### 2. 任务堆栈大小设置

- **问题**：堆栈设置过小会导致堆栈溢出（Stack Overflow），表现为程序异常、死机
- **建议**：
  - 初学者建议堆栈大小 ≥ 128 words（512 bytes）
  - 包含函数调用、局部变量较多的任务应适当增大
  - 可启用 `configCHECK_FOR_STACK_OVERFLOW = 2` 进行堆栈溢出检测（当前工程为 0，建议开启学习）
- **检测方法**：启用堆栈溢出检测后，若堆栈溢出将触发钩子函数

### 3. 静态内存回调函数不可遗漏

- **问题**：当 `configSUPPORT_STATIC_ALLOCATION = 1` 时，若未实现 `vApplicationGetIdleTaskMemory()`，编译会报错
- **注意**：本项目中这两个函数已在 `User/main.c:172-199` 正确实现，请勿删除
- **扩展**：如启用更多使用静态内存的内核功能，可能需要实现更多类似回调

### 4. 任务优先级配置

- **规则**：FreeRTOS 中优先级数值越大，优先级越高（与传统 RTOS 如 uC/OS 相反）
- **空闲任务**：优先级固定为 0（最低），切勿创建优先级为 0 的用户任务，除非理解其影响
- **定时器任务**：建议设为较高优先级（本工程设为 31），确保定时器回调及时执行
- **建议**：合理分配优先级，避免所有任务挤在同一优先级

### 5. 中断优先级分组

- **当前配置**：`NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4)` — 4 位全用于抢占优先级
- **注意**：优先级分组**只应设置一次**，在 `BSP_Init()` 中已正确设置
- **常见错误**：在其他外设初始化代码中再次调用分组函数会导致中断优先级混乱

### 6. 串口输出中文乱码

- **问题**：串口调试助手接收到的中文显示为乱码
- **原因**：Keil 编辑器的编码设置与串口助手的编码不一致
- **解决**：
  - Keil 中设置：**Edit → Configuration → Editor → Encoding** 选择 `UTF-8`
  - 串口助手中设置：选择 **UTF-8** 编码显示

### 7. FreeRTOSConfig.h 中的注释乱码

- **已知问题**：当前 `User/FreeRTOSConfig.h` 文件中的中文注释存在编码问题，显示为乱码字符
- **影响**：不影响编译和运行，仅影响代码可读性
- **建议**：如需阅读配置注释，可参考 README.md 中的配置说明表，或手动将文件编码转换为 UTF-8

### 8. 调试器连接失败

| 问题表现 | 可能原因 | 解决方法 |
|---------|---------|---------|
| Keil 提示 "No SW Device" | 开发板未供电 | 检查 USB 供电线是否接好 |
| | 调试器未连接 | 检查 J-Link/ST-Link 与开发板的连接 |
| | 引脚连接错误 | 确认 SWDIO/SWCLK/GND/VCC 引脚正确 |
| "Flash Download Failed" | Flash 写保护 | 使用 ST-Link Utility 解除写保护 |
| | 芯片型号不匹配 | 在 Options → Utilities 中选择正确的 Flash 算法 |

### 9. 关于 heap_x.c 的选择

| 文件 | 分配策略 | 适用场景 |
|------|---------|---------|
| `heap_1.c` | 仅分配，不释放 | 不删除任务/队列的简单应用 |
| `heap_2.c` | 支持分配和释放，但不合并相邻空闲块 | 任务大小固定，无碎片风险 |
| `heap_3.c` | 使用标准库 `malloc()`/`free()` | 需与标准库配合 |
| **`heap_4.c`** | **支持分配释放，合并相邻空闲块** | **推荐（本工程默认使用）** |
| `heap_5.c` | 支持跨多个内存段分配 | 有外部 SRAM 需管理时 |

当前工程使用 `FreeRTOS/port/MemMang/heap_4.c`，这是最灵活且推荐的内存管理方案。虽然本项目核心采用静态分配，但 heap_4 可为动态分配功能提供支持。

### 10. 编译后 Program Size 解读

```
    Code (inc. data)   RO Data    RW Data    ZI Data      Debug
   xxxxxxxx   xxxxxxxx   xxxxxxxx   xxxxxxxx   xxxxxxxx   xxxxxxxx
```

| 字段 | 含义 | 存储位置 |
|------|------|---------|
| **Code** | 程序代码（指令） | Flash |
| **RO Data** | 只读常量（字符串、const 变量） | Flash |
| **RW Data** | 已初始化的全局/静态变量 | Flash（初值）→ SRAM（运行时） |
| **ZI Data** | 未初始化的全局/静态变量（含本项目静态分配的堆栈） | SRAM |

---

## 六、项目目录结构与关键文件

```
02_FreeRTOS_创建单任务_SRAM静态内存/
│
├── FreeRTOS/                      # FreeRTOS 内核源码（官方原版）
│   ├── include/                   # 头文件目录
│   │   ├── FreeRTOS.h             # 主头文件（所有 FreeRTOS 应用必须包含）
│   │   ├── task.h                 # 任务管理 API（xTaskCreateStatic、vTaskDelay 等）
│   │   ├── list.h                 # 链表实现（内核调度核心数据结构）
│   │   ├── queue.h                # 消息队列 API（任务间通信）
│   │   ├── semphr.h               # 信号量 API（互斥锁、二值信号量等）
│   │   ├── timers.h               # 软件定时器 API
│   │   ├── event_groups.h         # 事件组 API
│   │   ├── croutine.h             # 协程 API（已不推荐新设计使用）
│   │   ├── portable.h             # 移植层接口定义
│   │   ├── projdefs.h             # 项目通用定义
│   │   └── StackMacros.h          # 堆栈操作宏
│   │
│   ├── port/                      # 移植层代码（与硬件/编译器相关）
│   │   ├── MemMang/               # 内存管理方案
│   │   │   ├── heap_1.c ~ heap_5.c  # 5 种不同策略的堆实现
│   │   │   └── ReadMe.url         # 官方文档链接
│   │   │
│   │   └── RVDS/                  # RVDS/Keil 编译器适配
│   │       ├── ARM_CM3/           # Cortex-M3 移植（本工程使用）
│   │       │   ├── port.c         # 移植层 C 代码（PendSV、SysTick 等）
│   │       │   └── portmacro.h    # 移植层宏定义（数据类型、临界段等）
│   │       ├── ARM_CM0/           # Cortex-M0 移植
│   │       ├── ARM_CM4F/          # Cortex-M4F 移植（带 FPU）
│   │       └── ...
│   │
│   └── src/                       # FreeRTOS 核心源码（与硬件无关）
│       ├── tasks.c                # 任务管理核心实现（最重要的文件）
│       ├── list.c                 # 链表实现（调度器依赖）
│       ├── queue.c                # 队列实现（信号量也依赖此文件）
│       ├── timers.c               # 软件定时器实现
│       ├── event_groups.c         # 事件组实现
│       ├── croutine.c             # 协程实现
│       └── readme.txt             # 源码说明
│
├── Hardware/                      # 板载硬件驱动（用户编写）
│   ├── LED.c / LED.h              # LED 驱动（GPIO 初始化、控制函数）
│   ├── Key.c / Key.h              # 按键驱动（本项目未使用，但已提供）
│   ├── OLED.c / OLED.h            # OLED 显示屏驱动（本项目未使用）
│   │   └── OLED_Font.h            # OLED 字库
│   ├── Serial.c / Serial.h        # 串口驱动（USART1，波特率 115200）
│   └── Delay.c / Delay.h          # 延时函数（基于 SysTick/空循环）
│
├── Libraries/                     # STM32 标准外设库（ST 官方）
│   ├── stm32f10x_gpio.c/.h        # GPIO 外设驱动
│   ├── stm32f10x_usart.c/.h       # USART 串口外设驱动
│   ├── stm32f10x_rcc.c/.h         # 复位和时钟控制
│   ├── misc.c / misc.h             # NVIC 配置
│   └── ...                        # 其他外设驱动（ADC、SPI、I2C 等）
│
├── Project/                       # Keil 工程目录
│   └── Project.uvprojx            # Keil 工程文件（核心，双击打开工程）
│
├── User/                          # 用户代码目录（重点关注）
│   ├── main.c                     # ★ 主程序：任务创建、调度器启动、回调函数
│   ├── FreeRTOSConfig.h           # ★ FreeRTOS 内核配置文件（裁剪和功能开关）
│   ├── stm32f10x_it.c             # 中断服务函数（PendSV、SysTick 等被 FreeRTOS 使用）
│   ├── stm32f10x_it.h             # 中断服务函数声明
│   ├── stm32f10x_conf.h           # 外设库配置（使能需要的外设库头文件）
│   └── bsp_usart.c / .h           # 板级串口支持（printf 重定向）
│
├── Start/                         # 启动文件和系统初始化
│   ├── startup_stm32f10x_*.s      # 启动汇编文件（根据 Flash 大小选择 hd/md/ld）
│   ├── stm32f10x.h                # STM32F10x 寄存器定义（主头文件）
│   ├── system_stm32f10x.c         # 系统时钟初始化（SystemInit）
│   ├── core_cm3.c / .h            # Cortex-M3 核心指令支持
│   └── ...
│
├── .gitignore                     # Git 忽略规则（不提交编译产物）
└── README.md                      # 本文档（工程说明和学习指南）
```

**学习建议**：从 `User/main.c` 和 `User/FreeRTOSConfig.h` 开始阅读，这两个文件是理解本项目的入口。然后深入 `FreeRTOS/src/tasks.c` 了解任务调度器的实现原理。

---

## 七、版本信息、作者与版权声明

### 项目版本

| 项目 | 内容 |
|------|------|
| **创建日期** | 2026-06-21 |
| **文档版本** | V1.1 |
| **FreeRTOS 版本** | V9.0.0+ |
| **STM32 标准库** | V3.5.0 |
| **开发工具** | Keil MDK5 |
| **目标芯片** | STM32F103 系列（Cortex-M3） |
| **开发板** | 江协科技 STM32 开发板 |

### 参考资料

- **教程书籍**：《FreeRTOS 内核实现与应用开发实战指南》（野火 / 痞子衡）
- **FreeRTOS 官方网站**：https://www.freertos.org
- **FreeRTOS 官方文档**：https://www.freertos.org/Documentation
- **STM32 参考手册**：RM0008（STM32F10x 参考手册）
- **Cortex-M3 编程手册**：PM0056

### 版权声明

```
本项目代码基于 FreeRTOS 官方源码和 STM32 标准外设库构建，
用于 FreeRTOS 学习和教学演示。

FreeRTOS 版权归 Real Time Engineers Ltd. 所有，遵循 MIT 许可协议。
STM32 标准外设库版权归 STMicroelectronics 所有。
硬件驱动代码基于江协科技 STM32 开发板配套例程修改。

本项目仅供学习和研究使用，转载请注明出处。

免责声明：本项目代码按"原样"提供，不提供任何形式的明示或默示担保，
包括但不限于适销性、特定用途适用性和非侵权性的担保。
在任何情况下，作者或版权持有人均不对因使用本软件而产生的任何索赔、
损害或其他责任承担责任。
```

---

## 八、学习要点与后续扩展

### 必须掌握的核心知识点

1. **任务的基本概念**
   - 任务句柄（TaskHandle_t）：任务的"身份证"
   - 任务控制块（TCB）：FreeRTOS 管理任务的核心数据结构
   - 任务堆栈：任务运行时的"私有内存"，用于保存现场和局部变量

2. **`xTaskCreateStatic()` 的 7 个参数**
   - 任务函数、任务名、堆栈大小、入口参数、优先级、堆栈地址、TCB 地址
   - 与 `xTaskCreate()` 的区别在于后两个参数由用户提供而非从 heap 分配

3. **`vTaskStartScheduler()` 的内部流程**
   - 创建空闲任务（Idle Task）→ 用于当无用户任务运行时的 CPU 填充
   - 创建定时器任务（Timer Task，如 `configUSE_TIMERS = 1`）
   - 配置并启动 SysTick 定时器（产生 1ms 滴答中断）
   - 启动第一个最高优先级的就绪态任务（通过触发 PendSV 异常）

4. **两个回调函数的意义和实现**
   - `vApplicationGetIdleTaskMemory()`：告诉内核空闲任务的内存放在哪里
   - `vApplicationGetTimerTaskMemory()`：告诉内核定时器任务的内存放在哪里
   - 这是静态分配模式下用户的"责任" — 必须保证内存有效且足够大

5. **`FreeRTOSConfig.h` 的裁剪配置**
   - `configSUPPORT_STATIC_ALLOCATION` = 1 是本项目的"开关"
   - 学会通过修改配置宏来裁剪/扩展 FreeRTOS 功能

### 建议的后续学习方向

| 步骤 | 学习内容 | 对应教程章节 |
|------|---------|-------------|
| 03 | 创建多任务（两个以上 LED 闪烁任务） | 14.3 节 |
| 04 | 任务间通信 — 消息队列 | 第 15 章 |
| 05 | 信号量与互斥锁 | 第 16 章 |
| 06 | 中断管理与临界段保护 | 第 17 章 |
| 07 | 软件定时器的使用 | 第 18 章 |
| 08 | 事件组与任务通知 | 第 19 章 |
| 09 | 深入阅读 `tasks.c` 源码理解调度器实现 | 内核篇 |

---

*文档更新日期：2026-06-21*
*基于《FreeRTOS 内核实现与应用开发实战指南》14.2 节学习项目*
