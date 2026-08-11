/**
 * @file    cmd_dispatcher.h
 * @brief   Public API for the Command Dispatcher & Processing.
 *
 * @details Consumes a Packet_t (from the Packet Parser) and:
 *              1. Classifies it as Telecommand (TC) or Telemetry (TM)
 *                 using the placeholder lookup table in
 *                 cmd_dispatcher_config.h. A CmdType absent from that
 *                 table is treated as an invalid packet.
 *              2. TC  -> forwards to SubsystemHal_ProcessCommand() and
 *                        waits (synchronous call) for the result.
 *              3. TM  -> forwards to TelemetryHandler_Process() (NOT a
 *                        storage HAL - persistent storage is explicitly
 *                        out of scope for this project; see
 *                        telemetry_handler.h).
 *              4. On success, builds and transmits (via
 *                 CanFdTxHal_SendFrame()) an ACK-2 frame. On any failure,
 *                 builds and transmits a NACK-2 frame instead.
 *
 *          This module's classification/branching logic is UNCHANGED
 *          from the UART version - only its two edges changed: the
 *          transmit call (CAN FD instead of UART) and the TM target
 *          (TelemetryHandler instead of TelemetryStorageHal, since
 *          persistent storage/logging is out of scope for this
 *          migration).
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Phase      : CAN FD Migration (was cmd_dispatcher.h)
 */

#ifndef CMD_DISPATCHER_H
#define CMD_DISPATCHER_H

#ifdef __cplusplus
extern "C" {
#endif

#include "packet_parser.h"

/**
 * @brief Packet classification: Telecommand vs Telemetry. UNCHANGED.
 */
typedef enum
{
    PACKET_KIND_TC = 0,  /**< Telecommand - forwarded to a subsystem     */
    PACKET_KIND_TM = 1   /**< Telemetry / health monitoring - handled    */
} PacketKind_t;

/**
 * @brief Outcome of dispatching one packet. UNCHANGED enum values from
 *        the UART version (TELEMETRY_STORAGE wording generalized to
 *        TM_HANDLER since there is no persistence anymore).
 */
typedef enum
{
    DISPATCH_OUTCOME_TC_SUCCESS = 0,          /**< TC processed OK, ACK-2 sent */
    DISPATCH_OUTCOME_TM_SUCCESS = 1,          /**< TM handled OK, ACK-2 sent   */
    DISPATCH_OUTCOME_TC_SUBSYSTEM_FAILED = 2, /**< Subsystem failed, NACK-2    */
    DISPATCH_OUTCOME_TM_HANDLER_FAILED = 3,   /**< TM handler failed, NACK-2   */
    DISPATCH_OUTCOME_UNKNOWN_PACKET_KIND = 4, /**< CmdType not in the TC/TM
                                                     table, NACK-2 sent        */
    DISPATCH_OUTCOME_NULL_PACKET = 5          /**< packet was NULL; nothing
                                                     can be acknowledged, so
                                                     NO frame is sent          */
} DispatchOutcome_t;

/**
 * @brief Initialize the Command Dispatcher and the HAL modules it drives
 *        (subsystem link, telemetry handler, CAN FD TX).
 */
void CmdDispatcher_Init(void);

/**
 * @brief Process one validated packet: classify, forward/handle, and
 *        send the resulting ACK-2 or NACK-2.
 *
 * @param[in] packet  A packet previously extracted by
 *                      PacketParser_Parse(). Must not be NULL for a
 *                      response to be generated.
 *
 * @return The outcome of processing this packet. The corresponding
 *         ACK-2/NACK-2 frame (if any) has already been handed to
 *         CanFdTxHal_SendFrame() by the time this function returns -
 *         synchronous, blocking call end to end (unchanged behavior).
 */
DispatchOutcome_t CmdDispatcher_Process(const Packet_t *packet);

#ifdef __cplusplus
}
#endif

#endif /* CMD_DISPATCHER_H */
