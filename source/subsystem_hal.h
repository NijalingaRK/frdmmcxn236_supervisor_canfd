/**
 * @file    subsystem_hal.h
 * @brief   Portable interface for forwarding a Telecommand (TC) to "the
 *          appropriate subsystem" for processing.
 *
 * @details Deliberately generic for Phase 4 (per design decision: one
 *          interface for now, extend to a multi-subsystem routing table
 *          later without changing this header's shape - only
 *          SubsystemHal_ProcessCommand()'s internal implementation would
 *          need to grow a routing step).
 *
 *          Two implementations exist:
 *              - subsystem_hal_mock.c   PC/Windows testing (this phase)
 *              - subsystem_hal_<mcu>.c  Real target (future work) - would
 *                talk to the actual subsystem over whatever bus connects
 *                them (SPI/I2C/UART/etc.), still satisfying this exact
 *                interface, so cmd_dispatcher.c never changes.
 *
 * @note Call is synchronous/blocking: cmd_dispatcher.c calls this and
 *       waits for the return value before proceeding, matching the
 *       Phase 4 requirement to "wait for processing to complete" before
 *       generating an ACK/NACK. A real subsystem HAL implementation may
 *       internally poll/block on the physical bus as needed to honor
 *       this contract; if a future revision needs asynchronous/callback-
 *       based subsystem processing, that is a breaking interface change
 *       for this file specifically, not for cmd_dispatcher.c's callers.
 *
 * Project    : Supervisor MCU - Satellite Bus UART Link
 * Phase      : Phase 4 - Command Dispatcher & Processing
 */

#ifndef SUBSYSTEM_HAL_H
#define SUBSYSTEM_HAL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/**
 * @brief Outcome of a subsystem command processing attempt.
 */
typedef enum
{
    SUBSYSTEM_STATUS_OK = 0,   /**< Subsystem accepted and processed the
                                     command successfully                 */
    SUBSYSTEM_STATUS_FAIL      /**< Subsystem rejected the command or
                                     failed to process it                 */
} SubsystemStatus_t;

/**
 * @brief Initialize the subsystem communication link.
 */
void SubsystemHal_Init(void);

/**
 * @brief Forward a Telecommand to the subsystem and wait for the result.
 *
 * @param[in] cmdType     Command Type byte of the TC being forwarded.
 * @param[in] payload     Pointer to the command's payload bytes (may be
 *                          NULL if payloadLen == 0).
 * @param[in] payloadLen  Number of valid bytes at payload.
 *
 * @return SUBSYSTEM_STATUS_OK if the subsystem processed the command
 *         successfully, SUBSYSTEM_STATUS_FAIL otherwise.
 */
SubsystemStatus_t SubsystemHal_ProcessCommand(uint8_t cmdType,
                                               const uint8_t *payload,
                                               uint16_t payloadLen);

#ifdef __cplusplus
}
#endif

#endif /* SUBSYSTEM_HAL_H */
