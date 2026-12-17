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
* File Name    : bsp.h
* Version      : CodeGenerator for RL78/G14 V2.05.04.02 [20 Nov 2019]
* Device(s)    : R5F104ML
* Tool-Chain   : CCRL
* Description  : This file implements device driver for BSP module.
* Creation Date: 6/21/2020
***********************************************************************************************************************/

#ifndef BSP_H
#define BSP_H

/***********************************************************************
* @Project Includes
***********************************************************************/
#include "r_cg_serial.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

//#include "pfdl.h"            /* library header file */
//#include "pfdl_types.h"      /* library header file */

/***********************************************************************************************************************
Macro definitions
***********************************************************************************************************************/
#define KEY_WAITTIME                    (8U)      /* change the waiting time according to the system */

#define PORT4_OUTPUT	    			(0x00U)
#define PM1_2_MODE_OUTPUT				(0xFBU) /* 1111 1011B */
#define PM1_3_MODE_OUTPUT				(0xF7U) /* 1111 0111B */
#define PM8_2_MODE_OUTPUT				(0xFBU) /* 1111 1011B */

#define PM3_0_MODE_OUTPUT				(0xFEU) /* 1111 1110B */

#define LED0_PIN						(0x04U) /* P1_bit.no2 0000 0100 */
#define LED1_PIN						(0x02U) /* P7_bit.no1 0000 0010 */

#define WDI_PIN							(0x01U) /* P3_bit.no0 0000 0001 */

/***********************************************************************************************************************
Typedef definitions
***********************************************************************************************************************/
typedef enum
{
	LED_ON = 0,
	LED_OFF = 1,
	LED_TOGGLE
} led_state_t;

/***********************************************************************
// @Global Variables
***********************************************************************/
//extern uint16_t tm_100ms_5ms_cnt;
extern uint8_t g_dflash_write;

//extern uint8_t id_18FE5131[1];
extern uint8_t dflash_buf[4];

// E.O.L
extern uint8_t g_swrc2avn; // EOL g_swrc2avn : 0: DISABLE, 1: ENABLE
extern uint8_t g_baudrate; // EOL g_baudrate : 0: 500kBPS, 1: 250kBPS
extern uint8_t g_baudrate; // 0: 500kBPS, 1: 250kBPS

/***********************************************************************************************************************
Global functions
***********************************************************************************************************************/
void led_init(void);
void led_control(led_state_t state);

void wdg_init(void);
void wdg_toggle_wdi(void);

void debug_send(char * str);
void send_debug(uint8_t *tx_debug, uint8_t *tx_buf);

//pfdl_status_t dflash_write(uint16_t index, uint8_t *dfbuf, uint8_t len);
//pfdl_status_t dflash_read(uint16_t index, uint8_t *dfbuf, uint8_t len);

#endif





















