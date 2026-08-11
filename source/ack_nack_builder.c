/**
 * @file    ack_nack_builder.c
 * @brief   Implementation of the shared ACK/NACK CAN FD frame builder.
 *
 * @details Every response frame carries a fixed binary header
 *          (originalCanId, big-endian 4 bytes; reason, 1 byte, NACK-only)
 *          followed by a human-readable text message. The header is what
 *          makes a response usable on a shared bus - without it, an ACK
 *          or NACK cannot be correlated back to the command it answers,
 *          and a NACK can't say *why* it failed. The text message is
 *          kept purely for readability (e.g. console/log tooling); the
 *          header bytes are the part that matters operationally.
 *
 *          Frame layout:
 *              ACK-1 / ACK-2:   [CanID:4][Message]
 *              NACK-1 / NACK-2: [CanID:4][Reason:1][Message]
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Phase      : CAN FD Migration (NEW)
 */

#include <string.h>
#include "ack_nack_builder.h"
#include "cmd_validation_controller_config.h"
#include "cmd_dispatcher_config.h"

#define ACK1_MESSAGE  "Frame Received"
#define NACK1_MESSAGE "Invalid Frame Discarded"
#define ACK2_MESSAGE  "Processing Complete"
#define NACK2_MESSAGE "Processing Failed"

#define ACK_NACK_HEADER_LEN_NO_REASON  (4u)  /* CanID only            */
#define ACK_NACK_HEADER_LEN_WITH_REASON (5u) /* CanID + Reason        */

/**
 * @brief Valid CAN FD data-length values, indexed by DLC code (0-15).
 *        Mirrors CanFd_DecodeDlc()'s table in can_fd_types.h.
 */
static const uint16_t CANFD_DLC_LENGTHS[16] =
{
    0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u,
    12u, 16u, 20u, 24u, 32u, 48u, 64u
};

/**
 * @brief Find the smallest valid CAN FD DLC whose decoded length is
 *        >= totalLen.
 *
 * @return true if totalLen fits within CAN_FD_MAX_DATA_LEN and a DLC was
 *         found (outDlc/outDataLen populated); false if totalLen exceeds
 *         the 64-byte CAN FD payload limit.
 */
static bool AckNack_FindDlcForLength(uint16_t totalLen, uint8_t *outDlc, uint16_t *outDataLen)
{
    uint8_t dlc;

    if (totalLen > CAN_FD_MAX_DATA_LEN)
    {
        return false;
    }

    for (dlc = 0u; dlc < 16u; dlc++)
    {
        if (totalLen <= CANFD_DLC_LENGTHS[dlc])
        {
            *outDlc = dlc;
            *outDataLen = CANFD_DLC_LENGTHS[dlc];
            return true;
        }
    }

    return false; /* unreachable: 64 is the table's max entry */
}

/**
 * @brief Build a response frame: [CanID:4][Reason:1 if present][Message].
 *
 * @details The header (CAN ID + optional reason) is always written in
 *          full - it is never truncated. If the requested message does
 *          not fit in the remaining space of the largest CAN FD frame
 *          (64 bytes total), the message is truncated to fit; the header
 *          always survives intact since it's the part a receiver
 *          actually needs to correlate and act on the response.
 */
static bool AckNack_BuildResponseFrame(uint32_t responseCanId,
                                        uint32_t originalCanId,
                                        bool reasonPresent,
                                        uint8_t reason,
                                        const char *message,
                                        uint16_t messageLen,
                                        CanFdFrame_t *outFrame)
{
    uint16_t headerLen = reasonPresent ? ACK_NACK_HEADER_LEN_WITH_REASON
                                        : ACK_NACK_HEADER_LEN_NO_REASON;
    uint16_t maxMessageLen;
    uint16_t totalLen;
    uint8_t  dlc;
    uint16_t dataLen;

    if (outFrame == NULL)
    {
        return false;
    }

    maxMessageLen = (uint16_t)(CAN_FD_MAX_DATA_LEN - headerLen);
    if (messageLen > maxMessageLen)
    {
        messageLen = maxMessageLen; /* defensive truncation; header is never touched */
    }

    totalLen = (uint16_t)(headerLen + messageLen);
    if (!AckNack_FindDlcForLength(totalLen, &dlc, &dataLen))
    {
        return false;
    }

    memset(outFrame, 0, sizeof(*outFrame));
    outFrame->canId = responseCanId;
    outFrame->dlc = dlc;
    outFrame->dataLen = dataLen; /* may be > totalLen; remainder is zero-padding */

    outFrame->data[0] = (uint8_t)((originalCanId >> 24) & 0xFFu);
    outFrame->data[1] = (uint8_t)((originalCanId >> 16) & 0xFFu);
    outFrame->data[2] = (uint8_t)((originalCanId >> 8) & 0xFFu);
    outFrame->data[3] = (uint8_t)(originalCanId & 0xFFu);

    if (reasonPresent)
    {
        outFrame->data[4] = reason;
    }

    if ((message != NULL) && (messageLen > 0u))
    {
        memcpy(&outFrame->data[headerLen], message, messageLen);
    }

    return true;
}

bool AckNack_BuildAck1(uint32_t originalCanId, CanFdFrame_t *outFrame)
{
    return AckNack_BuildResponseFrame(CVC_ACK1_CAN_ID, originalCanId, false, 0u,
                                       ACK1_MESSAGE, (uint16_t)(sizeof(ACK1_MESSAGE) - 1u),
                                       outFrame);
}

bool AckNack_BuildNack1(uint32_t originalCanId, uint8_t reason, CanFdFrame_t *outFrame)
{
    return AckNack_BuildResponseFrame(CVC_NACK1_CAN_ID, originalCanId, true, reason,
                                       NACK1_MESSAGE, (uint16_t)(sizeof(NACK1_MESSAGE) - 1u),
                                       outFrame);
}

bool AckNack_BuildAck2(uint32_t originalCanId, CanFdFrame_t *outFrame)
{
    return AckNack_BuildResponseFrame(CMD_DISPATCHER_ACK2_CAN_ID, originalCanId, false, 0u,
                                       ACK2_MESSAGE, (uint16_t)(sizeof(ACK2_MESSAGE) - 1u),
                                       outFrame);
}

bool AckNack_BuildNack2(uint32_t originalCanId, uint8_t reason, CanFdFrame_t *outFrame)
{
    return AckNack_BuildResponseFrame(CMD_DISPATCHER_NACK2_CAN_ID, originalCanId, true, reason,
                                       NACK2_MESSAGE, (uint16_t)(sizeof(NACK2_MESSAGE) - 1u),
                                       outFrame);
}