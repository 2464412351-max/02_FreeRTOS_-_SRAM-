# FreeRTOS 静态内存创建单任务实验

## 项目简介

本项目是《FreeRTOS 内核实现与应用开发实战》教程的第二个实验项目，基于 STM32F10x 系列微控制器，演示如何使用 FreeRTOS 的静态内存分配方式（`xTaskCreateStatic()`）创建一个 LED 闪烁任务。

## 工程信息

| 项目 | 内容 |
|------|------|
| **工程名称** | FreeRTOS Static Task Creation - SRAM Static Memory |
| **教程章节** | 第 2 章 - 任务管理：静态内存创建单任务 |
| **开发环境** | Keil MDK5 |
| **目标芯片** | STM32F103C8（Cortex-M3 内核） |
| **FreeRTOS 版本** | V9.0.0+（完整内核） |
| **内存管理** | 静态内存分配（Static Allocation） |
| **内存堆管理** | heap_4.c |

## 目录结构

```
02FreeRTOS_mode创建单任务—SRAM静态内存/
├── FreeRTOS/               # FreeRTOS 内核源码
│   ├── include/            # FreeRTOS 头文件
│   │   ├── FreeRTOS.h      # 主头文件
│   │   ├── task.h          # 任务管理
│   │   ├── list.h          # 链表管理
│   │   ├── queue.h         # 消息队列
│   │   ├── semphr.h        # 信号量
│   │   ├── timers.h        # 软件定时器
│   │   ├── event_groups.h  # 事件组
│   │   ├── croutine.h      # 协程
│   │   ├── portmacro.h     # 移植层宏定义
│   │   ├── portable.h      # 移植层接口
│   │   ├── projdefs.h      # 项目定义
│   │   ├── mpu_prototypes.h
│   │   ├── mpu_wrappers.h
│   │   ├── StackMacros.h
│   │   ├── deprecated_definitions.h
│   │   └── stdint.readme
│   ├── port/               # 移植层代码
│   │   ├── MemMang/        # 内存管理
│   │   │   ├── heap_1.c    # 堆管理方案1
│   │   │   ├── heap_2.c    # 堆管理方案2
│   │   │   ├── heap_3.c    # 堆管理方案3
│   │   │   ├── heap_4.c    # 堆管理方案4（本工程使用）
│   │   │   ├── heap_5.c    # 堆管理方案5
│   │   │   └── ReadMe.url
│   │   └── RVDS/           # RVDS/Keil 编译器移植
│   │       ├── ARM7_LPC21xx/
│   │       ├── ARM_CA9/
│   │       ├── ARM_CM0/
│   │       ├── ARM_CM3/    # Cortex-M3 移植（本工程使用）
│   │       │   ├── port.c
│   │       │   └── portmacro.h
│   │       ├── ARM_CM4F/
│   │       ├── ARM_CM4_MPU/
│   │       └── ARM_CM7/
│   └── src/                # FreeRTOS 核心源码
│       ├── list.c          # 链表实现
│       ├── queue.c         # 队列实现
│       ├── tasks.c         # 任务实现（核心）
│       ├── timers.c        # 软件定时器
│       ├── event_groups.c  # 事件组
│       ├── croutine.c      # 协程
│       └── readme.txt
├── Hardware/               # 硬件驱动层
│   ├── LED.c / LED.h       # LED 驱动
│   ├── Key.c / Key.h       # 按键驱动
│   ├── OLED.c / OLED.h     # OLED 显示屏驱动
│   │   └── OLED_Font.h     # OLED 字库
│   ├── Serial.c / Serial.h # 串口驱动
│   └── Delay.c / Delay.h   # 延时函数
├── Libraries/              # STM32 标准外设库
│   ├── stm32f10x_*.c / *.h  # 各类外设驱动（GPIO、USART、SPI 等）
│   └── misc.c / misc.h     # NVIC 配置
├── Project/                # Keil 工程目录
│   ├── Project.uvprojx     # Keil 工程文件（核心）
│   ├── Listings/           # 汇编列表文件（编译生成，不提交）
│   └── Objects/            # 目标文件/固件（编译生成，不提交）
├── User/                   # 用户代码目录
│   ├── main.c              # 主程序（任务创建与调度）
│   └── FreeRTOSConfig.h    # FreeRTOS 内核配置文件
├── .gitignore              # Git 忽略规则
└── README.md               # 本文件（工程说明文档）
```

