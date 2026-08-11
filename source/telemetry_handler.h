/**
 * @file    telemetry_handler.h
 * @brief   Portable interface for handling a Telemetry (TM) packet.
 *
 * @details The host implementation appends every successfully handled TM
 *          packet to telemetry_log.txt. A target implementation may map this
 *          operation to its platform's persistent telemetry store.
 *
 *          Two implementations are expected:
 *              - telemetry_handler_mock.c   PC/host file logger
 *              - telemetry_handler_<mcu>.c  Real target telemetry store
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Phase      : CAN FD Migration (NEW - replaces telemetry_storage_hal.h)
 */

#ifndef TELEMETRY_HANDLER_H
#define TELEMETRY_HANDLER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/**
 * @brief Outcome of a TM packet handling attempt.
 */
typedef enum
{
    TELEMETRY_HANDLER_OK = 0,   /**< TM packet accepted/handled OK       */
    TELEMETRY_HANDLER_FAIL      /**< Handler rejected or failed on it    */
} TelemetryHandlerStatus_t;

/** @brief Initialize the telemetry handler. */
void TelemetryHandler_Init(void);

/**
 * @brief Store a TM packet in the telemetry log.
 *
 * @param[in] canId       CAN ID that carried the TM packet.
 * @param[in] cmdType     Command Type byte of the TM packet.
 * @param[in] payload     Pointer to the packet's payload bytes (may be
 *                          NULL if payloadLen == 0).
 * @param[in] payloadLen  Number of valid bytes at payload.
 *
 * @return TELEMETRY_HANDLER_OK when the packet was logged successfully,
 *         TELEMETRY_HANDLER_FAIL otherwise.
 */
TelemetryHandlerStatus_t TelemetryHandler_Process(uint32_t canId,
                                                   uint8_t cmdType,
                                                   const uint8_t *payload,
                                                   uint16_t payloadLen);

#ifdef __cplusplus
}
#endif

#endif /* TELEMETRY_HANDLER_H */
