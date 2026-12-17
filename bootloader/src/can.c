/***********************************************************************
* FILE        : app_can.c
* DATE        : 2022.6.01
* DESCRIPTION : CAN
* CPU TYPE    : RL78/F13
***********************************************************************/

/***********************************************************************
* @Project Includes
***********************************************************************/
#include "r_cg_macrodriver.h"
#include "r_cg_serial.h"
#include "can.h"
#include "cmq.h"
#include "shared.h"

#include "bsp.h"

/***********************************************************************
* @Macros
***********************************************************************/
#pragma interrupt r_CAN0_ERR_interrupt(vect=INTCAN0ERR)
#pragma interrupt r_CAN0_Wakeup_interrupt(vect=INTCAN0WUP)
#pragma interrupt r_CANG_ERR_interrupt(vect=INTCANGERR)
#pragma interrupt r_CAN_Rx_interrupt(vect=INTCAN0CFR)

/***********************************************************************
* @Defines
***********************************************************************/
#define WAIT_FLAG(f)    while (!f) {}

/***********************************************************************
* @Typedefs
***********************************************************************/

/***********************************************************************
* @Global Variables
***********************************************************************/
cmq_fifo_t can_rx_fifo;

uint8_t id_18A90000[8]  = { 0, };
uint8_t id_18A90001[8]  = { 0, };

extern cmq_fifo_t can_rx_fifo;
extern cmq_fifo_t can_tx_fifo;
/***********************************************************************
* @Prototypes Of Global Functions
***********************************************************************/

/***********************************************************************
* 
***********************************************************************/
void can_init(void)
{
    PIOR4 = 0;          /* CAN port : Tx P10, Rx P11 */
    P1 |= 0x01;         /* CTxD : P10 */
    PM1 &= 0xFE;        /* CTxD(P10) is Output port */
    PM1 |= 0x02;        /* CRxD(P11) is input port */

    CAN0EN = 1;         /* CAN clock supply */
    CAN0MCKE = 1;       /* CAN module X1 clock supply */
    WAIT_FLAG((GSTS & 0x0008) == 0);

    GCTRL &= 0xFFFB;    /* goto global reset mode */
    WAIT_FLAG((GSTS & 0x0004) == 0);

    C0CTRL &= 0xFFFB;   /* goto channel reset mode */
    WAIT_FLAG((C0STSL & 0x0004) == 0);

    GCFGL = 0x0012;

    if(g_baudrate == 1)	// 250Kbps
	//if(*(volatile __far uint8_t *)(0xF1002) == 1) // 250Kbps 
	{
		C0CFGH = 0x013A;	/* SJW = 01(2Tq): b9,8   TSEG2 = 011(4Tq): b6,5,4
							   TSEG1 = 1010(11Tq): b3,2,1,0									*/
		C0CFGL = 0x0001;	/* BRP = 1(250Kbps = 8MHz / (0+2) x 1): b9 ~ 0					*/ 	
							/* 250kbps, 1bit = 16Tq, 250k x 16 = 4M,   1Tq = 4MHz/1 = 4MHz	*/
	}
    else				// g_baudrate == 0, 500Kbps
	{
		C0CFGH = 0x013A;	/* SJW = 01(2Tq): b9,8   TSEG2 = 011(4Tq): b6,5,4
						   	   TSEG1 = 1010(11Tq): b3,2,1,0									*/
		C0CFGL = 0x0000;	/* BRP = 0(500Kbps = 8MHz / (0+1) x 1): b9 ~ 0					*/ 	
							/* 500kbps, 1bit = 16Tq, 500k x 16 = 8M,   1Tq = 8MHz/1 = 8MHz	*/
	}

    /* Rx rule setting */
    GAFLCFG = 0x0006;   /* Set the number of receive rules of channel 0. */
    GRWCR   = 0x0000;

    
	
	
    /* UDS: ID is defined in shared.h */
    GAFLIDL0 = CLIENT_RECV_ID & 0xffff;
    GAFLIDH0 = 0x8000 | (((uint32_t)CLIENT_RECV_ID) >> 16); /* Extended ID & Data frame */
                        									/* GAFLLB = 0(Other CAN node Tx):b13   GAFLID = 0(ID 28~16):b12~b0 */
    GAFLML0 = 0x6060;   /* GAFLIDM = ***(ID 15~0):b15~0 */
    GAFLMH0 = 0xC000 | 0x1FFF;	/* IDE compared and RTR compared */
    GAFLPL0 = 0x8001;   /* GAFLRMV = 1(Rx buff EN):b15  GAFLRMDP = 0(Rx buffer NUM):b14~8 */
                        /* GAFLFDP4 = 0(Tx/Rx FIFO buffer0 not select):b4 */
                        /* GAFLFDP1 = 0(Rx FIFO buffer1 not select):b1 */
                        /* GAFLFDP0 = 1(Rx FIFO buffer0 select):b0 */
    GAFLPH0 = 0x0000;   /* GAFLDLC = 1***(DLC 8 byte):b15~12  GAFLPTR = 0(Rx rule label0):b11~0 */

    /* 추가할 ID 예시: 0x18A90000UL (29-bit Extended ID, Data Frame) */
    #define DEBUG_ID_0_CAN_MSG      (0x18A90000UL)

    GAFLIDL2 = (uint16_t)(DEBUG_ID_0_CAN_MSG & 0xFFFFU);			/* ID 하위 16비트 (bit 15~0) */
    GAFLIDH2 = 0x8000U | (uint16_t)((DEBUG_ID_0_CAN_MSG >> 16) & 0x1FFFU);	/* bit15: IDE=1(확장ID), bit14: RTR=0(데이터), bit12~0: ID 상위 13비트 */

    GAFLML2  = 0xFFFFU;						/* 하위 16비트 전체 비교 (특정 비트만 비교하려면 조정) */
    GAFLMH2  = 0xC000U | 0x1FFFU;					/* bit15: IDEM=1, bit14: RTRM=1, bit12~0: 상위 ID 비트 전체 비교 */

    GAFLPL2  = 0x0001U;						/* Rx FIFO0 선택 (bit0=1), Rx Buffer 미사용 시 GAFLRMV=0 */
    GAFLPH2  = 0x0000U;
    
    /* 추가할 ID 예시: 0x18A90001UL (29-bit Extended ID, Data Frame) */
    #define DEBUG_ID_1_CAN_MSG      (0x18A90001UL)

    GAFLIDL2 = (uint16_t)(DEBUG_ID_1_CAN_MSG & 0xFFFFU);			/* ID 하위 16비트 (bit 15~0) */
    GAFLIDH2 = 0x8000U | (uint16_t)((DEBUG_ID_1_CAN_MSG >> 16) & 0x1FFFU);	/* bit15: IDE=1(확장ID), bit14: RTR=0(데이터), bit12~0: ID 상위 13비트 */

    GAFLML2  = 0xFFFFU;						/* 하위 16비트 전체 비교 (특정 비트만 비교하려면 조정) */
    GAFLMH2  = 0xC000U | 0x1FFFU;					/* bit15: IDEM=1, bit14: RTRM=1, bit12~0: 상위 ID 비트 전체 비교 */

    GAFLPL2  = 0x0001U;						/* Rx FIFO0 선택 (bit0=1), Rx Buffer 미사용 시 GAFLRMV=0 */
    GAFLPH2  = 0x0000U;
    
    
    GRWCR = 0x0001;     /* RPAGE = 1(Select window 1 - Rx rule entry reg, CAN RAM test reg):b0 */

    /* Rx buffer setting */
    RFCC0 = 0x1302;
    C0CTRL |= 0x0008;
    GCTRL &= 0xFFFC;    /* got global operating mode */
    WAIT_FLAG((GSTS & 0x0001) == 0);

    RFCC0 |= 0x0001;    /* Rx FIFO buffer enable */
    C0CTRL &= 0xFFFC;   /* goto channel communication mode */
    WAIT_FLAG((C0STSL & 0x0001) == 0);
}