## 功能描述

### 系统架构

本项目实现了一个基于 FreeRTOS 的最小应用系统，包含以下层次：

```
┌─────────────────────────────────────┐
│        用户任务层 (User Tasks)        │
│  ┌─────────────┐  ┌──────────────┐  │
│  │ AppTaskCreate│  │  LED_Task    │  │
│  │ (创建任务)   │  │ (LED闪烁)    │  │
│  └─────────────┘  └──────────────┘  │
├─────────────────────────────────────┤
│         FreeRTOS 内核层               │
│  任务调度器、链表管理、内存管理       │
├─────────────────────────────────────┤
│         硬件驱动层 (Hardware)         │
│  LED、按键、OLED、串口、延时           │
├─────────────────────────────────────┤
│    STM32 标准外设库 (Libraries)       │
├─────────────────────────────────────┤
│         Cortex-M3 硬件平台            │
└─────────────────────────────────────┘
```

### 核心功能

1. **板级初始化（BSP_Init）**：
   - NVIC 优先级分组设置为 4（全抢占优先级）
   - LED 硬件初始化
   - 串口初始化（用于调试输出）

2. **AppTaskCreate 任务**（优先级 3）：
   - 系统启动后运行的第一个任务
   - 负责创建 LED_Task 任务
   - 创建完成后删除自身

3. **LED_Task 任务**（优先级 4）：
   - LED 周期性闪烁（500 tick 亮，500 tick 灭）
   - 通过串口打印任务运行状态
   - 使用 `vTaskDelay()` 实现精确延时

4. **空闲任务和定时器任务**：
   - 使用静态内存分配，需实现 `vApplicationGetIdleTaskMemory()`
   - 需实现 `vApplicationGetTimerTaskMemory()`

### 关键代码分析

**静态任务创建流程**：
```c
// 1. 定义任务堆栈（静态数组，位于 SRAM）
static StackType_t LED_Task_Stack[128];

// 2. 定义任务控制块（TCB）
static StaticTask_t LED_Task_TCB;

// 3. 创建任务（返回任务句柄）
LED_Task_Handle = xTaskCreateStatic(
    LED_Task,           // 任务函数指针
    "LED_Task",         // 任务名称（调试用）
    128,                // 堆栈大小（单位：word，即 128*4=512 字节）
    NULL,               // 传递给任务的参数
    4,                  // 任务优先级（数值越大优先级越高）
    LED_Task_Stack,     // 堆栈起始地址
    &LED_Task_TCB       // TCB 地址
);
```

**静态内存分配的回调函数**：
```c
// 空闲任务内存分配回调
void vApplicationGetIdleTaskMemory(
    StaticTask_t **ppxIdleTaskTCBBuffer,
    StackType_t **ppxIdleTaskStackBuffer,
    uint32_t *pulIdleTaskStackSize
);

// 定时器任务内存分配回调
void vApplicationGetTimerTaskMemory(
    StaticTask_t **ppxTimerTaskTCBBuffer,
    StackType_t **ppxTimerTaskStackBuffer,
    uint32_t *pulTimerTaskStackSize
);
```

## FreeRTOS 配置要点

`User/FreeRTOSConfig.h` 中的关键配置：

