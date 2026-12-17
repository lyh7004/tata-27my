//#define ISO14229USERDEBUG printf
#include "iso14229server.h"
#include "server.h"
#include "shared.h"
#include "port.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "r_cg_macrodriver.h"
#include "utility.h"
#include "flash_interface.h"
#include "bsp.h"
#include "isotp.h"

static void sessionTimeout(void);
static enum Iso14229ResponseCode ECUResetHandler(const struct Iso14229ServerStatus *status,
                                                 uint8_t resetType, uint8_t *powerDownTime);
static enum Iso14229ResponseCode
diagnosticSessionControlHandler(const struct Iso14229ServerStatus *status,
                                enum Iso14229DiagnosticSessionType type);
static enum Iso14229ResponseCode
securityAccessGenerateSeed(const struct Iso14229ServerStatus *status, uint8_t level,
                           const uint8_t *in_data, uint16_t in_size, uint8_t *out_data,
                           uint16_t out_bufsize, uint16_t *out_size);
static enum Iso14229ResponseCode
securityAccessValidateKey(const struct Iso14229ServerStatus *status, uint8_t level,
                          const uint8_t *key, uint16_t size);
static enum Iso14229ResponseCode rdbiHandler(const struct Iso14229ServerStatus *status,
                                             uint16_t dataId, const uint8_t **data_location,
                                             uint16_t *len, uint8_t gubun);
static enum Iso14229ResponseCode wdbiHandler(const struct Iso14229ServerStatus *status,
                                             uint16_t dataId, const uint8_t *data, uint16_t len);
static enum Iso14229ResponseCode
requestDownloadHandler(const struct Iso14229ServerStatus *status,
                       void *memoryAddress, size_t memorySize,
                       uint8_t dataFormatIdentifier,
                       Iso14229DownloadHandler **handler,
                       uint16_t *maxNumberOfBlockLength);

static void no_debug_output(const char *fmt, ...);

#define ISOTP_BUFSIZE 256
#define DPRINT(...)

static uint8_t isotpPhysRecvBuf[ISOTP_BUFSIZE];
static uint8_t isotpPhysSendBuf[ISOTP_BUFSIZE];
static uint8_t isotpFuncRecvBuf[ISOTP_BUFSIZE];
static uint8_t isotpFuncSendBuf[ISOTP_BUFSIZE];
static IsoTpLink isotpPhysLink;
static IsoTpLink isotpFuncLink;

static Iso14229ServerConfig cfg = {
    SRV_PHYS_RECV_ID,           // .phys_recv_id
    SRV_FUNC_RECV_ID,           // .func_recv_id
    SRV_SEND_ID,                // .send_id
    &isotpPhysLink,             // .phys_link
    &isotpFuncLink,             // .func_link

    isotpPhysRecvBuf,           // .phys_link_receive_buffer
    sizeof(isotpPhysRecvBuf),   // .phys_link_recv_buf_size
    isotpPhysSendBuf,           // .phys_link_send_buffer
    sizeof(isotpPhysSendBuf),   // .phys_link_send_buf_size
    isotpFuncRecvBuf,           // .func_link_receive_buffer
    sizeof(isotpFuncRecvBuf),   // .func_link_recv_buf_size
    isotpFuncSendBuf,           // .func_link_send_buffer
    sizeof(isotpFuncSendBuf),   // .func_link_send_buf_size

    SERVER_DEFAULT_P2_MS,       // .p2_ms
    SERVER_DEFAULT_P2_STAR_MS,  // .p2_star_ms
    SERVER_DEFAULT_S3_MS,       // .s3_ms

    sessionTimeout,             // .userSessionTimeoutCallback
    portGetms,                  // .userGetms
    portSendCAN,                // .userCANTransmit
    portCANRxPoll,              // .userCANRxPoll
    no_debug_output,            // .userDebug
    diagnosticSessionControlHandler,// .userDiagnosticSessionControlHandler
    ECUResetHandler,            // .userECUResetHandler
    rdbiHandler,                // .userRDBIHandler
    wdbiHandler,                // .userWDBIHandler
    NULL,                       // .userCommunicationControlHandler
    NULL,                       // .userSecurityAccessGenerateSeed
    NULL,                       // .userSecurityAccessValidateKey
    NULL,                       // .userRoutineControlHandler
    requestDownloadHandler      // .userRequestDownloadHandler
};

