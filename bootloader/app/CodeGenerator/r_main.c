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
* File Name    : r_main.c
* Version      : CodeGenerator for RL78/F13 V2.03.02.05 [30 May 2018]
* Device(s)    : R5F10BLG
* Tool-Chain   : CCRL
* Description  : This file implements main function.
* Creation Date: 2026-12-01
***********************************************************************************************************************/

/***********************************************************************************************************************
Includes
***********************************************************************************************************************/
#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"
#include "r_cg_pfdl.h"
#include "r_cg_port.h"
#include "r_cg_serial.h"
#include "r_cg_adc.h"
#include "r_cg_timer.h"
#include "r_cg_wdt.h"
/* Start user code for include. Do not edit comment generated here */
#include "bsp.h"
#include "utility.h"
#include "flash_interface.h"
#include "can.h"
#include "server.h"
#include "port.h"
#include "isotp.h"
#include "cmq.h"

#include "r_cg_userdefine.h"

/* Added AESF code... at 26.5.15 */
//#include "ask.h"
//#include "version.h"
#include "aesf_app_info.h"
#include "aesf_host_api.h"
#include "aesf_types.h"
#include "aesf_crypto_ecc.h"
#include "aesf_crypto_hash.h"
#include "aesf_crypto_prng.h"
//#include "aesf_crypto_sha.h"
#include "aesf_key_management.h"
#include "aesf_security_secureaccess.h"
#include "aesf_security_secureboot.h"
#include "aesf_security_securedebug.h"
#include "aesf_security_securelock.h"


#include "can.h"
/* End user code. Do not edit comment generated here */


/***********************************************************************************************************************
Pragma directive
***********************************************************************************************************************/
/* Start user code for pragma. Do not edit comment generated here */
/* End user code. Do not edit comment generated here */

/***********************************************************************************************************************
Global variables and functions
***********************************************************************************************************************/
/* Start user code for global. Do not edit comment generated here */
uint8_t uart_rcv_buffer[UART_PACKET_LENGTH];
uint8_t uart_response[UART_RESPONSE_LENGTH];

//cmq_fifo_t can_rx_fifo;
cmq_fifo_t can_tx_fifo;

void bl_main(void);
void EOL_read(void);

extern void CAN_Tx_control(void);

void Run_Firmware_Signature_Check(void);
/* End user code. Do not edit comment generated here */
void R_MAIN_UserInit(void);

/***********************************************************************************************************************
* Function Name: main
* Description  : This function implements main function.
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/
void main(void)
{
    R_MAIN_UserInit();
    /* Start user code. Do not edit comment generated here */
    bl_main();    
    /* End user code. Do not edit comment generated here */
}

/***********************************************************************************************************************
* Function Name: R_MAIN_UserInit
* Description  : This function adds user code before implementing main function.
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/
void R_MAIN_UserInit(void)
{
    /* Start user code. Do not edit comment generated here */
    uint8_t err;
    
    wdg_init();
    led_init();
    
    R_TMR_RJ0_Start();
    EOL_read();
    can_init();
    
    portSetup(0, (char **)0);
    init_server_nonblocking();
    
    //init_fcl();
    //err = AESF_Initialize();
    
    EI();
    
    Run_Firmware_Signature_Check();
    
    /* End user code. Do not edit comment generated here */
}


typedef uint8_t Std_ReturnType;

#ifndef E_OK
#define E_OK                        0u
#endif

#ifndef E_NOT_OK
#define E_NOT_OK                    1u
#endif

#ifndef E_CONTINUE
#define E_CONTINUE                  3u
#endif

/* 대상 펌웨어 영역 (0x6000 ~ 0xDDFF => 0x7E00 bytes) */
#define FW_VERIFY_START_ADDR        0x6000u
#define FW_VERIFY_END_ADDR          0xDDFFu
#define FW_VERIFY_BYTE_LEN          ((FW_VERIFY_END_ADDR - FW_VERIFY_START_ADDR) + 1u)

/* 0x6000~0xDDFF 직후 주소(0xDE00u)부터  R(32B) + S(32B) = 64B 배치 가정 한다.  */
#define FW_SIG_BLOCK_START_ADDR     (FW_VERIFY_END_ADDR + 1u)	//0xDDFFu + 1 = 0xDE00u
#define ECDSA_P256_COORD_LEN        32u
#define FW_SIG_R_ADDR               FW_SIG_BLOCK_START_ADDR
#define FW_SIG_S_ADDR               (FW_SIG_R_ADDR + ECDSA_P256_COORD_LEN) 

