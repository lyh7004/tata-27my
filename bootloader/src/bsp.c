/***********************************************************************************************************************
* DISCLAIMER
* This software is supplied by Renesas Electronics Corporation and is only intended for use with Renesas products.
* No other uses are authorized. This software is owned by Renesas Electronics Corporation and is protected under all
* applicable laws, including copyright laws.
* THIS SOFTWARE IS PROVIDED "AS IS" AND RENESAS MAKES NO WARRANTIES REGARDING THIS SOFTWARE, WHETHER EXPRESS, IMPLIED
* OR STATUTORY, INCLUDING BUT NOT LIMITED TO WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
* NON-INFRINGEMENT.  ALL SUCH WARRANTIES ARE EXPRESSLY DISCLAIMED.TO THE MAXIMUM EXTENT PERMITTED NOT PROHIBITED BY
* LAW, NEITHER RENESAS ELECTRONICS CORPORATION NOR ANY OF ITS AFFILIATED COMPANIES SHALL BE LIABLE FOR ANY DIRECT,
* INDIRECT, SPECIAL, INCIDENTAL OR CONSEQUENTIAL DAMAGES FOR ANY REASON RELATED TO THIS SOFTWARE, EVEN IF RENESAS OR
* ITS AFFILIATES HAVE BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES.
* Renesas reserves the right, without notice, to make changes to this software and to discontinue the availability
* of this software. By using this software, you agree to the additional terms and conditions found by accessing the
* following link:
* http://www.renesas.com/disclaimer
*
* Copyright (C) 2011, 2019 Renesas Electronics Corporation. All rights reserved.
***********************************************************************************************************************/

/***********************************************************************************************************************
* File Name    : bsp.c
* Version      : CodeGenerator for RL78/G14 V2.05.04.02 [20 Nov 2019]
* Device(s)    : R5F104ML
* Tool-Chain   : CCRL
* Description  : This file implements device driver for INTC module.
* Creation Date: 6/21/2020
***********************************************************************************************************************/

/***********************************************************************************************************************
Includes
***********************************************************************************************************************/
#include <r_cg_macrodriver.h>
#include <r_cg_userdefine.h>
#include "bsp.h"
#include "r_cg_serial.h"
#include "r_cg_pfdl.h"
#include "utility.h"

/***********************************************************************
* @Global Variables
***********************************************************************/
//uint16_t tm_100ms_5ms_cnt = 0;
uint8_t g_dflash_write = 0;

//uint8_t id_18FE5131[1] = { 0, };
uint8_t dflash_buf[4] = { 0 };

// E.O.L
uint8_t g_swrc2avn; // 0: DISABLE, 1: ENABLE
uint8_t g_baudrate; // 0: 500kBPS, 1: 250kBPS

/***********************************************************************************************************************
* Function Name: led_init
* Description  : This function enables the operation of LED0 and LED1 on the user board.
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/
void led_init(void)
{
	PM1 &= PM1_2_MODE_OUTPUT;
	PM1 &= PM1_3_MODE_OUTPUT;
	PM8 &= PM8_2_MODE_OUTPUT;

    	led_control(LED_ON);
}

/***********************************************************************************************************************
* Function Name: led_control
* Description  : This function enables the control of LED0 and LED1 on the user board.
* Arguments    : leds_t led
* 				 led_state_t state
* Return Value : None
***********************************************************************************************************************/
void led_control(led_state_t state)
{
    switch (state)
    {
    case LED_ON:
        P7 |= LED1_PIN;
        break;

    case LED_OFF:
        P7 &= ~LED1_PIN;
        break;

    case LED_TOGGLE:
        if (P7 & LED1_PIN) {
            P7 &= ~LED1_PIN;
        }
        else {
            P7 |= LED1_PIN;
        }
        break;

    default:
        break;
    }
}

/***********************************************************************************************************************
* Function Name: wdg_init
* Description  : This function enables the operation of the external watchdog on the user board.
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/
void wdg_init(void)
{
	volatile uint16_t i;

	/* Activate the external watchdog by generating falling edge. */
	PM3 &= PM3_0_MODE_OUTPUT;
	P3 |= WDI_PIN;
	for (i = 0; i < 10000; i ++) ;
	P3 &= ~WDI_PIN;
}

/***********************************************************************************************************************
* Function Name: wdg_toggle_wdi
* Description  : This function toggles WDI of the external watchdog on the user board.
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/
void wdg_toggle_wdi(void)
{
	P3 ^= WDI_PIN;
}

/***********************************************************************
* 
***********************************************************************/
void debug_send(char * str)
{
#if 0
	if (R_UART0_Send((uint8_t *)str, strlen(str)) == MD_OK) {
		;
	}
#endif
}

/***********************************************************************
* 
***********************************************************************/
void send_debug(uint8_t *tx_debug, uint8_t *tx_buf)
{
#if 0
	tx_buf[0] = tx_debug[0];
	tx_buf[1] = tx_debug[1];
	tx_buf[2] = tx_debug[2];
	tx_buf[3] = tx_debug[3];
	tx_buf[4] = 0xBB;
	
	R_UART0_Send(tx_buf, UART_RESPONSE_LENGTH);
#endif
}

#if 0
/***********************************************************************
* Data Flash : The address range is from 0x0000 to 0x0FFF
***********************************************************************/
pfdl_status_t dflash_write(uint16_t index, uint8_t *dfbuf, uint8_t len)
{
	pfdl_status_t gFdlResult;
	
	//R_FDL_Open();
	R_FDL_Erase(0);
	
	gFdlResult= R_FDL_Write(index, dfbuf, len);
	
	//R_FDL_Close();
	
	return gFdlResult;
}

/***********************************************************************
* Data Flash : The address range is from 0x0000 to 0x0FFF
***********************************************************************/
pfdl_status_t dflash_read(uint16_t index, uint8_t *dfbuf, uint8_t len)
{
	pfdl_status_t gFdlResult;

	//R_FDL_Open();

	gFdlResult = R_FDL_Read(index, dfbuf, len);
	
	//R_FDL_Close();

	return gFdlResult;
}
#endif
