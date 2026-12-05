#ifndef SIGNAL_MAP_H
#define SIGNAL_MAP_H

/*
 * Logical signals. All firmware logic uses these.
 * The pin-to-signal mapping and active levels live in input_task.c.
 */
typedef enum {
    SIG_H = 0,   /* high float : water at/above the high mark */
    SIG_L,       /* low float  : water at/above the low mark  */
    SIG_V,       /* drain valve: valve is open                */
    SIG_P,       /* pump: pump is running              */
    SIG_COUNT
} signal_id_t;

#define SIG_BIT(s)   (1u << (unsigned)(s))
#define SIG_LETTERS  "HLVP"   

#endif 