/* 공개키 저장 슬롯 주소  */
#define ECC_PUBKEY_SLOT_ADDR        0x1C00u

/* 암호화 서명 길이 정의  */
#define AESF_ECC_BYTE_SIZE          32u
#define SHA256_DIGEST_BYTE_LEN      32u
#define SHA256_MAX_CHUNK_LEN        1024u
#define ECDSA_MAX_UPDATE_LOOPS      1024u

/* 검증 실패 사유 코드(서명로드 실패 코드 추가) */
#define SIG_ERR_NONE                0x00u
#define SIG_ERR_CTX_INIT            0x01u
#define SIG_ERR_KEY_LOAD            0x02u
#define SIG_ERR_SHA_FAIL            0x03u
#define SIG_ERR_SIG_LOAD            0x04u
#define SIG_ERR_ECDSA_API_FAIL      0x05u
#define SIG_ERR_ECDSA_INVALID       0x06u

extern uint32_t KEY_ADDRESS;
extern uint8_t id_18A90000[8];

static AESF_Ctx_t *g_aesf_ctx = NULL;
static AESF_Ctx_t g_aesf_ctx_storage;

static const uint8_t g_init_pub_x[AESF_ECC_BYTE_SIZE] = {
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u,
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u,
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u,
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u
};

static const uint8_t g_init_pub_y[AESF_ECC_BYTE_SIZE] = {
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u,
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u,
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u,
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u
};

static uint8_t g_fw_sig_r[ECDSA_P256_COORD_LEN] = { 0u };
static uint8_t g_fw_sig_s[ECDSA_P256_COORD_LEN] = { 0u };

/*

*/
static void Service_Watchdog_And_Status(void)
{
    wdg_toggle_wdi();
    led_control(LED_TOGGLE);
}

static void Cleanup_Sha_Session(void)
{
    Service_Watchdog_And_Status();
}

static void Cleanup_Ecdsa_Session(AESF_EccVerify_Ctx *evCtx)
{
    if (evCtx != NULL)
    {
        memset(evCtx, 0x00u, sizeof(*evCtx));
    }
    Service_Watchdog_And_Status();
}
/* ECDSA 서명 좌표(R,S) 가 실제 기록된 값인지 미리 검증 */
static uint8_t Is_Coord_Blank(const uint8_t *buf, uint16_t len)
{
    uint16_t i;
    uint8_t allFF = 1u;
    uint8_t all00 = 1u;

    if ((buf == NULL) || (len == 0u))
    {
        return 1u;
    }

    for (i = 0u; i < len; i++)
    {
        if (buf[i] != 0xFFu)
        {
            allFF = 0u;
        }
        if (buf[i] != 0x00u)
        {
            all00 = 0u;
        }
    }

    return (uint8_t)(((allFF != 0u) || (all00 != 0u)) ? 1u : 0u);
}

/* 플래시 영역(기본 0xDE00u~0xDE3Fu)에서 ECDSA-P256 서명  R, S 로드  */
static Std_ReturnType Load_Firmware_Ecdsa_Signature(uint32_t sigStartAddr)
{
    const uint8_t *pSrcR;
    const uint8_t *pSrcS;

    if (sigStartAddr > (0xFFFFFFFFu - (ECDSA_P256_COORD_LEN * 2u)))
    {
        return E_NOT_OK;
    }
    /* 소스 플래시 포인터 계산 */
    pSrcR = (const uint8_t *)sigStartAddr;
    pSrcS = (const uint8_t *)(sigStartAddr + ECDSA_P256_COORD_LEN);

    memset(g_fw_sig_r, 0x00u, ECDSA_P256_COORD_LEN);
    memset(g_fw_sig_s, 0x00u, ECDSA_P256_COORD_LEN);

    Service_Watchdog_And_Status();
    memcpy(g_fw_sig_r, pSrcR, ECDSA_P256_COORD_LEN);
    memcpy(g_fw_sig_s, pSrcS, ECDSA_P256_COORD_LEN);

    if ((Is_Coord_Blank(g_fw_sig_r, ECDSA_P256_COORD_LEN) != 0u) ||
        (Is_Coord_Blank(g_fw_sig_s, ECDSA_P256_COORD_LEN) != 0u))
    {
        /* 공백 검사 및 실패 시 버퍼 클리어 */
        memset(g_fw_sig_r, 0x00u, ECDSA_P256_COORD_LEN);
        memset(g_fw_sig_s, 0x00u, ECDSA_P256_COORD_LEN);
        return E_NOT_OK;
    }

    return E_OK;
}

