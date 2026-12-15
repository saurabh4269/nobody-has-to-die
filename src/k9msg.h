/* kill -9: the message formats units and the k9 CLI exchange over QNX channels. */
#ifndef K9_MSG_H
#define K9_MSG_H

#include <stdint.h>
#include <sys/iomsg.h>

#define K9_MSG_TYPE   (_IO_MAX + 0x99)   /* outside the _IO_* range, so a resmgr never confuses it */

enum { K9_OP_PING = 1, K9_OP_REQUEST = 2, K9_OP_OPEN = 3, K9_OP_LOG = 4 };

/* pulse codes (user pulses must be between _PULSE_CODE_MINAVAIL and _PULSE_CODE_MAXAVAIL) */
#define K9_PULSE_EVENT  (_PULSE_CODE_MINAVAIL + 1)
#define K9_PULSE_LOG    (_PULSE_CODE_MINAVAIL + 2)

typedef struct {
    uint16_t type;
    uint16_t op;
    int32_t  arg;
    char     text[64];
} k9_msg_t;

typedef struct {
    int32_t status;
    int32_t value;
    char    text[96];
} k9_reply_t;

#endif
