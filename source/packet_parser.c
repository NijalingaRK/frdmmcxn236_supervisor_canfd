/**
 * @file    packet_parser.c
 * @brief   Implementation of the Packet Parser.
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Phase      : CAN FD Migration (was packet_parser.c)
 */

#include <string.h>
#include "packet_parser.h"

PacketParseResult_t PacketParser_Parse(const QueuedFrame_t *queuedFrame, Packet_t *outPacket)
{
    uint16_t expectedDataLen;

    if ((queuedFrame == NULL) || (outPacket == NULL))
    {
        return PACKET_PARSE_NULL_INPUT;
    }

    /* Defensive structural check: the QueuedFrame_t's own bookkeeping
     * fields must agree with each other - same defensive-layering
     * approach used by the CVC and frame_queue.c. */
    expectedDataLen = (uint16_t)(queuedFrame->payloadLen + 1u);
    if (expectedDataLen != queuedFrame->frame.dataLen)
    {
        memset(outPacket, 0, sizeof(*outPacket));
        return PACKET_PARSE_INVALID_LENGTH;
    }

    outPacket->canId      = queuedFrame->frame.canId;
    outPacket->cmdType    = queuedFrame->cmdType;
    outPacket->payloadLen = queuedFrame->payloadLen;
    outPacket->payload    = queuedFrame->payload;

    return PACKET_PARSE_OK;
}