/* 
   대상 주소(0x1C00U)가 비어 있는지(0xFF 또는 0x00으로만 채워졌는지)확인 
*/
static uint8_t Is_EccPublicKey_Blank(const AESF_Ecckey_Info_t *keyInfo)
{
    uint16_t idx;
    uint8_t allFF = 1u;
    uint8_t all00 = 1u;

    if (keyInfo == NULL)
    {
        return 1u;
    }

    for (idx = 0u; idx < AESF_ECC_BYTE_SIZE; idx++)
    {
        if ((keyInfo->pubKeyX[idx] != 0xFFu) || (keyInfo->pubKeyY[idx] != 0xFFu))
        {
            allFF = 0u;
        }
        if ((keyInfo->pubKeyX[idx] != 0x00u) || (keyInfo->pubKeyY[idx] != 0x00u))
        {
            all00 = 0u;
        }
    }

    return (uint8_t)(((allFF != 0u) || (all00 != 0u)) ? 1u : 0u);
}

/* 기존 키 기록 여부를 선조회해 writeIfNeeded(1u: 기록 필요, 0u: 기록 생략) 결정  */
static uint8_t Decide_WriteIfNeeded(void)
{
    AESF_Ecckey_Info_t currentKey;
    Std_ReturnType readRet;

    KEY_ADDRESS = ECC_PUBKEY_SLOT_ADDR;
    memset(&currentKey, 0x00u, sizeof(currentKey));

    /* 기존 공개키 조회 */
    readRet = AESF_GetEccPublicKey(NULL, &currentKey);
    if (readRet != E_OK)
    {
	/* 슬롯이 초기화 되지 않았거나 읽기 조건이 맞지 않아 E_OK가 아닐 경우,
         * 기록 시도가 필요한 상태로 보고 1u 반환 */
        return 1u;
    }

    /* AESF_GetEccPublicKey가 E_OK 를 반환했더라도, pubKeyX와 pubKeyY가 
     * 전부 0xFFu(소거상태)이거나 전부 0x00(미기록 상태)라면 유효한 공개키가 
     * 없는 것으로 간주 1u 반환 */
    if (Is_EccPublicKey_Blank(&currentKey) != 0u)
    {
        return 1u;
    }
    /* 위 조건에 해당하지 않으면 이미 공개키가 기록된 상태 0u를 반환해 중복 프로비저닝 회피 */
    return 0u;
}

/* 공개 키 프로비저닝(선택) 후 저장된 공개키를 outKeyInfo에 로드 */
static Std_ReturnType Provision_And_Load_EccPublicKey(
    AESF_Ecckey_Info_t *outKeyInfo,
    uint8_t writeIfNeeded)
{
    Std_ReturnType ret = E_OK;
    Std_ReturnType setRet = E_OK;
    uint16_t errCode = 0u;
    AESF_Ecckey_Info_t keyInfo;

    if (outKeyInfo == NULL)
    {
        return E_NOT_OK;
    }

    KEY_ADDRESS = ECC_PUBKEY_SLOT_ADDR;

    if (writeIfNeeded != 0u)
    {
        /* Flash 기록 API(AESF_SetEccKey) 사용 전 필수 초기화 (fCLK = 32 MHz 전제) */
        Service_Watchdog_And_Status();
        if (AESF_Initialize() != E_OK)
        {
            return E_NOT_OK;
        }

        if (AESF_IsServiceInit() != E_OK)
        {
            return E_NOT_OK;
        }

        memset(&keyInfo, 0x00u, sizeof(keyInfo));
        memcpy(keyInfo.pubKeyX, g_init_pub_x, AESF_ECC_BYTE_SIZE);
        memcpy(keyInfo.pubKeyY, g_init_pub_y, AESF_ECC_BYTE_SIZE);

        Service_Watchdog_And_Status();
        setRet = AESF_SetEccKey(NULL, &keyInfo);
        if (setRet != E_OK)
        {
            errCode = AESF_GetLastErrCode();
            id_18A90000[6] = (uint8_t)((errCode >> 8) & 0xFFu);
            id_18A90000[7] = (uint8_t)(errCode & 0xFFu);
        }
    }

    memset(outKeyInfo, 0x00u, sizeof(*outKeyInfo));
    ret = AESF_GetEccPublicKey(NULL, outKeyInfo);
    if (ret != E_OK)
    {
        return ret;
    }

    if (setRet != E_OK)
    {
        return setRet;
    }

    return E_OK;
}

