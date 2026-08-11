/**
 * @file    ack_nack_builder.h
 * @brief   Shared ACK/NACK CAN FD frame builder for BOTH pipeline
 *          checkpoints: ACK-1/NACK-1 (post-validation, built by the CVC)
 *          and ACK-2/NACK-2 (post-processing, built by the Dispatcher).
 *
 * @details The UART version duplicated this logic: cmd_validator.c and
 *          cmd_dispatcher.c each independently implemented their own
 *          byte-assembly routine for a structurally identical
 *          [Start][CmdType][Len][Payload][CRC][End] response frame. That
 *          duplication is consolidated here, since CAN FD's response
 *          frames are even simpler to build (no manual delimiter/CRC
 *          bytes - the controller's TX path handles bus framing).
 *
 *          ACK-1 frames contain "Frame Received"; NACK-1 frames contain
 *          "Invalid Frame Discarded"; ACK-2 frames contain "Processing
 *          Complete". Text is zero-padded to a valid CAN FD payload size.
 *          NACK-2 frames contain "Processing Failed" and retain the
 *          original CAN ID followed by a one-byte reason code.
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Phase      : CAN FD Migration (NEW - consolidates cmd_validator.c's and
 *              cmd_dispatcher.c's previously-duplicated response builders)
 */

#ifndef ACK_NACK_BUILDER_H
#define ACK_NACK_BUILDER_H

#ifdef __cplusplus
extern "C" {
#endif

#include "can_fd_types.h"

/**
 * @brief Build an ACK-1 frame (validation-stage success).
 *
 * @param[in]  originalCanId  CAN ID of the frame being acknowledged
 *                             (retained for API consistency; ACK-1 carries
 *                             the text message instead).
 * @param[out] outFrame       Populated with the ACK-1 frame.
 * @return true on success.
 */
bool AckNack_BuildAck1(uint32_t originalCanId, CanFdFrame_t *outFrame);

/**
 * @brief Build a NACK-1 frame (validation-stage failure).
 *
 * @param[in]  originalCanId  CAN ID of the frame being rejected.
 * @param[in]  reason         Validation failure reason (retained for API
 *                             consistency; NACK-1 carries the text message).
 * @param[out] outFrame       Populated with the NACK-1 frame.
 * @return true on success.
 */
bool AckNack_BuildNack1(uint32_t originalCanId, uint8_t reason, CanFdFrame_t *outFrame);

/**
 * @brief Build an ACK-2 frame (dispatch-stage success).
 *
 * @param[in]  originalCanId  CAN ID of the frame being acknowledged
 *                             (retained for API consistency; ACK-2 carries
 *                             the text message instead).
 * @param[out] outFrame       Populated with the ACK-2 frame.
 * @return true on success.
 */
bool AckNack_BuildAck2(uint32_t originalCanId, CanFdFrame_t *outFrame);

/**
 * @brief Build a NACK-2 frame (dispatch-stage failure).
 *
 * @param[in]  originalCanId  CAN ID of the frame being rejected.
 * @param[in]  reason         Dispatch failure reason (a DispatchOutcome_t
 *                              value, embedded as a 1-byte reason code).
 * @param[out] outFrame       Populated with the NACK-2 frame.
 * @return true on success.
 */
bool AckNack_BuildNack2(uint32_t originalCanId, uint8_t reason, CanFdFrame_t *outFrame);

#ifdef __cplusplus
}
#endif

#endif /* ACK_NACK_BUILDER_H */
