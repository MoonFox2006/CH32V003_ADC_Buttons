/********************************** (C) COPYRIGHT *******************************
 * File Name          : system_ch32v00x.c
 * Author             : WCH
 * Version            : V1.0.0
 * Date               : 2023/12/26
 * Description        : CH32V00x Device Peripheral Access Layer System Source File.
*********************************************************************************
* Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for 
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/
#include <ch32v00x.h>
#include "utils.h"

/*********************************************************************
 * @fn      SystemInit
 *
 * @brief   Setup the microcontroller system Initialize the Embedded Flash Interface,
 *        the PLL and update the SystemCoreClock variable.
 *
 * @return  none
 */
void SystemInit(void) {
    RCC->CTLR |= 0x00000001;
    RCC->CFGR0 &= 0xF8FF0000;
    RCC->CTLR &= 0xFEF6FFFF;
    RCC->CTLR &= 0xFFFBFFFF;
    RCC->CFGR0 &= 0xFFFEFFFF;
    RCC->INTR = 0x009F0000;

    RCC->CTLR &= 0xFFFFFF07;
    RCC->CTLR |= (*(uint8_t*)CFG0_PLL_TRIM != 0xFF ? *(uint8_t*)CFG0_PLL_TRIM & 0x1F : 0x10) << 3;

    /* Flash 0/1 wait state */
    FLASH->ACTLR &= ~(uint32_t)FLASH_ACTLR_LATENCY;
#if FCPU > 24000000
    FLASH->ACTLR |= (uint32_t)FLASH_ACTLR_LATENCY_1;
#else
//    FLASH->ACTLR |= (uint32_t)FLASH_ACTLR_LATENCY_0;
#endif

    RCC->CFGR0 &= ~(RCC_PLLSRC | RCC_SW);

    /* HCLK = SYSCLK = APB1 */
#if FCPU == 1500000
    RCC->CFGR0 |= RCC_HPRE_DIV16;
#elif FCPU == 3000000
    RCC->CFGR0 |= RCC_HPRE_DIV8;
#elif FCPU == 4000000
    RCC->CFGR0 |= RCC_HPRE_DIV6;
#elif FCPU == 6000000
    RCC->CFGR0 |= RCC_HPRE_DIV4;
#elif FCPU == 8000000
    RCC->CFGR0 |= RCC_HPRE_DIV3;
#elif FCPU == 12000000
    RCC->CFGR0 |= RCC_HPRE_DIV2;
#else
//    RCC->CFGR0 |= RCC_HPRE_DIV1;
#endif

#ifdef USE_HSE
    /* Close PA0-PA1 GPIO function */
    RCC->APB2PCENR |= RCC_AFIOEN;
    AFIO->PCFR1 |= AFIO_PCFR1_PA12_REMAP;

    RCC->CTLR |= RCC_HSEON;

    /* Wait till HSE is ready and if Time out is reached exit */
    {
        volatile uint32_t StartUpCounter = HSE_STARTUP_TIMEOUT;

        while ((! (RCC->CTLR & RCC_HSERDY)) && StartUpCounter--) {}
    }

    if (RCC->CTLR & RCC_HSERDY) {
#if FCPU == 48000000
        /* PLL configuration: PLLCLK = HSE * 2 = 48 MHz */
        RCC->CFGR0 |= RCC_PLLSRC_HSE_Mul2;
        /* Enable PLL */
        RCC->CTLR |= RCC_PLLON;
        /* Wait till PLL is ready */
        while (! (RCC->CTLR & RCC_PLLRDY)) {}
        /* Select PLL as system clock source */
        RCC->CFGR0 |= RCC_SW_PLL;
        /* Wait till PLL is used as system clock source */
        while ((RCC->CFGR0 & RCC_SWS) != RCC_SWS_PLL) {}
#else
        /* Select HSE as system clock source */
        RCC->CFGR0 |= RCC_SW_HSE;
        /* Wait till HSE is used as system clock source */
        while ((RCC->CFGR0 & RCC_SWS) != RCC_SWS_HSE) {}
#endif
        return;
    } else { // HSE fails to start-up, use HSI
        RCC->CTLR &= ~RCC_HSEON;
        AFIO->PCFR1 &= ~AFIO_PCFR1_PA12_REMAP;
    }
#endif // #ifdef USE_HSE

#if FCPU == 48000000
    /* PLL configuration: PLLCLK = HSI * 2 = 48 MHz */
    RCC->CFGR0 |= RCC_PLLSRC_HSI_Mul2;
    /* Enable PLL */
    RCC->CTLR |= RCC_PLLON;
    /* Wait till PLL is ready */
    while (! (RCC->CTLR & RCC_PLLRDY)) {}
    /* Select PLL as system clock source */
    RCC->CFGR0 |= RCC_SW_PLL;    
    /* Wait till PLL is used as system clock source */
    while ((RCC->CFGR0 & RCC_SWS) != RCC_SWS_PLL) {}
#endif
}

/*********************************************************************
 * @fn      NMI_Handler
 *
 * @brief   This function handles NMI exception.
 *
 * @return  none
 */
void __attribute__((interrupt("WCH-Interrupt-fast"))) NMI_Handler(void) {
    while (1) {}
}

/*********************************************************************
 * @fn      HardFault_Handler
 *
 * @brief   This function handles Hard Fault exception.
 *
 * @return  none
 */
void __attribute__((interrupt("WCH-Interrupt-fast"))) HardFault_Handler(void) {
    while (1) {}
}