/* 대상 메모리 영역의 SHA-256 다이제스트 계산 (SUF 루프) */
/* 대상 메모리 영역의 SHA-256 다이제스트 계산 (호출자 1024바이트 청크 분할) */
static Std_ReturnType Compute_Memory_Sha256(
    const uint8_t *pData,
    uint32_t dataLen,
    uint8_t *outDigest,
    uint32_t *outDigestLen)
{
    Std_ReturnType ret = E_NOT_OK;
    const uint8_t *pCurData = pData;
    uint32_t remLen = dataLen;
    uint32_t chunkLen = 0u;
    uint32_t digestSize = SHA256_DIGEST_BYTE_LEN;

    if ((pData == NULL) || (dataLen == 0u) || (outDigest == NULL) || (outDigestLen == NULL))
    {
        return E_NOT_OK;
    }

    ret = AESF_ShaStart(NULL, AESF_HASH_SHA_256);
    if (ret != E_OK)
    {
        Cleanup_Sha_Session();
        return ret;
    }

    while (remLen > 0u)
    {
        chunkLen = (remLen > SHA256_MAX_CHUNK_LEN) ? SHA256_MAX_CHUNK_LEN : remLen;

        Service_Watchdog_And_Status();

        ret = AESF_ShaUpdate(NULL, (uint8_t *)pCurData, chunkLen);
        if (ret != E_OK)
        {
            Cleanup_Sha_Session();
            return ret;
        }

        pCurData += chunkLen;
        remLen -= chunkLen;
    }

    ret = AESF_ShaFinish(NULL, outDigest, &digestSize);
    if (ret != E_OK)
    {
        Cleanup_Sha_Session();
        return ret;
    }

    *outDigestLen = digestSize;
    return E_OK;
}

/* 계산된 다이제스트와 공개키(loadedKey) 기반  ECDSA-P256 검증 (SUF 루프) */
static Std_ReturnType Verify_Digest_With_EcdsaP256(
    const AESF_Ecckey_Info_t *loadedKey,
    uint8_t *digest,
    uint16_t digestLen,
    uint8_t *sigR,
    uint8_t *sigS,
    uint8_t *outVerifyResult)
{
    Std_ReturnType ret = E_NOT_OK;
    uint8_t stepResult = 0u;
    uint16_t loopCount = 0u;
    AESF_EccVerify_Ctx ev_ctx;

    if ((loadedKey == NULL) || (digest == NULL) ||(sigR == NULL) || (sigS == NULL) || (outVerifyResult == NULL))
    {
        return E_NOT_OK;
    }
    /* 검증 결과를 기본 0 으로 초기화하고 검증 컨텍스트 구조체를 초기화 한다. */
    *outVerifyResult = 0u;
    memset(&ev_ctx, 0x00u, sizeof(ev_ctx));

    KEY_ADDRESS = ECC_PUBKEY_SLOT_ADDR;
    /* ev_ctx.curve = AESF_ECC_P256 으로 타원 곡선을 p_256로 지정 */
    ev_ctx.curve = AESF_ECC_P256;
    ev_ctx.digest = digest;	
    ev_ctx.digLen = digestLen;
    ev_ctx.sign.r = sigR;
    ev_ctx.sign.s = sigS;

    Service_Watchdog_And_Status();
    ret = AESF_EccEcdsaVerifyStart(NULL, &ev_ctx, &stepResult);
    if (ret != E_OK)
    {
        Cleanup_Ecdsa_Session(&ev_ctx);
        return ret;
    }

    do
    {
        Service_Watchdog_And_Status();
        ret = AESF_EccEcdsaVerifyUpdate(NULL, &ev_ctx, &stepResult);
        loopCount++;
    } while ((ret == E_CONTINUE) && (loopCount < ECDSA_MAX_UPDATE_LOOPS));

    if (ret != E_OK)
    {
        Cleanup_Ecdsa_Session(&ev_ctx);
        return ret;
    }

    stepResult = 0u;
    ret = AESF_EccEcdsaVerifyFinish(NULL, &ev_ctx, &stepResult);
    if (ret != E_OK)
    {
        Cleanup_Ecdsa_Session(&ev_ctx);
        return ret;
    }

    /* 성공시 *outVerifyResult = stepResult; 로 검증 결과 전달 */
    *outVerifyResult = stepResult;
    memset(&ev_ctx, 0x00u, sizeof(ev_ctx));
    return E_OK;
}

