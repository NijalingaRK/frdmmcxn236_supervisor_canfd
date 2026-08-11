/**
 * @file    cmd_validation_controller.h
 * @brief   Public API for the Command Validation Controller (CVC).
 *
 * @details Replaces cmd_validator.h. Consumes a complete CAN FD frame
 *          already produced by the CAN FD Receive Module (obtained via
 *          CanFdRx_GetFrame()). Runs the three checks from the CAN FD
 *          flow diagram, in cheapest-first order:
 *              1. CAN ID valid?      (allow-list lookup)
 *              2. DLC valid?         (decoded length matches the ID's
 *                                      expected length)
 *              3. Command Type valid? (payload byte 0 whitelist)
 *
 *          This module does NOT touch CAN controller hardware, does NOT
 *          call back into can_fd_rx.c, and does NOT know about
 *          interrupts - pure frame-in, verdict-out logic, same design
 *          philosophy as the UART version's cmd_validator.c.
 *
 *          Unlike the UART version, there is no CRC16 recheck here: CAN
 *          FD's data-link layer already guarantees bit-level integrity
 *          via its own hardware CRC, so a software CRC recheck over the
 *          payload would be redundant.
 *
 *          Explicitly OUT of scope for this module (deferred further):
 *              - Transmitting ACK-1/NACK-1 bytes (that's ack_nack_builder.h
 *                + can_fd_tx_hal.h; the CVC only produces the verdict,
 *                the caller/main-loop drives the actual send + enqueue)
 *              - Routing/dispatching a validated command to its handler
 *              - Payload-level semantic parsing of specific commands
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Phase      : CAN FD Migration (was cmd_validator.h)
 */

#ifndef CMD_VALIDATION_CONTROLLER_H
#define CMD_VALIDATION_CONTROLLER_H

#ifdef __cplusplus
extern "C" {
#endif

#include "can_fd_types.h"

/**
 * @brief Verdict produced by validating one CAN FD frame.
 */
typedef enum
{
    CVC_OK = 0,               /**< CAN ID, DLC, and Command Type all valid */
    CVC_INVALID_CAN_ID,       /**< CAN ID not in the allow-list            */
    CVC_INVALID_DLC,          /**< Decoded data length != expected for ID */
    CVC_UNKNOWN_COMMAND,      /**< ID/DLC OK, Command Type not whitelisted */
    CVC_MALFORMED_FRAME       /**< dataLen == 0 (no Command Type byte
                                    present); defensive check            */
} CvcResult_t;

/**
 * @brief Structured result of validating one CAN FD frame.
 */
typedef struct
{
    uint32_t canId;            /**< CAN ID the frame arrived on          */
    uint8_t  cmdType;          /**< Command Type byte (frame data[0])    */
    uint16_t payloadLen;       /**< Payload length (dataLen - 1)         */
    const uint8_t *payload;    /**< Pointer INTO the caller-owned frame
                                     passed to Cvc_ProcessFrame(); valid
                                     only as long as that frame is       */
    CvcResult_t result;        /**< Overall verdict                      */
} ValidatedCommand_t;

/**
 * @brief Initialize the Command Validation Controller.
 *
 * @details Currently stateless, provided for symmetry with CanFdRx_Init()
 *          and to give a single place to add statistics/counters later.
 */
void Cvc_Init(void);

/**
 * @brief Validate a complete CAN FD frame.
 *
 * @param[in]  frame   Pointer to the frame, exactly as returned by
 *                       CanFdRx_GetFrame().
 * @param[out] outCmd  Populated with the parsed fields and verdict.
 *                       Always fully written on a true return.
 *
 * @return true if the frame was structurally parseable and outCmd->result
 *         holds a meaningful verdict (OK, INVALID_CAN_ID, INVALID_DLC, or
 *         UNKNOWN_COMMAND). Returns false only for CVC_MALFORMED_FRAME.
 */
bool Cvc_ProcessFrame(const CanFdFrame_t *frame, ValidatedCommand_t *outCmd);

#ifdef __cplusplus
}
#endif

#endif /* CMD_VALIDATION_CONTROLLER_H */