void can_poll(void)
{
    cmq_message_t *cmp;
    cmq_error_t err;

    if (RFSTS0 & 0x0001) {
        return;
    }

    // Take an empty queue slot
    err = cmq_get_push_slot(&can_rx_fifo, &cmp);
    if (err == CMQERR_OK) {
        uint16_t *dp;
        uint16_t *sp;
        uint8_t dlc;

        // Fill the slot with a received CAN message
        cmp->id = (((uint32_t)(RFIDH0 & 0x1FFF)) << 16) | RFIDL0;
        dlc = RMPTR0 >> 12;
        if (dlc > 8) {
            dlc = 8;
        }
        cmp->dlc = dlc;
        // Use for-statement instead of memcpy, because copy count is very small.
        dp = (uint16_t *)cmp->data;
        sp = (uint16_t *)&RFDF00;
        for (dlc = (dlc + 1) / 2; dlc > 0; dlc --) {
            *dp ++ = *sp ++;
        }
    }

    RFPCTR0 = 0x00FF;   // Move to the next FIFO buffer
}

/***********************************************************************
* 
***********************************************************************/
static void push_to_queue(uint32_t id, uint8_t *data, uint8_t dlc)
{
    cmq_message_t *cmp;
    cmq_error_t err;
	uint8_t *dst;
	uint8_t *src;

	DI();
    err = cmq_get_push_slot(&can_tx_fifo, &cmp);
	EI();
    if (err != CMQERR_OK) {
		return;
    }

    cmp->id = id;
    cmp->dlc = dlc;
	
	dst = cmp->data;
	src = data;
    while (dlc -- > 0) {
        *dst ++ = *src ++;
    }
    //rmemcpy(cmp->data, data, cmp->dlc);
}


