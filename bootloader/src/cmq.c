#include "cmq.h"

void cmq_init(cmq_fifo_t *cfp)
{
    cfp->iidx = 0;
    cfp->oidx = 0;
    cfp->size = sizeof(cfp->queue) / sizeof(cfp->queue[1]);
}

#ifndef __RENESAS__
cmq_error_t cmq_push(cmq_fifo_t *cfp, cmq_message_t *cmp)
{
    uint8_t idx;

    idx = (cfp->iidx + 1) % cfp->size;
    if (idx == cfp->oidx) {
        return CMQERR_FULL;
    }

    memcpy(&cfp->queue[cfp->iidx], cmp, sizeof(*cmp));
    cfp->iidx = idx;

    return CMQERR_OK;
}
#endif

cmq_error_t cmq_get_push_slot(cmq_fifo_t *cfp, cmq_message_t **cmpp)
{
    uint8_t idx;

    idx = (cfp->iidx + 1) % cfp->size;
    if (idx == cfp->oidx) {
        return CMQERR_FULL;
    }

    *cmpp = &cfp->queue[cfp->iidx];
    cfp->iidx = idx;

    return CMQERR_OK;
}

#ifndef __RENESAS__
cmq_error_t cmq_pull(cmq_fifo_t *cfp, cmq_message_t *cmp)
{
    if (cfp->oidx == cfp->iidx) {
        return CMQERR_EMPTY;
    }

    memcpy(cmp, &cfp->queue[cfp->oidx], sizeof(*cmp));
    cfp->oidx = (cfp->oidx + 1) % cfp->size;

    return CMQERR_OK;
}
#endif

cmq_error_t cmq_get_pull_slot(cmq_fifo_t *cfp, cmq_message_t **cmpp)
{
    if (cfp->oidx == cfp->iidx) {
        return CMQERR_EMPTY;
    }

    *cmpp = &cfp->queue[cfp->oidx];
    cfp->oidx = (cfp->oidx + 1) % cfp->size;

    return CMQERR_OK;
}
