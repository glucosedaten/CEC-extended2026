/* Copyright 2026
 * ALL CODES SCANNER - isolated detection engine.
 *
 * This module is intentionally independent from the legacy scanner UI.
 * Hardware setup and observation acquisition are supplied by the caller.
 */
#ifndef APP_ALL_CODES_SCANNER_H
#define APP_ALL_CODES_SCANNER_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    ALL_CODES_SIGNAL_NONE = 0,
    ALL_CODES_SIGNAL_CTCSS,
    ALL_CODES_SIGNAL_CDCSS
} ALL_CODES_SignalType_t;

typedef enum {
    ALL_CODES_RESULT_NONE = 0,
    ALL_CODES_RESULT_CTCSS,
    ALL_CODES_RESULT_STANDARD_DCS,
    ALL_CODES_RESULT_RAW_CDCSS
} ALL_CODES_ResultType_t;

typedef struct {
    ALL_CODES_SignalType_t signal_type;
    uint32_t raw_codeword;       /* CDCSS bits, unmodified */
    uint16_t ctcss_frequency;    /* BK4819 frequency result */
    uint8_t  cdcss_bit_width;    /* 23 or 24; zero means not established */
    uint8_t  cdcss_polarity;     /* raw chip value; interpretation deferred */
} ALL_CODES_Observation_t;

typedef struct {
    ALL_CODES_ResultType_t type;
    uint32_t raw_codeword;
    uint16_t ctcss_frequency;
    uint8_t  cdcss_bit_width;
    uint8_t  cdcss_polarity;
    uint8_t  standard_code_index; /* valid only for STANDARD_DCS */
    uint8_t  confirmations;
} ALL_CODES_Result_t;

/* Require repeated identical observations before reporting a hit. */
#define ALL_CODES_CONFIRMATIONS_REQUIRED 3U

void ALL_CODES_SCANNER_Reset(void);
bool ALL_CODES_SCANNER_ProcessObservation(const ALL_CODES_Observation_t *observation,
                                          ALL_CODES_Result_t *result);

#endif