/* 키 로드 또는 서명 검증 실패 시 안전 상태 진입 */
static void Handle_Signature_Verify_Failure(uint8_t failReason)
{
    id_18A90000[4] = failReason;

    while (1)
    {
        Service_Watchdog_And_Status();
    }
}


#define FW_APP_ENTRY_ADDR         (0x6000uL)
#define ECDSA_VERIFY_RESULT_VALID (1u)

typedef void (* __far app_entry_t)(void);

static void Jump_To_Application(uint32_t appStartAddr)
{
    app_entry_t pAppEntry = (app_entry_t)appStartAddr;

    Service_Watchdog_And_Status();
    __DI();

    /* 부트로더에서 사용한 주변장치 인터럽트 마스크(MKxx) 설정 및 요구 플래그(IFxx) 클리어 */
    /* 예: MK1L |= ...; IF1L &= ...; */

    pAppEntry();

    /* 점프 실패/반환 시 안전 대기 */
    while (1u)
    {
        Service_Watchdog_And_Status();
    }
}

/* 펌웨어 서명 검증 전체 실행 진입점 (서명 로드 단계 통합) */
void Run_Firmware_Signature_Check(void)
{
    AESF_Ecckey_Info_t loadedKey;
    uint8_t digest[SHA256_DIGEST_BYTE_LEN];
    uint32_t digestLen = SHA256_DIGEST_BYTE_LEN;
    uint8_t writeIfNeeded = 0u;
    uint8_t ecdsaResult = 0u;
    Std_ReturnType status = E_NOT_OK;

    const uint8_t *pFwData = (const uint8_t *)FW_VERIFY_START_ADDR;
    const uint32_t fwLen = (uint32_t)FW_VERIFY_BYTE_LEN;

    memset(&loadedKey, 0x00u, sizeof(loadedKey));
    memset(digest, 0x00u, sizeof(digest));
    id_18A90000[4] = SIG_ERR_NONE;
    
    /* 플래시 키 슬롯(ECC_PUBKEY_SLOT_ADDR,0x1C00u)에 유효한 ECC 공개키가 이미 기록되어 있는지 미리 확인 
     * 공개키 기록(AESF_SetEccKey)이 필요한지 생략할지 결정하는 정적 함수 */
    writeIfNeeded = Decide_WriteIfNeeded();
    /* 대상 ECC 공개키 슬롯(KEY_ADDRESS = ECC_PUBKEY_SLOT_ADDR, 0x1C00u)에 대해 필요시
     * (writeIfNeeded != 0u)초기 공개키를 플래시에 기록하고 
     * 최종적으로 저장된 공개키를 읽어 outKeyInfo에 채워 주는 정적 함수 */
    status = Provision_And_Load_EccPublicKey(&loadedKey, writeIfNeeded);
    if (status != E_OK)
    {
        Handle_Signature_Verify_Failure(SIG_ERR_KEY_LOAD);
        return;
    }
    /* 지정된 메모리 영역(pData,길이 dataLen)의 데이터
     * 정해진 청크 크기(1024바이트)로 나누어 분할 해시 연산 수행 
     * 최종 SHA-256 다이제스트(32바이트)를 
     * 출력 버퍼(outDigest)와 길이 포인터(outDigestLen)에 기록 하는 정적 함수 */
    status = Compute_Memory_Sha256(pFwData, fwLen, digest, &digestLen);
    if (status != E_OK)
    {
        Handle_Signature_Verify_Failure(SIG_ERR_SHA_FAIL);
        return;
    }
    /* 플래시 메모리 서명 영역 (0xDE00u ~ 0xDE3Fu)에서 
     * ECDSA-P256 서명 파라미터 R과 S 를 읽어 전역 버퍼(g_fw_sig_r,g_fw_sig_s)에 저장 
     * 비어 있는 값(0xFF or 0x00)인지 검사하는 정적(static) 함수
     * FW_SIG_BLOCK_START_ADDR     (FW_VERIFY_END_ADDR + 1u)	//0xDDFFu + 1 = 0xDE00u
     */
    status = Load_Firmware_Ecdsa_Signature(FW_SIG_BLOCK_START_ADDR);
    if (status != E_OK)
    {
        Handle_Signature_Verify_Failure(SIG_ERR_SIG_LOAD);
        return;
    }
    /* SHA-256 다이제스트(digest)와 플래시에서 불러온 ECDSA-P256 서명(sigR, sigS)을 
       기준으로 P-256 곡선 서명 검증(Start → Update 반복 → Finish)을 수행
       최종 검증 판정 결과(*outVerifyResult)를 반환하는 정적(static) 함수 */
    status = Verify_Digest_With_EcdsaP256(
        &loadedKey,
        digest,
        (uint16_t)digestLen,
        g_fw_sig_r,
        g_fw_sig_s,
        &ecdsaResult	//성공시 *outVerifyResult = stepResult; 로 검증 결과 전달
    );
    
    /* 민감 버퍼 정리  */
    memset(digest, 0x00u, sizeof(digest));
    
    /* API 실행 실패 분기 */
    if (status != E_OK)
    {
	memset(g_fw_sig_r, 0x00u, ECDSA_P256_COORD_LEN);
        memset(g_fw_sig_s, 0x00u, ECDSA_P256_COORD_LEN);
        Handle_Signature_Verify_Failure(SIG_ERR_ECDSA_API_FAIL);
        return;
    }
         
    /* 서명 무효(ecdsaResult 불일치) 분기 -> 안전 루프 진입 */
    if (ecdsaResult != 1u)
    {
	memset(g_fw_sig_r, 0x00u, ECDSA_P256_COORD_LEN);
        memset(g_fw_sig_s, 0x00u, ECDSA_P256_COORD_LEN);
        Handle_Signature_Verify_Failure(SIG_ERR_ECDSA_INVALID);
        return;
    }
    
    /* 서명 검증 통과 분기 -> 서명 버퍼 정리 후 0x6000u 애플리케이션 진입  */
    memset(g_fw_sig_r, 0x00u, ECDSA_P256_COORD_LEN);
    memset(g_fw_sig_s, 0x00u, ECDSA_P256_COORD_LEN);
    Service_Watchdog_And_Status();
    
    Jump_To_Application(FW_APP_ENTRY_ADDR);
}