| 宏定义 | 值 | 说明 |
|--------|-----|------|
| `configUSE_PREEMPTION` | 1 | 启用抢占式调度 |
| `configUSE_IDLE_HOOK` | 0 | 不使用空闲钩子 |
| `configUSE_TICK_HOOK` | 0 | 不使用滴答钩子 |
| `configCPU_CLOCK_HZ` | (SystemCoreClock) | CPU 主频 |
| `configTICK_RATE_HZ` | (1000) | 滴答中断频率（1ms/次） |
| `configMAX_PRIORITIES` | 32 | 最大支持优先级数 |
| `configMINIMAL_STACK_SIZE` | 128 | 空闲任务最小堆栈 |
| `configTOTAL_HEAP_SIZE` | ((size_t)(10*1024)) | 动态内存堆大小（10KB） |
| `configMAX_TASK_NAME_LEN` | 16 | 任务名称最大长度 |
| `configUSE_16_BIT_TICKS` | 0 | 使用 32 位 tick 计数器 |
| `configIDLE_SHOULD_YIELD` | 1 | 空闲任务主动让出 CPU |
| `configUSE_MUTEXES` | 1 | 启用互斥信号量 |
| `configUSE_RECURSIVE_MUTEXES` | 1 | 启用递归互斥信号量 |
| `configUSE_COUNTING_SEMAPHORES` | 1 | 启用计数型信号量 |
| `configQUEUE_REGISTRY_SIZE` | 8 | 队列注册表大小 |
| `configUSE_APPLICATION_TASK_TAG` | 0 | 不使用任务标签 |
| `configUSE_CO_ROUTINES` | 0 | 不使用协程 |
| `configMAX_CO_ROUTINE_PRIORITIES` | 2 | 协程最大优先级 |
| `configUSE_TIMERS` | 1 | 启用软件定时器 |
| `configTIMER_TASK_PRIORITY` | 2 | 定时器任务优先级 |
| `configTIMER_QUEUE_LENGTH` | 4 | 定时器命令队列长度 |
| `configTIMER_TASK_STACK_DEPTH` | (configMINIMAL_STACK_SIZE*2) | 定时器任务堆栈 |
| `configUSE_TASK_NOTIFICATIONS` | 1 | 启用任务通知 |
| `configSUPPORT_STATIC_ALLOCATION` | 1 | **支持静态内存分配** |
| `configSUPPORT_DYNAMIC_ALLOCATION` | 1 | 支持动态内存分配 |

### 中断配置

| 宏定义 | 值 | 说明 |
|--------|-----|------|
| `configPRIO_BITS` | 4 | 使用 4 位优先级（16 级） |
| `configLIBRARY_LOWEST_INTERRUPT_PRIORITY` | 0xf | 最低中断优先级 |
| `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY` | 5 | 系统调用最大中断优先级 |
| `configKERNEL_INTERRUPT_PRIORITY` | 255 | 内核中断优先级 |
| `configMAX_SYSCALL_INTERRUPT_PRIORITY` | 191 | 最大系统调用优先级 |

### 调试配置

| 宏定义 | 值 | 说明 |
|--------|-----|------|
| `configASSERT(x)` | ((x)?0:vAssertCalled(__FILE__, __LINE__)) | 断言宏 |
| `configUSE_TRACE_FACILITY` | 0 | 不使用追踪功能 |
| `configUSE_STATS_FORMATTING_FUNCTIONS` | 0 | 不使用统计格式化 |
| `configCHECK_FOR_STACK_OVERFLOW` | 2 | 启用堆栈溢出检测（方法2） |
| `configGENERATE_RUN_TIME_STATS` | 0 | 不生成运行时统计 |

## 硬件资源使用

| 硬件资源 | 功能 |
|----------|------|
| **LED1** | 任务运行指示，周期性闪烁 |
| **USART1** | 串口调试输出，波特率 115200 |
| **SysTick** | FreeRTOS 系统滴答定时器 |
| **SRAM** | 任务堆栈、TCB 静态分配区 |

## 编译与运行

### 编译步骤

1. 打开 Keil MDK5
2. 打开工程文件 `Project/Project.uvprojx`
3. 点击编译按钮（快捷键 F7）
4. 等待编译完成，确认无错误

### 下载与运行

1. 将 STM32 开发板连接到电脑（J-Link / ST-Link）
2. 点击下载按钮（快捷键 F8）
3. 复位开发板，程序开始运行

### 预期运行结果

- **LED1**：以 500ms 的间隔周期性闪烁（亮500ms，灭500ms）
- **串口输出**：
  ```
  This is an STM32 FreeRTOS static task creation demo!
  LED_Task created successfully!
  led1_task running,LED1_ON
  led1_task running,LED1_OFF
  led1_task running,LED1_ON
  ...
  ```

## 技术要点总结

### 1. 静态内存分配 vs 动态内存分配

