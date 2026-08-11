/**
 * @file    packet_parser.h
 * @brief   Public API for the Packet Parser.
 *
 * @details Consumes a QueuedFrame_t previously dequeued from the Frame
 *          Queue and extracts a clean, minimal Packet_t: Command Type
 *          plus a payload pointer/length (and, for CAN FD, the
 *          originating CAN ID - useful if TC routing ever needs to key
 *          off ID rather than CmdType). This gives the Dispatcher a
 *          stable interface to program against, without needing to know
 *          about the Frame Queue's internal layout.
 *
 *          This module is essentially UNCHANGED from the UART version:
 *          because it was designed to depend only on frame_queue.h's
 *          *types*, not on any UART-specific byte-offset knowledge, the
 *          transport swap barely touches it - only the field-extraction
 *          in packet_parser.c is re-pointed at the new QueuedFrame_t
 *          layout. Packet_t's shape does not need to change at all.
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Phase      : CAN FD Migration (was packet_parser.h)
 */

#ifndef PACKET_PARSER_H
#define PACKET_PARSER_H

#ifdef __cplusplus
extern "C" {
#endif

#include "frame_queue.h"

/**
 * @brief Result codes returned by PacketParser_Parse().
 */
typedef enum
{
    PACKET_PARSE_OK = 0,          /**< Packet extracted successfully      */
    PACKET_PARSE_NULL_INPUT,      /**< queuedFrame or outPacket was NULL  */
    PACKET_PARSE_INVALID_LENGTH   /**< queuedFrame's internal length fields
                                        are inconsistent (defensive check;
                                        should not occur for frames sourced
                                        from FrameQueue_Dequeue()/Peek())  */
} PacketParseResult_t;

/**
 * @brief A minimal, clean packet view: Command Type + payload (+ CAN ID).
 *
 * @note `payload` points INTO the QueuedFrame_t passed to
 *       PacketParser_Parse() - valid for exactly as long as that
 *       QueuedFrame_t instance is valid/unmodified.
 */
typedef struct
{
    uint32_t canId;          /**< Originating CAN ID (new vs. UART Packet_t) */
    uint8_t  cmdType;         /**< Command Type byte                        */
    uint16_t payloadLen;      /**< Number of valid bytes at payload[]        */
    const uint8_t *payload;   /**< Opaque payload byte range (may be NULL
                                    only if payloadLen == 0)                 */
} Packet_t;

/**
 * @brief Extract a Packet_t (Command Type + payload + CAN ID) from a
 *        QueuedFrame_t.
 *
 * @param[in]  queuedFrame  Pointer to a frame previously obtained from
 *                            FrameQueue_Dequeue() or FrameQueue_Peek().
 * @param[out] outPacket    Populated on success.
 *
 * @return PACKET_PARSE_OK on success.
 *         PACKET_PARSE_NULL_INPUT if either pointer argument is NULL.
 *         PACKET_PARSE_INVALID_LENGTH if queuedFrame's declared payload
 *         length is inconsistent with its frame data length (defensive).
 */
PacketParseResult_t PacketParser_Parse(const QueuedFrame_t *queuedFrame, Packet_t *outPacket);

#ifdef __cplusplus
}
#endif

#endif /* PACKET_PARSER_H */
