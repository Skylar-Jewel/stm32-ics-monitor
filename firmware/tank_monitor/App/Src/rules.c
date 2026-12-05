#include "rules.h"
#include <string.h>

static const char *const NAMES[RULE_COUNT] = {
    "R1_SENSOR_IMPOSSIBLE",
    "R2_OVERFILL",
    "R3_DRAIN_DRY",
    "R4_PUMP_TIMEOUT",
    "R4_VALVE_TIMEOUT",
    "R5_PUMP_CHATTER",
    "R5_VALVE_CHATTER",
};

static const evidence_t EVIDENCE[RULE_COUNT] = {
    EVIDENCE_OBSERVED,   /* R1: the impossible state itself is observed      */
    EVIDENCE_OBSERVED,   /* R2: pump + full tank is observed                 */
    EVIDENCE_OBSERVED,   /* R3: valve open + empty tank is observed          */
    EVIDENCE_INFERRED,   /* R4: "too long" is judged against a baseline*/
    EVIDENCE_INFERRED,
    EVIDENCE_OBSERVED,   /* R5: the toggle rate is observed*/
    EVIDENCE_OBSERVED,
};

/* How long a condition must hold before it becomes an alert */
static const uint32_t DWELL_MS[RULE_COUNT] = {
    RULE_R1_DWELL_MS,
    RULE_R2_GRACE_MS,
    RULE_R3_GRACE_MS,
    RULE_R4_PUMP_MAX_MS,
    RULE_R4_VALVE_MAX_MS,
    0u,
    0u,
};

/* edge ring buffer - for chatter detection */

static void ring_push(edge_ring_t *g, uint32_t ts)
{
    g->ts[g->head] = ts;
    g->head = (uint8_t)((g->head + 1u) % RULE_R5_EDGES);
    if (g->count < RULE_R5_EDGES) {
        g->count++;
    }
}

/* True when the last RULE_R5_EDGES edges all happened within the window */
static bool ring_chatter(const edge_ring_t *g, uint32_t now_ms)
{
    if (g->count < RULE_R5_EDGES) {
        return false;
    }
    return (uint32_t)(now_ms - g->ts[g->head]) <= RULE_R5_WINDOW_MS;
}

/* rule conditions-------------------- */

static bool condition(const rules_t *r, rule_id_t id, uint32_t now_ms)
{
    const bool h = (r->mask & SIG_BIT(SIG_H)) != 0u;
    const bool l = (r->mask & SIG_BIT(SIG_L)) != 0u;
    const bool v = (r->mask & SIG_BIT(SIG_V)) != 0u;
    const bool p = (r->mask & SIG_BIT(SIG_P)) != 0u;

    switch (id) {
    case RULE_R1_SENSOR_IMPOSSIBLE: return h && !l;  /* full but not above low mark */
    case RULE_R2_OVERFILL:          return p && h;   /* pumping into a full tank    */
    case RULE_R3_DRAIN_DRY:         return v && !l;  /* draining an (almost) empty tank */
    case RULE_R4_PUMP_TIMEOUT:      return p;
    case RULE_R4_VALVE_TIMEOUT:     return v;
    case RULE_R5_PUMP_CHATTER:      return ring_chatter(&r->ring_p, now_ms);
    case RULE_R5_VALVE_CHATTER:     return ring_chatter(&r->ring_v, now_ms);
    case RULE_COUNT:                break;
    }
    return false;
}

//public api
void rules_init(rules_t *r)
{
    memset(r, 0, sizeof *r);
}

void rules_arm(rules_t *r, uint8_t initial_mask, uint32_t now_ms)
{
    (void)now_ms;
    rules_init(r);
    r->mask  = initial_mask;
    r->armed = true;
}

void rules_apply_edge(rules_t *r, signal_id_t sig, bool asserted, uint32_t now_ms)
{
    if (!r->armed) {
        return;
    }
    if (asserted) {
        r->mask |= (uint8_t)SIG_BIT(sig);
    } else {
        r->mask &= (uint8_t)~SIG_BIT(sig);
    }
    if (sig == SIG_P) {
        ring_push(&r->ring_p, now_ms);
    } else if (sig == SIG_V) {
        ring_push(&r->ring_v, now_ms);
    }
}

size_t rules_evaluate(rules_t *r, uint32_t now_ms, rule_event_t *out, size_t max)
{
    size_t n = 0;

    if (!r->armed) {
        return 0;
    }

    for (unsigned i = 0; i < (unsigned)RULE_COUNT; i++) {
        const bool cond = condition(r, (rule_id_t)i, now_ms);

        if (cond) {
            if (!r->cond_on[i]) {
                r->cond_on[i]    = true;
                r->cond_since[i] = now_ms;
            }
            const uint32_t held = (uint32_t)(now_ms - r->cond_since[i]);
            if (!r->raised[i] && held >= DWELL_MS[i]) {
                r->raised[i] = true;
                if (n < max) {
                    out[n].rule    = (uint8_t)i;
                    out[n].action  = RULE_ACT_RAISE;
                    out[n].held_ms = held;
                    n++;
                }
            }
        } else {
            if (r->raised[i]) {
                r->raised[i] = false;
                if (n < max) {
                    out[n].rule    = (uint8_t)i;
                    out[n].action  = RULE_ACT_CLEAR;
                    out[n].held_ms = (uint32_t)(now_ms - r->cond_since[i]);
                    n++;
                }
            }
            r->cond_on[i] = false;
        }
    }
    return n;
}

const char *rules_name(rule_id_t id)
{
    return ((unsigned)id < (unsigned)RULE_COUNT) ? NAMES[id] : "UNKNOWN";
}

evidence_t rules_evidence(rule_id_t id)
{
    return ((unsigned)id < (unsigned)RULE_COUNT) ? EVIDENCE[id] : EVIDENCE_INFERRED;
}