| 特性 | 静态分配（Static） | 动态分配（Dynamic） |
|------|-------------------|-------------------|
| **内存来源** | 用户定义的全局数组 | FreeRTOS 管理的 heap |
| **创建函数** | `xTaskCreateStatic()` | `xTaskCreate()` |
| **内存释放** | 无法释放 | `vTaskDelete()` 可释放 |
| **确定性** | 完全确定，编译时分配 | 运行时分配，可能失败 |
| **内存碎片** | 无碎片 | 可能产生碎片 |
| **适用场景** | 资源有限的嵌入式系统 | 需要动态创建/删除任务 |

### 2. 任务状态

```
运行态 (Running)
    ↓ 被高优先级抢占 / 调用阻塞函数
就绪态 (Ready)
    ↓ 调度器选中运行
阻塞态 (Blocked) ← vTaskDelay() / 等待信号量/队列
    ↓ 延时结束 / 事件到达
挂起态 (Suspended) ← vTaskSuspend()
    ↓ vTaskResume()
```

### 3. 任务优先级

- FreeRTOS 中优先级数值越大，优先级越高
- 高优先级任务可以抢占低优先级任务
- 同优先级任务采用时间片轮转调度
- 空闲任务（Idle Task）优先级为 0（最低）

## 学习要点

通过本工程应掌握：

1. **FreeRTOS 任务的基本概念**
   - 任务句柄（Task Handle）
   - 任务控制块（TCB）
   - 任务堆栈（Stack）

2. **静态任务创建函数 `xTaskCreateStatic()`**
   - 7 个参数的含义
   - TCB 和堆栈必须预先分配
   - 返回值判断任务是否创建成功

3. **FreeRTOSConfig.h 配置文件**
   - 各配置宏的含义
   - `configSUPPORT_STATIC_ALLOCATION` 的作用
   - `configMAX_PRIORITIES` 对内存的影响

4. **vTaskStartScheduler() 启动调度器**
   - 创建空闲任务（Idle Task）
   - 创建定时器任务（Timer Task，如启用定时器）
   - 启动 SysTick 定时器
   - 启动第一个最高优先级任务

5. **静态内存分配的回调函数**
   - `vApplicationGetIdleTaskMemory()`
   - `vApplicationGetTimerTaskMemory()`
   - 两个函数必须在用户代码中实现

6. **STM32 标准外设库的使用**
   - NVIC 优先级分组
   - GPIO 配置（LED）
   - USART 配置（串口调试）

## 与工程1的区别

| 特性 | 工程1（软件仿真） | 工程2（STM32 硬件） |
|------|-----------------|-------------------|
| **运行平台** | Keil 软件仿真 | STM32F103 硬件 |
| **FreeRTOS 内核** | 精简学习版 | 完整官方版本 |
| **硬件驱动** | 无 | LED、串口、OLED 等 |
| **STM32 标准库** | 无 | 完整外设库 |
| **滴答定时器** | 模拟 | 实际 SysTick |
| **任务数量** | 3 个用户任务 | 1 个用户任务 + 系统任务 |
| **内存管理** | 仅静态分配 | heap_4.c（支持动态分配） |

## 常见问题

**Q: 为什么使用静态内存分配？**
A: 静态分配在编译时就确定了内存使用，不会出现运行时内存不足的问题，更适合资源紧张的嵌入式系统。

**Q: `vTaskDelay(500)` 延时多久？**
A: 取决于 `configTICK_RATE_HZ`，本工程配置为 1000Hz，所以 500 tick = 500ms。

**Q: 为什么需要实现 `vApplicationGetIdleTaskMemory()`？**
A: 当 `configSUPPORT_STATIC_ALLOCATION = 1` 时，空闲任务和定时器任务的内存必须由用户提供。

**Q: 任务堆栈大小如何确定？**
A: 需要考虑任务函数调用深度、局部变量大小、中断场景等。一般建议预留足够的余量。

## 后续扩展建议

1. 添加更多任务（按键任务、OLED显示任务）
2. 尝试动态内存分配方式创建任务
3. 学习任务间通信（队列、信号量）
4. 学习中断管理与临界段保护

## 版本信息

- **创建日期**：2026-06-21
- **FreeRTOS 版本**：V9.0.0+
- **STM32 标准库**：V3.5.0
- **开发工具**：Keil MDK5
- **目标芯片**：STM32F103C8（Cortex-M3）
