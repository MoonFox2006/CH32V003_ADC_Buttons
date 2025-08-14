#define USE_DMA

#include <string.h>
#include <stdio.h>
#include <ch32v00x.h>
#include <ch32v00x_rcc.h>
#include <ch32v00x_gpio.h>
#include <ch32v00x_usart.h>
#include <ch32v00x_iwdg.h>
#ifdef USE_DMA
#include <ch32v00x_dma.h>
#endif
#include "utils.h"

#define DEBUG_DATA0_ADDRESS ((volatile uint32_t*)0xE00000F4)
#define DEBUG_DATA1_ADDRESS ((volatile uint32_t*)0xE00000F8)

#if STDOUT_MODE == STDOUT_MODE_SDI
#define SDI_TIMEOUT     (FCPU / 48000) // ???
#endif

#ifdef USE_DELAY
static volatile uint32_t _ms = 0;
#endif

void UPDATE_REG16(volatile uint16_t *addr, uint16_t and_mask, uint16_t or_mask) {
    and_mask &= *addr;
    and_mask |= or_mask;
    *addr = and_mask;
}

void UPDATE_REG32(volatile uint32_t *addr, uint32_t and_mask, uint32_t or_mask) {
    and_mask &= *addr;
    and_mask |= or_mask;
    *addr = and_mask;
}

#ifdef USE_DELAY
void DELAY_Init(void) {
#ifdef USE_SPL
    {
        NVIC_InitTypeDef NVIC_InitStructure = { 0 };

        NVIC_InitStructure.NVIC_IRQChannel = SysTicK_IRQn;
        NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
        NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
        NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
        NVIC_Init(&NVIC_InitStructure);
    }
#else
#ifdef SYSTICK_VTF
    SetVTFIRQ(SysTick_Handler, SysTicK_IRQn, SYSTICK_VTF, ENABLE);
#endif
    NVIC_SetPriority(SysTicK_IRQn, 1 << 6); // PreemptionPriority = 0, SubPriority = 1
    NVIC_EnableIRQ(SysTicK_IRQn);
#endif
    SysTick->SR = 0;
    SysTick->CMP = FCPU / 1000 - 1;
    SysTick->CNT = 0;
    SysTick->CTLR =  0x0F;
}

void DELAY_Done(void) {
    SysTick->CTLR = 0;

    NVIC_DisableIRQ(SysTicK_IRQn);
}

inline uint32_t __attribute__((always_inline)) millis(void) {
    return _ms;
}

void delay_ms(uint32_t ms) {
    uint32_t start = _ms;

    while (_ms - start < ms) {
#ifdef USE_WATCHDOG
        WATCHDOG_Feed();
#endif
    }
}
#endif

#ifdef USE_WATCHDOG
void WATCHDOG_Init(uint16_t ms) {
    IWDG_WriteAccessCmd(IWDG_WriteAccess_Enable);
    IWDG_SetPrescaler(IWDG_Prescaler_128); // LSI_VALUE / 128 = 1 ms.
    IWDG_SetReload(ms);
    IWDG_ReloadCounter();
    IWDG_Enable();
}

inline void __attribute__((always_inline)) WATCHDOG_Feed(void) {
    IWDG_ReloadCounter();
}
#endif

#ifdef STDOUT_MODE
void STDOUT_Init(uint32_t baudrate) {
#if STDOUT_MODE != STDOUT_MODE_SDI
    {
        GPIO_InitTypeDef GPIO_InitStructure;

#if STDOUT_MODE == STDOUT_MODE_USART1_RM0
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD | RCC_APB2Periph_USART1, ENABLE);

        GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5;
        GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
        GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
        GPIO_Init(GPIOD, &GPIO_InitStructure);
#elif STDOUT_MODE == STDOUT_MODE_USART1_RM1
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD | RCC_APB2Periph_USART1 | RCC_APB2Periph_AFIO, ENABLE);
        GPIO_PinRemapConfig(GPIO_PartialRemap1_USART1, ENABLE);

        GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
        GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
        GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
        GPIO_Init(GPIOD, &GPIO_InitStructure);
