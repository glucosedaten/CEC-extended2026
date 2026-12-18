/* Copyright 2026
 * ALL CODES SCANNER - isolated detection engine.
 *
 * No legacy scanner files are modified by this module.
 */
#include "app/all_codes_scanner.h"

#include "dcs.h"

typedef struct {
    ALL_CODES_ResultType_t type;
    uint32_t raw_codeword;
    uint16_t ctcss_frequency;
    uint8_t bit_width;
    uint8_t polarity;
    uint8_t standard_code_index;
    uint8_t confirmations;
} ALL_CODES_Candidate_t;

static ALL_CODES_Candidate_t sCandidate;

void ALL_CODES_SCANNER_Reset(void)
{
    sCandidate.type = ALL_CODES_RESULT_NONE;
    sCandidate.raw_codeword = 0;
    sCandidate.ctcss_frequency = 0;
    sCandidate.bit_width = 0;
    sCandidate.polarity = 0;
    sCandidate.standard_code_index = 0xFFU;
    sCandidate.confirmations = 0;
}

static uint32_t ALL_CODES_MaskCodeword(uint32_t codeword, uint8_t bit_width)
{
    if (bit_width == 23U)
        return codeword & 0x007FFFFFU;
    if (bit_width == 24U)
        return codeword & 0x00FFFFFFU;
    return codeword & 0x00FFFFFFU;
}

static bool ALL_CODES_IsSameCandidate(const ALL_CODES_Candidate_t *candidate,
                                      const ALL_CODES_Candidate_t *incoming)
{
    if (candidate->type != incoming->type)
        return false;

    if (incoming->type == ALL_CODES_RESULT_CTCSS)
        return candidate->ctcss_frequency == incoming->ctcss_frequency;

    return candidate->raw_codeword == incoming->raw_codeword &&
           candidate->bit_width == incoming->bit_width &&
           candidate->polarity == incoming->polarity;
}

bool ALL_CODES_SCANNER_ProcessObservation(const ALL_CODES_Observation_t *observation,
                                          ALL_CODES_Result_t *result)
{
    ALL_CODES_Candidate_t incoming;
    uint8_t standard_index = 0xFFU;

    if (result == 0)
        return false;

    result->type = ALL_CODES_RESULT_NONE;
    result->raw_codeword = 0;
    result->ctcss_frequency = 0;
    result->cdcss_bit_width = 0;
    result->cdcss_polarity = 0;
    result->standard_code_index = 0xFFU;
    result->confirmations = 0;

    if (observation == 0 || observation->signal_type == ALL_CODES_SIGNAL_NONE) {
        ALL_CODES_SCANNER_Reset();
        return false;
    }

    incoming.type = ALL_CODES_RESULT_NONE;
    incoming.raw_codeword = 0;
    incoming.ctcss_frequency = 0;
    incoming.bit_width = 0;
    incoming.polarity = 0;
    incoming.standard_code_index = 0xFFU;
    incoming.confirmations = 0;

    if (observation->signal_type == ALL_CODES_SIGNAL_CTCSS) {
        if (observation->ctcss_frequency == 0U)
            return false;

        incoming.standard_code_index = DCS_GetCtcssCode(observation->ctcss_frequency);
        if (incoming.standard_code_index == 0xFFU) {
            ALL_CODES_SCANNER_Reset();
            return false;
        }
        incoming.type = ALL_CODES_RESULT_CTCSS;
        incoming.ctcss_frequency = observation->ctcss_frequency;
    } else if (observation->signal_type == ALL_CODES_SIGNAL_CDCSS) {
        if (observation->cdcss_bit_width != 23U &&
            observation->cdcss_bit_width != 24U)
            return false;

        incoming.raw_codeword = ALL_CODES_MaskCodeword(observation->raw_codeword,
                                                        observation->cdcss_bit_width);
        incoming.bit_width = observation->cdcss_bit_width;
        incoming.polarity = observation->cdcss_polarity;

        standard_index = DCS_GetCdcssCode(incoming.raw_codeword);
        if (standard_index != 0xFFU) {
            incoming.type = ALL_CODES_RESULT_STANDARD_DCS;
            incoming.standard_code_index = standard_index;
        } else {
            incoming.type = ALL_CODES_RESULT_RAW_CDCSS;
        }
    } else {
        ALL_CODES_SCANNER_Reset();
        return false;
    }

    if (ALL_CODES_IsSameCandidate(&sCandidate, &incoming)) {
        if (sCandidate.confirmations < ALL_CODES_CONFIRMATIONS_REQUIRED)
            sCandidate.confirmations++;
    } else {
        sCandidate = incoming;
        sCandidate.confirmations = 1U;
    }

    if (sCandidate.confirmations < ALL_CODES_CONFIRMATIONS_REQUIRED)
        return false;

    result->type = sCandidate.type;
    result->raw_codeword = sCandidate.raw_codeword;
    result->ctcss_frequency = sCandidate.ctcss_frequency;
    result->cdcss_bit_width = sCandidate.bit_width;
    result->cdcss_polarity = sCandidate.polarity;
    result->standard_code_index = sCandidate.standard_code_index;
    result->confirmations = sCandidate.confirmations;
    return true;
}
