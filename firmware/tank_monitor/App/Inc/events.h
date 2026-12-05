#ifndef EVENTS_H
#define EVENTS_H

#include <stdint.h>

/* Input task -> Analyzer task (xEventQueue) */
typedef enum { EVT_INIT = 0, EVT_EDGE, EVT_RAW } event_type_t;

typedef struct {
    uint32_t tick_ms;
    uint8_t  type;    /* event_type_t */
    uint8_t  sig;     /* EVT_EDGE: signal_id_t */
    uint8_t  level;   /* EVT_EDGE: 1 = now asserted */
    uint8_t  mask;    /* EVT_INIT / EVT_RAW: asserted bits */
    uint8_t  pins;    /* EVT_RAW: physical pin levels, bit set = pin HIGH */
} event_t;

/* Analyzer task -> Reporter task (xRecordQueue) */
typedef enum { REC_INIT = 0, REC_EDGE, REC_ALERT, REC_CLEAR, REC_RAW } rec_kind_t;

typedef struct {
    uint32_t tick_ms;
    uint32_t value;      /* ALERT/CLEAR: held_ms.  RAW: pin levels */
    uint8_t  kind;       /* rec_kind_t */
    uint8_t  id;         /* EDGE: signal_id_t.  ALERT/CLEAR: rule_id_t */
    uint8_t  level;      /* EDGE: 1 = asserted */
    uint8_t  evidence;   /* ALERT: evidence_t */
    uint8_t  mask;       /* process state after this record */
} record_t;

#endif 