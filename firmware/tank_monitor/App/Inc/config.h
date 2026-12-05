#ifndef CONFIG_H
#define CONFIG_H

/* Build options --------- */
#define APP_VERSION            "0.1.0"

/* 0 = normal monitoring   */
#define APP_CAPTURE_MODE       0

/*Task timing -------------- */
#define APP_SAMPLE_PERIOD_MS       10u   /* Input task period               */
#define APP_ANALYZER_WAIT_MS      100u   /* Analyzer wakes at least this often */
#define APP_REPORTER_WAIT_MS      250u   /* Reporter wakes at least this often */
#define APP_SUPERVISOR_PERIOD_MS  500u   /* Supervisor / watchdog feed period  */
#define APP_HEARTBEAT_MS         5000u   /* HB line interval                */
#define APP_BOOT_SETTLE_MS       1000u   /* ignore inputs this long after boot */
#define APP_LINE_MAX              128u   /* max UART line length            */

/* Debounce -------------------- */
#define APP_DEBOUNCE_FLOAT_MS     250u   /* float switches slosh in waves   */
#define APP_DEBOUNCE_ACTUATOR_MS   40u   /* pump / valve lines              */

/* Detection thresholds: PLACEHOLDERS until measured on the real tank ---
 * Step "bench day" replaces these with values from a captured fill/drain
 * cycle. Every grace window must exceed the PLC's normal reaction time.    */
#define RULE_R1_DWELL_MS         1000u   /* H without L this long = impossible  */
#define RULE_R2_GRACE_MS         3000u   /* pump ON while H, beyond this = alert */
#define RULE_R3_GRACE_MS         3000u   /* valve OPEN while !L, beyond this     */
#define RULE_R4_PUMP_MAX_MS    120000u   /* pump on longer than this             */
#define RULE_R4_VALVE_MAX_MS   120000u   /* valve open longer than this          */
#define RULE_R5_EDGES                6u  /* this many edges ...                  */
#define RULE_R5_WINDOW_MS       10000u   /* ... within this window = chatter     */

#endif 