static Iso14229Server srv;
static uint8_t ecu_reset_scheduled = 0;
static uint32_t ecu_reset_timer = 0;
static struct RWDBIData {
    uint8_t d0001;
    char dF187[10];		// Manufacturer spare part number : 18557 00300(500kBPS), 18557 00310(250kBPS)
    uint32_t dF189;     // Manufacturer ECU software version
    uint16_t dF18D_AVN;       // Manufacturer EOL Read
    uint16_t dF18D_BAUDRATE;  // Manufacturer EOL Read
} myData = {0};

static struct download_info_t {
    uint32_t address;
    uint16_t crc;
} downloadInfo;
static Iso14229DownloadHandler flashConfig;

// éÄôøã·ûùÜ×?Ðï?ÖÇ???Ù¼?ìé?ECU?êÈ
// mock an ECU reset by resetting the server
static void mockECUReset(void) {
    DPRINT("Resetting ECU (type: %d)\n", ecu_reset_scheduled);
    switch (ecu_reset_scheduled) {
    case kHardReset:
        DI();
        FSL_ForceReset();
        break;
    case kSoftReset:
        Iso14229ServerInit(&srv, &cfg);
        break;
    case RESET_TYPE_EXIT:
        DPRINT("server exiting. . .\n");
        break;
    case RESET_TYPE_BOOTSWAP:
        DI();
        flash_boot_swap_reset();
        break;
    default:
        DPRINT("unknown reset type %d\n", ecu_reset_scheduled);
        break;
    }
    ecu_reset_scheduled = 0;
}

static void sessionTimeout(void) {
    DPRINT("server session timed out!\n");
    mockECUReset();
}

static void scheduleReset(int when, uint8_t resetType) {
    ecu_reset_scheduled = resetType;
    ecu_reset_timer = portGetms() + when;
    DPRINT("scheduled ECUReset for %d ms from now\n", when);
}

static enum Iso14229ResponseCode onTransfer(const struct Iso14229ServerStatus *status,
                                            void *userCtx, const uint8_t *data, uint32_t len) {
    struct download_info_t *dip = (struct download_info_t *)userCtx;
    uint32_t address;

    if (len & 0x03 && len != 64) {
        return kGeneralProgrammingFailure;
    }
    
    address = dip->address;
    if (address >= BLOCK_BOOT2_BEGIN * 1024) {
        address += (BLOCK_BOOT2_END - BLOCK_BOOT2_BEGIN + 1) * 1024;
    }
    flash_write_packet_data(address, data, len);
    dip->address += len;

    dip->crc = general_crc(data, len, dip->crc);
    return kPositiveResponse;
}

static enum Iso14229ResponseCode onExit(const struct Iso14229ServerStatus *status,
                                        void *userCtx, uint16_t buffer_size,
                                        uint8_t *transferResponseParameterRecord,
                                        uint16_t *transferResponseParameterRecordSize) {
    struct download_info_t *dip = (struct download_info_t *)userCtx;

    // Check CRC
    if (dip->crc != 0) {
        scheduleReset(20, kHardReset);
        return kGeneralProgrammingFailure;
    }

    scheduleReset(20, RESET_TYPE_BOOTSWAP);

    return kPositiveResponse;
}

static void initDownloadHandler(Iso14229DownloadHandler *idhp, void *user)
{
    idhp->maxNumberOfBlockLength = 128;
    idhp->onTransfer = onTransfer;
    idhp->onExit = onExit;
    idhp->userCtx = user;
    idhp->requestedTransferSize = (48 - 8) * 1024;
    idhp->blockSequenceCounter = 1;
    idhp->numBytesTransferred = 0;
}

static enum Iso14229ResponseCode ECUResetHandler(const struct Iso14229ServerStatus *status,
                                                 uint8_t resetType, uint8_t *powerDownTime) {
    (void)status;
    (void)powerDownTime;
    DPRINT("got ECUReset request of type %x\n", resetType);
    switch (resetType) {
    case kHardReset:
    case kSoftReset:
    case RESET_TYPE_EXIT:
        scheduleReset(50, resetType);
        return kPositiveResponse;
    default:
        return kSubFunctionNotSupported;
    }
}

static enum Iso14229ResponseCode
diagnosticSessionControlHandler(const struct Iso14229ServerStatus *status,
                                enum Iso14229DiagnosticSessionType type) {
    switch (type) {
    case kDefaultSession:
        return kPositiveResponse;
    case kProgrammingSession:
        return kPositiveResponse;
    case kExtendedDiagnostic:
        if (status->securityLevel > 0) {
            return kPositiveResponse;
        } else {
            return kSecurityAccessDenied;
        }
        break;
	// TATA SWRC EOL
    case kExtended_0x61:
        return kPositiveResponse;
    default:
        return kSubFunctionNotSupported;
    }
}

