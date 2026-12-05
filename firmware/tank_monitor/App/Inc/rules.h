#ifndef RULES_H
#define RULES_H

/*C detection engine: no HAL, no FreeRTOS, so it can be tested on a PC. */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "config.h"
#include "signal_map.h"

typedef enum {
    RULE_R1_SENSOR_IMPOSSIBLE = 0,
    RULE_R2_OVERFILL,
    RULE_R3_DRAIN_DRY,
    RULE_R4_PUMP_TIMEOUT,
    RULE_R4_VALVE_TIMEOUT,
    RULE_R5_PUMP_CHATTER,
    RULE_R5_VALVE_CHATTER,
    RULE_COUNT
} rule_id_t;

typedef enum { EVIDENCE_OBSERVED = 0, EVIDENCE_INFERRED } evidence_t;
typedef enum { RULE_ACT_RAISE = 0, RULE_ACT_CLEAR } rule_action_t;

typedef struct {
    uint8_t  rule;      /* rule_id_t */
    uint8_t  action;    /* rule_action_t */
    uint32_t held_ms;   /* how long the condition has held / did hold */
} rule_event_t;

typedef struct {
    uint32_t ts[RULE_R5_EDGES];
    uint8_t  head;
    uint8_t  count;
} edge_ring_t;

typedef struct {
    bool         armed;
    uint8_t      mask;                    /* asserted signals, bit = SIG_BIT(sig) */
    bool         cond_on[RULE_COUNT];     /* condition currently true */
    bool         raised[RULE_COUNT];      /* alert currently active */
    uint32_t     cond_since[RULE_COUNT];  /* ms when condition became true */
    edge_ring_t  ring_p;
    edge_ring_t  ring_v;
} rules_t;

void rules_init(rules_t *r);
/* Start monitoring from a known initial state. Nothing is evaluated before this. */
void rules_arm(rules_t *r, uint8_t initial_mask, uint32_t now_ms);
/* Record a debounced edge. Does not produce alerts; call rules_evaluate next. */
void rules_apply_edge(rules_t *r, signal_id_t sig, bool asserted, uint32_t now_ms);
/* Evaluate all rules */
size_t rules_evaluate(rules_t *r, uint32_t now_ms, rule_event_t *out, size_t max);

const char *rules_name(rule_id_t id);
evidence_t  rules_evidence(rule_id_t id);

#endif 