#elif STDOUT_MODE == STDOUT_MODE_USART1_RM2
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD | RCC_APB2Periph_USART1 | RCC_APB2Periph_AFIO, ENABLE);
        GPIO_PinRemapConfig(GPIO_PartialRemap2_USART1, ENABLE);

        GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
        GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
        GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
        GPIO_Init(GPIOD, &GPIO_InitStructure);
#elif STDOUT_MODE == STDOUT_MODE_USART1_RM3
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC | RCC_APB2Periph_USART1 | RCC_APB2Periph_AFIO, ENABLE);
        GPIO_PinRemapConfig(GPIO_FullRemap_USART1, ENABLE);

        GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
        GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
        GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
        GPIO_Init(GPIOC, &GPIO_InitStructure);
#endif
    }

#ifdef USE_DMA
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);

    {
        DMA_InitTypeDef DMA_InitStructure = { 0 };

        DMA_DeInit(DMA1_Channel4);
        DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)(&USART1->DATAR);
        DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralDST;
        DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
        DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;
        DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
        DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;
        DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;
        DMA_InitStructure.DMA_Priority = DMA_Priority_VeryHigh;
        DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;
        DMA_Init(DMA1_Channel4, &DMA_InitStructure);
    }
#endif

    {
        USART_InitTypeDef USART_InitStructure;

        USART_InitStructure.USART_BaudRate = baudrate;
        USART_InitStructure.USART_WordLength = USART_WordLength_8b;
        USART_InitStructure.USART_StopBits = USART_StopBits_1;
        USART_InitStructure.USART_Parity = USART_Parity_No;
        USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
        USART_InitStructure.USART_Mode = USART_Mode_Tx;

        USART_Init(USART1, &USART_InitStructure);
#ifdef USE_DMA
        USART_DMACmd(USART1, USART_DMAReq_Tx, ENABLE);
#endif
        USART_Cmd(USART1, ENABLE);
    }
#else // #if STDOUT_MODE != STDOUT_MODE_SDI
    *DEBUG_DATA0_ADDRESS = 0;
//    delay_ms(1);
#endif
}

void STDOUT_Done() {
#if STDOUT_MODE != STDOUT_MODE_SDI
    GPIO_InitTypeDef GPIO_InitStructure;

    USART_Cmd(USART1, DISABLE);
#ifdef USE_DMA
    DMA_Cmd(DMA1_Channel4, DISABLE);

    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, DISABLE);
#endif
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, DISABLE);

#if STDOUT_MODE == STDOUT_MODE_USART1_RM0
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOD, &GPIO_InitStructure);
#elif STDOUT_MODE == STDOUT_MODE_USART1_RM1
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOD, &GPIO_InitStructure);
#elif STDOUT_MODE == STDOUT_MODE_USART1_RM2
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOD, &GPIO_InitStructure);
#elif STDOUT_MODE == STDOUT_MODE_USART1_RM3
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
#endif
#endif
}

void STDOUT_puts(const char *str) {
#if STDOUT_MODE != STDOUT_MODE_SDI
#ifdef USE_DMA
    uint16_t len = strlen(str);

    if (len) {
        STDOUT_flush();
        DMA_Cmd(DMA1_Channel4, DISABLE);
        DMA1_Channel4->MADDR = (uint32_t)str;
        DMA1_Channel4->CNTR = len;
        DMA_Cmd(DMA1_Channel4, ENABLE);
    }
#else
    while (*str) {
        USART_SendData(USART1, *str++);
        while (! USART_GetFlagStatus(USART1, USART_FLAG_TC)) {}
    }
#endif
#else // #if STDOUT_MODE != STDOUT_MODE_SDI
    while (*str) {
        volatile uint32_t timeout = SDI_TIMEOUT;
        uint32_t data0 = 0, data1 = 0;
        uint8_t len = 0;

        /**
         * data0 data1 8 bytes
         * data0 The lowest byte storage length, the maximum is 7
         */

        while (*DEBUG_DATA0_ADDRESS) {
            if (! timeout--)
                return;
        }

        while (*str && (len < 3)) {
            data0 |= (*str++ << (++len * 8));
        }
        while (*str && (len < 7)) {
            data1 |= (*str++ << ((++len - 4) * 8));
        }
        data0 |= len;
        *DEBUG_DATA1_ADDRESS = data1;
        *DEBUG_DATA0_ADDRESS = data0;
    }
#endif
}

