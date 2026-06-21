/**
  ******************************************************************************
  * @file    User/bsp_usart.h
  * @brief   USART1 串口调试接口 - 头文件
  *
  *          硬件连接（STM32F103）：
  *          USART1_TX  →  PA9   (复用推挽输出)
  *          USART1_RX  →  PA10  (浮空输入)
  *
  *          通信参数：
  *          波特率   : 115200
  *          数据位   : 8
  *          停止位   : 1
  *          校验位   : 无
  *          流控     : 无
  *
  *          上位机设置：
  *          - USB-TTL 模块：TX 接 MCU PA10，RX 接 MCU PA9，GND 共地
  *          - 串口工具：SecureCRT / Putty / 串口助手，115200-N-8-1
  ******************************************************************************
  */

#ifndef __BSP_USART_H
#define __BSP_USART_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f10x.h"
#include <stdio.h>        /* 提供 FILE 类型声明，用于 printf 重定向 */

/* ========================================================================== */
/*                       USART1 硬件配置宏定义（可按需修改）                    */
/* ========================================================================== */

#define BSP_USARTx                 USART1            /* 使用的 USART 外设 */
#define BSP_USARTx_CLK             RCC_APB2Periph_USART1
#define BSP_USARTx_APBxClockCmd    RCC_APB2PeriphClockCmd

#define BSP_USARTx_TX_PORT         GPIOA             /* TX 引脚所在 GPIO 端口 */
#define BSP_USARTx_TX_PIN          GPIO_Pin_9        /* TX 引脚（PA9） */
#define BSP_USARTx_TX_CLK          RCC_APB2Periph_GPIOA

#define BSP_USARTx_RX_PORT         GPIOA             /* RX 引脚所在 GPIO 端口 */
#define BSP_USARTx_RX_PIN          GPIO_Pin_10       /* RX 引脚（PA10） */
#define BSP_USARTx_RX_CLK          RCC_APB2Periph_GPIOA

#define BSP_USARTx_IRQn            USART1_IRQn       /* USART1 在 NVIC 中的中断号 */
#define BSP_USARTx_IRQHandler      USART1_IRQHandler /* USART1 中断服务函数名（启动文件中定义） */

#define BSP_USARTx_BAUDRATE        115200            /* 波特率 */

/* 环形缓冲区大小（接收缓冲区） */
#define BSP_USART_RX_BUF_SIZE      128               /* 接收环形缓冲区容量（字节） */

/* ========================================================================== */
/*                             对外函数声明                                     */
/* ========================================================================== */

/**
  * @brief  USART1 初始化
  *         配置 GPIO（PA9=TX, PA10=RX）、USART 参数、NVIC 中断
  *         使能 RX 非空中断，printf 输出功能可直接使用
  * @param  无
  * @retval 无
  */
void bsp_usart_init(void);

/**
  * @brief  通过 USART1 发送一个字节（阻塞方式）
  * @param  data : 要发送的字节（0x00 ~ 0xFF）
  * @retval 无
  */
void usart_send_byte(uint8_t data);

/**
  * @brief  通过 USART1 发送一个字符串（阻塞方式）
  * @param  str : 以 '\0' 结尾的字符串指针
  * @retval 无
  */
void usart_send_string(uint8_t *str);

/**
  * @brief  通过 USART1 发送指定长度的数据（阻塞方式）
  * @param  buf  : 数据缓冲区指针
  * @param  len  : 要发送的字节数
  * @retval 无
  */
void usart_send_bytes(uint8_t *buf, uint16_t len);

/**
  * @brief  从接收环形缓冲区读取一个字节（非阻塞方式）
  * @param  p_data : 用于存放读取到的字节
  * @retval 0      : 成功读取到一个字节
  *         其他    : 缓冲区为空，无数据可读
  */
uint8_t usart_recv_byte(uint8_t *p_data);

/**
  * @brief  获取当前接收环形缓冲区中已有的字节数
  * @param  无
  * @retval 缓冲区中的字节数（0 ~ BSP_USART_RX_BUF_SIZE-1）
  */
uint16_t usart_recv_available(void);

/**
  * @brief  清空接收环形缓冲区
  * @param  无
  * @retval 无
  */
void usart_recv_flush(void);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_USART_H */

/******************* END OF FILE *******************/
