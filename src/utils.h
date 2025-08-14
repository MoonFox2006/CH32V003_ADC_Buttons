#pragma once

#include <inttypes.h>

//#define USE_DELAY
#define SYSTICK_VTF 0
//#define USE_WATCHDOG

#define STDOUT_MODE_USART1_RM0  1 // TX=D5
#define STDOUT_MODE_USART1_RM1  2 // TX=D0
#define STDOUT_MODE_USART1_RM2  3 // TX=D6
#define STDOUT_MODE_USART1_RM3  4 // TX=C0
#define STDOUT_MODE_SDI         5

#define STDOUT_MODE     STDOUT_MODE_USART1_RM0
//#define STDOUT_MODE     STDOUT_MODE_SDI

void UPDATE_REG16(volatile uint16_t *addr, uint16_t and_mask, uint16_t or_mask);
void UPDATE_REG32(volatile uint32_t *addr, uint32_t and_mask, uint32_t or_mask);

#ifdef USE_DELAY
void DELAY_Init(void);
void DELAY_Done(void);
uint32_t millis(void);
void delay_ms(uint32_t ms);
#endif

#ifdef USE_WATCHDOG
void WATCHDOG_Init(uint16_t ms);
void WATCHDOG_Feed(void);
#endif

#ifdef STDOUT_MODE
void STDOUT_Init(uint32_t baudrate);
void STDOUT_Done(void);
void STDOUT_puts(const char *str);
void STDOUT_flush(void);
#endif