#define TIME_50ms_5ms	10
#define TIME_100ms_5ms	20
uint16_t tm_CAN_50ms_5ms_cnt = 0;
uint16_t tm_CAN_100ms_5ms_cnt = 0;
void CAN_Tx_control(void){
	uint8_t i;
	
	/* Period : 50msec */
	++tm_CAN_50ms_5ms_cnt;
	if(tm_CAN_50ms_5ms_cnt >= TIME_50ms_5ms){
		tm_CAN_50ms_5ms_cnt = 0;
		
		//d_aebs2_checksum_counter();
		can_tx_req(DEBUG_ID_0_CAN_MSG, id_18A90000);
	}
	else{
		;
	}
	
	/* Period : 50msec */
	++tm_CAN_100ms_5ms_cnt;
	if(tm_CAN_100ms_5ms_cnt >= TIME_100ms_5ms){
		tm_CAN_100ms_5ms_cnt = 0;
		
		//d_aebs2_checksum_counter();
		can_tx_req(DEBUG_ID_1_CAN_MSG, id_18A90001);
	}
	else{
		;
	}
	
	for (i = 0; i < 1; i ++) {
	    cmq_message_t *cmp;
	    cmq_error_t err;

	    err = cmq_get_pull_slot(&can_tx_fifo, &cmp);
	    if (err != CMQERR_OK) {
			break;
	    }

		can_tx_req_with_dlc(cmp->id, 8, cmp->data);
	}
}

/***********************************************************************
* slot : 0, 1, 2, 3
***********************************************************************/
uint8_t can_tx_req_with_dlc(uint32_t xid, uint8_t dlc, uint8_t *data)
{
	volatile unsigned char __near *tmr8p;
	volatile unsigned short __near *tmr16p;
	//uint16_t *sp = (uint16_t *)data;
	static int8_t slot = 0;

	tmr8p = &TMSTS0;
	tmr8p += slot;
	*tmr8p &= 0xF9u;	/* Tx result flag clear */
	WAIT_FLAG(((*tmr8p)&0x06u) == 0);

	tmr16p = &TMIDL0;
	tmr16p += (slot * 8);

	// TMIDL0
	*tmr16p ++ = (xid & 0xFFFF);
	// TMIDH0
	*tmr16p ++ = 0x8000 | ((xid) >> 16);	/* TMIDE = 0(Standard ID):b15 */
	// Move to TMPTR0
	tmr16p ++;
	// TMPTR0
	*tmr16p ++ = (dlc << 12);
	
	// TMF00L
#if 0
	for(dlc = (dlc + 1) / 2 ; dlc > 0; dlc --) {
		*tmr16p ++ = *sp ++;
	}
#else
	tmr8p = (uint8_t *)tmr16p;
	for( ; dlc > 0; dlc --) {
		*tmr8p ++ = *data ++;
	}
#endif

	tmr8p = &TMC0;
	tmr8p += slot;
	*tmr8p |= 0x01;	/* Tx request */

	/* Change to the next slot */
	slot = (slot + 1) % RL78F_TX_SLOT_MAX;

	return 0;
}

/***********************************************************************
* 
***********************************************************************/
uint8_t can_tx_req(uint32_t xid, uint8_t bytes[8])
{
	push_to_queue(xid, bytes, 8);
	//return can_tx_req_with_dlc(xid, 8, bytes);
}

/***********************************************************************
* 
***********************************************************************/
static void __near r_CAN0_ERR_interrupt(void)
{
    C0ERFLLH = 0;
}

/***********************************************************************
* 
***********************************************************************/
static void __near r_CAN0_Wakeup_interrupt(void)
{
}

/***********************************************************************
* 
***********************************************************************/
static void __near r_CANG_ERR_interrupt(void)
{
    GERFLL = 0;
}

/***********************************************************************
* 
***********************************************************************/
static void __near r_CAN_Rx_interrupt(void)
{
}

/***********************************************************************
* slot : 0, 1, 2, 3
***********************************************************************/
uint8_t can_send(uint32_t xid, uint8_t dlc, uint8_t *data)
{
    uint8_t __near *tmr8p;
    uint16_t __near *tmr16p;
    uint16_t *sp = (uint16_t *)data;
    static int8_t slot = 0;

    tmr8p = &TMSTS0;
    tmr8p += slot;
    *tmr8p &= 0xF9u; /* Tx result flag clear */
    WAIT_FLAG(((*tmr8p)&0x06u) == 0);

    tmr16p = &TMIDL0;
    tmr16p += (slot * 8);

    // TMIDL0
    *tmr16p ++ = (xid & 0xFFFF);
    // TMIDH0
    *tmr16p ++ = 0x8000 | ((xid) >> 16); /* TMIDE = 0(Standard ID):b15 */
    // Move to TMPTR0
    tmr16p ++;
    // TMPTR0
    *tmr16p ++ = (dlc << 12);

    // TMF00L
    for(dlc = (dlc + 1) / 2 ; dlc > 0; dlc --) {
        *tmr16p ++ = *sp ++;
    }

    tmr8p = &TMC0;
    tmr8p += slot;
    *tmr8p |= 0x01;       /* Tx request */

    /* Change to the next slot */
    slot = (slot + 1) % RL78F_TX_SLOT_MAX;

    return 0;
}

/***********************************************************************
* 
***********************************************************************/