void STDOUT_flush(void) {
#if STDOUT_MODE != STDOUT_MODE_SDI
#ifdef USE_DMA
    if (DMA1_Channel4->CFGR & DMA_CFG4_EN) {
        while (! DMA_GetFlagStatus(DMA1_FLAG_TC4)) {}
    }
#else
    while (! USART_GetFlagStatus(USART1, USART_FLAG_TC)) {}
#endif
#else // #if STDOUT_MODE != STDOUT_MODE_SDI
    volatile uint32_t timeout = SDI_TIMEOUT;

    while (*DEBUG_DATA0_ADDRESS) {
        if (! timeout--)
            break;
    }
#endif
}

/*********************************************************************
 * @fn      _write
 *
 * @brief   Support Printf Function
 *
 * @param   *buf - UART send Data.
 *          size - Data length.
 *
 * @return  size - Data length
 */
int __attribute__((used)) _write(int fd, char *buf, int size) {
#if STDOUT_MODE == STDOUT_MODE_SDI
    volatile uint32_t timeout = SDI_TIMEOUT;
    int remains = size;

    do {
        /**
         * data0 data1 8 bytes
         * data0 The lowest byte storage length, the maximum is 7
         */

        while (*DEBUG_DATA0_ADDRESS) {
            if (! timeout--)
                return -1;
        }

        *DEBUG_DATA1_ADDRESS = (*(buf + 3)) | (*(buf + 4) << 8) | (*(buf + 5) << 16) | (*(buf + 6) << 24);
        *DEBUG_DATA0_ADDRESS = (uint32_t)(remains > 7 ? 7 : remains) | (*buf << 8) | (*(buf + 1) << 16) | (*(buf + 2) << 24);
        buf += 7;
        remains -= 7;
    } while (remains > 0);
#else // #if STDOUT_MODE == STDOUT_MODE_SDI
#ifdef USE_DMA
    STDOUT_flush();
    DMA_Cmd(DMA1_Channel4, DISABLE);
    DMA1_Channel4->MADDR = (uint32_t)buf;
    DMA1_Channel4->CNTR = size;
    DMA_Cmd(DMA1_Channel4, ENABLE);
#else
    for (int i = 0; i < size; ++i) {
//        while (! USART_GetFlagStatus(USART1, USART_FLAG_TXE)) {}
        USART_SendData(USART1, *buf++);
        while (! USART_GetFlagStatus(USART1, USART_FLAG_TC)) {}
    }
#endif
#endif
    return size;
}
#endif

/*********************************************************************
 * @fn      _sbrk
 *
 * @brief   Change the spatial position of data segment.
 *
 * @return  size: Data length
 */
void* __attribute__((used)) _sbrk(ptrdiff_t incr) {
    extern char _end[];
    extern char _heap_end[];
    static char *curbrk = _end;

    if ((curbrk + incr < _end) || (curbrk + incr > _heap_end))
        return NULL - 1;

    curbrk += incr;
    return curbrk - incr;
}

#ifdef USE_DELAY
void __attribute__((interrupt("WCH-Interrupt-fast"))) SysTick_Handler(void) {
    ++_ms;
    SysTick->SR = 0;
}
#endif