static enum Iso14229ResponseCode
securityAccessGenerateSeed(const struct Iso14229ServerStatus *status, uint8_t level,
                           const uint8_t *in_data, uint16_t in_size, uint8_t *out_data,
                           uint16_t out_bufsize, uint16_t *out_size) {
    const uint8_t seed[] = {1, 2, 3, 4};
    (void)status;
    (void)level;
    (void)in_data;
    (void)in_size;
    if (out_bufsize < sizeof(seed)) {
        return kResponseTooLong;
    }
    *out_size = sizeof(seed);
    if (level == status->securityLevel) {
        MEMSET(out_data, 0, sizeof(seed));
    } else {
        MEMMOVE(out_data, seed, sizeof(seed));
    }
    return kPositiveResponse;
}

static enum Iso14229ResponseCode
securityAccessValidateKey(const struct Iso14229ServerStatus *status, uint8_t level,
                          const uint8_t *key, uint16_t size) {
    (void)status;
    (void)level;
    (void)key;
    (void)size;
    // doValidation(key, size);
    return kPositiveResponse;
}

static enum Iso14229ResponseCode rdbiHandler(const struct Iso14229ServerStatus *status,
                                             uint16_t dataId, const uint8_t **data_location,
                                             uint16_t *len, uint8_t gubun) {
    (void)status;
    switch (dataId) {
    case 0x0001:
        *data_location = &myData.d0001;
        *len = DID_0x0001_LEN;
        break;
    case DID_PART_NO: 	// Manufacturer spare part number : 18557 00300(500kBPS), 18557 00310(250kBPS)
        *data_location = &myData.dF187;
        *len = DID_0xF187_LEN;
        break;
	case DID_SW_VERSION: // Manufacturer ECU software version
        *data_location = &myData.dF189;
        *len = DID_0xF189_LEN;
        break;
    case DID_EOL_READ:   // EOL Read
		if(gubun == 0x01){     // SWRC2AVN
	        *data_location = &myData.dF18D_AVN;
		}
		else if(gubun == 0x02){ // BAUD RATE
	        *data_location = &myData.dF18D_BAUDRATE;
		}
   	    *len = DID_0xF18D_LEN;
        break;
    default:
        return kRequestOutOfRange;
    }
    return kPositiveResponse;
}

#ifdef __RENESAS__
static enum Iso14229ResponseCode wdbiHandler(const struct Iso14229ServerStatus *status,
                                             uint16_t dataId, const uint8_t *data, uint16_t len) {
    (void)status;
    switch (dataId) {
    case 0x0001:
        if (len != sizeof(myData.d0001)) {
            return kIncorrectMessageLengthOrInvalidFormat;
        }
        myData.d0001 = *data;
        break;
    case DID_WRITE_DATA:
		if(data[0] == 0x01)			// EOL g_swrc2avn : 0: DISABLE, 1: ENABLE
		{
			g_swrc2avn = (data[1] == '0')? 0 : 1;
			myData.dF18D_AVN      = ((('0' + g_swrc2avn)&0x00FF) << 8) + 0x01;
		}
		else if(data[0] == 0x02)	// EOL g_baudrate : 0: 500kBPS, 1: 250kBPS
		{
			g_baudrate = (data[1] == '0')? 0 : 1;
			myData.dF18D_BAUDRATE = ((('0' + g_baudrate)&0x00FF) << 8) + 0x02;
		}
		else if(data[0] == 0x03)	// isotp_config.h:ISO_TP_DEFAULT_ST_MIN
		{
			g_ISO_TP_DEFAULT_ST_MIN = data[1];
		}
		dflash_buf[1] = g_swrc2avn;
		//dflash_buf[2] = g_baudrate;
		dflash_buf[3] = g_ISO_TP_DEFAULT_ST_MIN;
		//*(volatile __far uint8_t *)(0xFFE00) = g_ISO_TP_DEFAULT_ST_MIN;
		g_dflash_write = 1;
		break;
    default:
        return kRequestOutOfRange;
    }
	
	if(g_dflash_write == 1){
		return kRequestOutOfRange;
	}
	
    return kPositiveResponse;
}
#endif

