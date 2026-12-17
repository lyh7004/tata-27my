/*
 * CMQ  CAN Message Queue
 */

#ifndef __CMQ_H__
#define __CMQ_H__

#include <stdio.h>
#include <string.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    CMQERR_OK,
    CMQERR_EMPTY,
    CMQERR_FULL,
} cmq_error_t;

typedef struct {
    uint32_t id;
    uint16_t dlc;
    uint8_t data[8];
} cmq_message_t;

typedef struct {
    uint8_t iidx;   // input index
    uint8_t oidx;   // output index
    uint8_t size;
    cmq_message_t queue[32];
} cmq_fifo_t;

void cmq_init(cmq_fifo_t *cfp);

#ifndef __RENESAS__
cmq_error_t cmq_push(cmq_fifo_t *cfp, cmq_message_t *cmp);
#endif
cmq_error_t cmq_get_push_slot(cmq_fifo_t *cfp, cmq_message_t **cmpp);

#ifndef __RENESAS__
cmq_error_t cmq_pull(cmq_fifo_t *cfp, cmq_message_t *cmp);
#endif
cmq_error_t cmq_get_pull_slot(cmq_fifo_t *cfp, cmq_message_t **cmpp);

#ifdef __cplusplus
}
#endif

#endif // __CMQ_H__

