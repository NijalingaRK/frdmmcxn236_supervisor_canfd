/**
 * @file    cmd_dispatcher.c
 * @brief   Implementation of the Command Dispatcher & Processing.
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Phase      : CAN FD Migration (was cmd_dispatcher.c)
 */

#include <string.h>
#include "cmd_dispatcher.h"
#include "cmd_dispatcher_config.h"
#include "subsystem_hal.h"
#include "telemetry_handler.h"
#include "can_fd_tx_hal.h"
#include "ack_nack_builder.h"

/**
 * @brief Look up a CmdType's classification in the placeholder table.
 *        UNCHANGED from the UART version.
 */
static bool CmdDispatcher_LookupKind(uint8_t cmdType, PacketKind_t *outKind)
{
    size_t i;
    for (i = 0u; i < CMD_DISPATCHER_TYPE_TABLE_COUNT; i++)
    {
        if (CMD_DISPATCHER_TYPE_TABLE[i].cmdType == cmdType)
        {
            *outKind = (CMD_DISPATCHER_TYPE_TABLE[i].kind == 0u) ? PACKET_KIND_TC : PACKET_KIND_TM;
            return true;
        }
    }
    return false;
}

/**
 * @brief Build and transmit ACK-2 for the CAN ID that carried this packet.
 */
static void CmdDispatcher_SendAck2(uint32_t canId)
{
    CanFdFrame_t frame;
    if (AckNack_BuildAck2(canId, &frame))
    {
        (void)CanFdTxHal_SendFrame(&frame);
    }
}

/**
 * @brief Build and transmit NACK-2 with a dispatch-stage reason code.
 */
static void CmdDispatcher_SendNack2(uint32_t canId, DispatchOutcome_t reason)
{
    CanFdFrame_t frame;
    if (AckNack_BuildNack2(canId, (uint8_t)reason, &frame))
    {
        (void)CanFdTxHal_SendFrame(&frame);
    }
}

void CmdDispatcher_Init(void)
{
    SubsystemHal_Init();
    TelemetryHandler_Init();
    CanFdTxHal_Init();
}

DispatchOutcome_t CmdDispatcher_Process(const Packet_t *packet)
{
    PacketKind_t kind;

    if (packet == NULL)
    {
        /* Nothing to acknowledge - no CAN ID is known, so no ACK-2/NACK-2
         * frame can be meaningfully built. Defensive/API-misuse case;
         * genuine pipeline output (Packet Parser) never passes NULL. */
        return DISPATCH_OUTCOME_NULL_PACKET;
    }

    if (!CmdDispatcher_LookupKind(packet->cmdType, &kind))
    {
        CmdDispatcher_SendNack2(packet->canId, DISPATCH_OUTCOME_UNKNOWN_PACKET_KIND);
        return DISPATCH_OUTCOME_UNKNOWN_PACKET_KIND;
    }

    if (kind == PACKET_KIND_TC)
    {
        /* Forward to the subsystem and WAIT (synchronous call) for
         * processing to complete before generating any response -
         * UNCHANGED behavior from the UART version. */
        SubsystemStatus_t status = SubsystemHal_ProcessCommand(packet->cmdType,
                                                                 packet->payload,
                                                                 packet->payloadLen);
        if (status == SUBSYSTEM_STATUS_OK)
        {
            CmdDispatcher_SendAck2(packet->canId);
            return DISPATCH_OUTCOME_TC_SUCCESS;
        }

        CmdDispatcher_SendNack2(packet->canId, DISPATCH_OUTCOME_TC_SUBSYSTEM_FAILED);
        return DISPATCH_OUTCOME_TC_SUBSYSTEM_FAILED;
    }
    else /* PACKET_KIND_TM */
    {
        TelemetryHandlerStatus_t status = TelemetryHandler_Process(packet->canId,
                                                                     packet->cmdType,
                                                                     packet->payload,
                                                                     packet->payloadLen);
        if (status == TELEMETRY_HANDLER_OK)
        {
            CmdDispatcher_SendAck2(packet->canId);
            return DISPATCH_OUTCOME_TM_SUCCESS;
        }

        CmdDispatcher_SendNack2(packet->canId, DISPATCH_OUTCOME_TM_HANDLER_FAILED);
        return DISPATCH_OUTCOME_TM_HANDLER_FAILED;
    }
}
