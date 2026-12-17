#include "iso14229.h"
#include "port.h"
#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "can.h"
#include "cmq.h"
#include "shared.h"

extern cmq_fifo_t can_rx_fifo;
uint8_t port_should_exit = 0; // flag for shutting down

/**
 * @brief poll for CAN messages
 * @return 0 if message is present, -1 otherwise
 */
enum Iso14229CANRxStatus portCANRxPoll(uint32_t *arb_id, uint8_t *data, uint8_t *size) {
    cmq_message_t *cmp;
    cmq_error_t err;

    err = cmq_get_pull_slot(&can_rx_fifo, &cmp);
    if (err != CMQERR_OK) {
        return kCANRxNone;
    }

    *arb_id = cmp->id;
    *size = cmp->dlc;
    MEMCPY(data, cmp->data, cmp->dlc);
    return kCANRxSome;
}

int portSendCAN(const uint32_t arbitration_id, const uint8_t *data, const uint8_t size) {
    can_send(arbitration_id, size, data);
    return 0;
}

void portSetup(int ac, char **av) {
    uint8_t test[4];

    cmq_init(&can_rx_fifo);

#if 0
    // Try sending a message. This will fail if the network is down.
    test[0] = 0xb0;
    test[1] = 0x07;
    test[2] = 0x10;
    test[3] = 0xde;
    portSendCAN(SRV_SEND_ID, test, 4);
#endif
}

uint32_t portGetms(void) {
    extern uint32_t system_tick_1ms;
    return system_tick_1ms;
}

void portYieldms(uint32_t tms) {
    (void)tms;
}

void isotp_user_debug(const char *fmt, ...) {
}
