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
* Copyright (C) 2012, 2018 Renesas Electronics Corporation. All rights reserved.
***********************************************************************************************************************/

/***********************************************************************************************************************
* File Name    : r_cg_cgc.c
* Version      : CodeGenerator for RL78/F13 V2.03.02.05 [30 May 2018]
* Device(s)    : R5F10BLG
* Tool-Chain   : CCRL
* Description  : This file implements device driver for CGC module.
* Creation Date: 2026-12-01
***********************************************************************************************************************/

/***********************************************************************************************************************
Includes
***********************************************************************************************************************/
#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"
/* Start user code for include. Do not edit comment generated here */
/* End user code. Do not edit comment generated here */
#include "r_cg_userdefine.h"

/***********************************************************************************************************************
Pragma directive
***********************************************************************************************************************/
/* Start user code for pragma. Do not edit comment generated here */
/* End user code. Do not edit comment generated here */

/***********************************************************************************************************************
Global variables and functions
***********************************************************************************************************************/
/* Start user code for global. Do not edit comment generated here */
/* End user code. Do not edit comment generated here */

/***********************************************************************************************************************
* Function Name: R_CGC_Create
* Description  : This function initializes the clock generator.
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/
void R_CGC_Create(void)
{
    volatile uint32_t w_count;
    uint8_t           temp_stab_set;
    uint8_t           temp_stab_wait; 

    /* Set fSL */
    SELLOSC = 1U;
    /* Set fMX */
    CMC = _40_CGC_HISYS_OSC | _00_CGC_SUB_PORT | _00_CGC_SYSOSC_UNDER10M | _00_CGC_SUBMODE_DEFAULT;
    OSTS = _05_CGC_OSCSTAB_SEL15;
    MSTOP = 0U;
    temp_stab_set = _FC_CGC_OSCSTAB_STA15;

    do
    {
        temp_stab_wait = OSTC;
        temp_stab_wait &= temp_stab_set;
    }
    while (temp_stab_wait != temp_stab_set);

    /* Set fMAIN */
    MCM0 = 0U;
    MDIV = _00_CGC_FMP_DIV_DEFAULT;

    /* Set fMP to clock through mode */
    //SELPLL = 0U;
    SELPLL = 1U;

    /* Set fSUB */
    XTSTOP = 1U;
    /* Set fCLK */
    CSS = 0U;
    /* Set fIH */
    HIOSTOP = 0U;
    /* Set RTC clock source */
    RTCCL = _00_CGC_RTC_FMX | _42_CGC_RTC_DIV122;
    /* Set Timer RD clock source to fCLK, fMP */
    TRD_CKSEL = 0U;
    /* Set INTCLM low priority */
    CLMPR1 = 1U;
    CLMPR0 = 1U;
    /* Set INTRAM high priority */
    RAMPR1 = 0U;
    RAMPR0 = 0U;
    /* Set INTSPM low priority */
    SPMPR1 = 1U;
    SPMPR0 = 1U;
}

/***********************************************************************************************************************
* Function Name: R_CGC_ClockMonitor_Start
* Description  : This function starts CGC clock monitor operation.
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/
void R_CGC_ClockMonitor_Start(void)
{
    CLMIF = 0U;                          /* clear INTCLM interrupt flag */
    CLMMK = 0U;                          /* enable INTCLM interrupt */
}

/***********************************************************************************************************************
* Function Name: R_CGC_ClockMonitor_Stop
* Description  : This function stops CGC clock monitor operation.
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/
void R_CGC_ClockMonitor_Stop(void)
{
    CLMMK = 1U;                          /* disable INTCLM interrupt */
    CLMIF = 0U;                          /* clear INTCLM interrupt flag */
}

/***********************************************************************************************************************
* Function Name: R_CGC_StackPointer_Start
* Description  : This function starts CGC stack pointer monitor operation.
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/
void R_CGC_StackPointer_Start(void)
{
    SPMIF = 0U;                          /* clear INTSPM interrupt flag */
    SPMMK = 0U;                          /* enable INTSPM interrupt */
}

/***********************************************************************************************************************
* Function Name: R_CGC_StackPointer_Stop
* Description  : This function stops CGC stack pointer monitor operation.
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/
void R_CGC_StackPointer_Stop(void)
{
    SPMMK = 1U;                          /* disable INTSPM interrupt */
    SPMIF = 0U;                          /* clear INTSPM interrupt flag */
}

/***********************************************************************************************************************
* Function Name: R_CGC_RAMECC_Start
* Description  : This function starts CGC RAM ECC operation.
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/
void R_CGC_RAMECC_Start(void)
{
    RAMIF = 0U;                          /* clear INTRAM interrupt flag */
    RAMMK = 0U;                          /* enable INTRAM interrupt */
}

/***********************************************************************************************************************
* Function Name: R_CGC_RAMECC_Stop
* Description  : This function stops CGC RAM ECC operation.
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/
void R_CGC_RAMECC_Stop(void)
{
    RAMMK = 1U;                          /* disable INTRAM interrupt */
    RAMIF = 0U;                          /* clear INTRAM interrupt flag */
}

/* Start user code for adding. Do not edit comment generated here */
/* End user code. Do not edit comment generated here */