//FIXME: Remove requestDownloadHandler for bootloader
static enum Iso14229ResponseCode
requestDownloadHandler(const struct Iso14229ServerStatus *status,
                       void *memoryAddress, size_t memorySize,
                       uint8_t dataFormatIdentifier,
                       Iso14229DownloadHandler **handler,
                       uint16_t *maxNumberOfBlockLength) {

    *handler = &flashConfig;
    *maxNumberOfBlockLength = flashConfig.maxNumberOfBlockLength;

	return kPositiveResponse;
}

static void no_debug_output(const char *fmt, ...) {
}

void init_server_nonblocking() {
    // =====================================
    // STEP 2: initialize the server
    // =====================================

	// Set application mode and version
    myData.d0001 = SERVER_MODE_BOOTLOADER;
	if(g_baudrate == 0){	// 500kBPS
		//MEMCPY(myData.dF187, "1855700300", 10);
		myData.dF187[0] = '1';
		myData.dF187[1] = '8';
		myData.dF187[2] = '5';
		myData.dF187[3] = '5';
		myData.dF187[4] = '7';
		myData.dF187[5] = '0';
		myData.dF187[6] = '0';
		myData.dF187[7] = '3';
		myData.dF187[8] = '0';
		myData.dF187[9] = '0';
	}
	else{					// 250kBPS
		//MEMCPY(myData.dF187, "1855700310", 10);
		myData.dF187[0] = '1';
		myData.dF187[1] = '8';
		myData.dF187[2] = '5';
		myData.dF187[3] = '5';
		myData.dF187[4] = '7';
		myData.dF187[5] = '0';
		myData.dF187[6] = '0';
		myData.dF187[7] = '3';
		myData.dF187[8] = '2';
		myData.dF187[9] = '0';
	}
    myData.dF189 = *(__far uint32_t *)VERSION_ADDRESS;

	myData.dF18D_AVN      = ((('0' + g_swrc2avn)&0x00FF) << 8) + 0x01;
	myData.dF18D_BAUDRATE = ((('0' + g_baudrate)&0x00FF) << 8) + 0x02;

	downloadInfo.address = BLOCK_BOOT1_BEGIN * 1024;
	downloadInfo.crc = 0;
	initDownloadHandler(&flashConfig, (void *)&downloadInfo);

	// Bootloader is run after RequestDownload(0x34) has already been received.
	//srv.downloadHandler = &flashConfig;

    Iso14229ServerInit(&srv, &cfg);
}

#if 0
/***********************************************************************
*
***********************************************************************/
void ECU_HardReset(void)
{
	DI();
	FSL_ForceReset();
}

/***********************************************************************
*
***********************************************************************/
pfdl_status_t dflash_write_process(void)
{
    extern uint32_t system_tick_1ms;
	uint8_t result = 0;
	pfdl_status_t gFdlResult;

	/* Period : 100msec */
	if((system_tick_1ms%100) == 0){
		if(g_dflash_write == 1){
			g_dflash_write = 0;
			
			if(dflash_buf[2] != g_baudrate){
				result = 1;
				dflash_buf[2] = g_baudrate;
			}
			
			//gFdlResult = dflash_write(0x0000, dflash_buf, 4);
			
			if(result == 1){
				ECU_HardReset();
			}
		}
	}

	return gFdlResult;
}
#endif

#ifndef __RENESAS__
int run_server_blocking(void) {

    init_server_nonblocking();

    // =====================================
    // STEP 3: poll the server
    // =====================================

    DPRINT("server up, polling . . .\n");
    while (!port_should_exit) {
        Iso14229ServerPoll(&srv);
        if (ecu_reset_scheduled && Iso14229TimeAfter(portGetms(), ecu_reset_timer)) {
            mockECUReset();
        }
        portYieldms(10);
    }
    DPRINT("server exiting\n");
    return 0;
}
#endif

int run_server_nonblocking(void) {
    static uint32_t yield_stop_timestamp = 0;
    extern uint32_t system_tick_1ms;

    // =====================================
    // STEP 3: poll the server
    // =====================================

    if (port_should_exit) {
        return -1;
    }

	//dflash_write_process();

    if (system_tick_1ms < yield_stop_timestamp) {
        return 0;
    }

    Iso14229ServerPoll(&srv);
    if (ecu_reset_scheduled && Iso14229TimeAfter(portGetms(), ecu_reset_timer)) {
        mockECUReset();
    }
    yield_stop_timestamp = system_tick_1ms + 10;

    return 0;
}