void bl_main(void){

	uint16_t wdi_count = 0;
	
	while (1U)
    	{
		can_poll();
		
		run_server_nonblocking();

	        if((wdi_count % 0x8000) == 0x7FFF)
	        {
	                /* Prevent watchdog reset even if there is no UART communication */
	                wdg_toggle_wdi();
	                led_control(LED_TOGGLE);
			
			CAN_Tx_control();
	        }
	        wdi_count ++;
	    
        	led_control(LED_TOGGLE);
    	}
}

void EOL_read(void)
{	
	dflash_buf[0] = *(volatile __far uint8_t *)(0xF1000);
	dflash_buf[1] = *(volatile __far uint8_t *)(0xF1001);
	dflash_buf[2] = *(volatile __far uint8_t *)(0xF1002);
	dflash_buf[3] = *(volatile __far uint8_t *)(0xF1003);
	
	// EOL g_swrc2avn : 0: DISABLE, 1: ENABLE
	if(dflash_buf[1] == 0xff){
		g_swrc2avn = 0;
	}
	else if(dflash_buf[1] == 0x01){
		g_swrc2avn = 1;
	}
	else{
		g_swrc2avn = 0;
	}	

        // EOL g_baudrate : 0: 500kBPS, 1: 250kBPS
	if(dflash_buf[2] == 0xff){
		g_baudrate = 0;		
	}
	else if(dflash_buf[2] == 0x01){
		g_baudrate = 1;		
	}
	else{
		g_baudrate = 0;		
	}	
	
        // EOL g_ISO_TP_DEFAULT_ST_MIN : msec
	if(dflash_buf[3] == 0xff){
		g_ISO_TP_DEFAULT_ST_MIN = ISO_TP_DEFAULT_ST_MIN;
	}
	else{
		g_ISO_TP_DEFAULT_ST_MIN = dflash_buf[3];
	}

	//send_debug(dflash_buf, uart_response);
}	

/* Start user code for adding. Do not edit comment generated here */
/* End user code. Do not edit comment generated here */
