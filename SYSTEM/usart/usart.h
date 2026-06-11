#ifndef __USART1_H
#define	__USART1_H

#include "stm32f10x.h"
#include <stdio.h>

#define DBG_ENABLE  0   /* 1=启用USART1串口调试输出, 0=全部禁用 */

#if DBG_ENABLE
  #define USART_DEBUG  USART1
  void USART1_Config(void);
  int fputc(int ch, FILE *f);
  void UsartPrintf(USART_TypeDef* USARTx, const char *fmt, ...);
  #define DBG_PRINT(...)  UsartPrintf(USART_DEBUG, __VA_ARGS__)
#else
  #define DBG_PRINT(...)  ((void)0)
#endif

void USART3_Config(void);
void USART3_IRQ_Enable(void);
void USART1_printf(USART_TypeDef* USARTx, uint8_t *Data,...);
void Usart_SendString(USART_TypeDef* USARTx, unsigned char *data, unsigned short len);

#endif /* __USART1_H */
