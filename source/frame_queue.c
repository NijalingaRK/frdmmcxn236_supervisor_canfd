/**
 * @file    frame_queue.c
 * @brief   Implementation of the Frame Queue: a fixed-depth, array-based
 *          circular buffer FIFO. Ring-buffer mechanics are reused
 *          verbatim from the UART version; only the stored payload type
 *          (CanFdFrame_t instead of a raw UART byte buffer) changed.
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Phase      : CAN FD Migration (was frame_queue.c)
 */

#include <string.h>
#include "frame_queue.h"

typedef struct
{
    QueuedFrame_t slots[FRAME_QUEUE_DEPTH];
    uint16_t head;
    uint16_t count;
    FrameQueueDiag_t diag;
} FrameQueueCtrl_t;

static FrameQueueCtrl_t s_queue;

/**
 * @brief Basic structural sanity check on a CAN FD frame before storing
 *        it. Mirrors the CVC's own checks by design (defensive layering -
 *        each module independently validates its own inputs instead of
 *        implicitly trusting the caller), same rationale documented in
 *        the UART version's frame_queue.c.
 */
static bool FrameQueue_IsStructurallyValid(const CanFdFrame_t *frame)
{
    if (frame == NULL)
    {
        return false;
    }
    if ((frame->dataLen == 0u) || (frame->dataLen > CAN_FD_MAX_DATA_LEN))
    {
        return false;
    }
    return true;
}

static void FrameQueue_PopulateSlot(QueuedFrame_t *slot, const CanFdFrame_t *frame)
{
    slot->frame      = *frame;
    slot->cmdType     = slot->frame.data[0];
    slot->payloadLen  = (uint16_t)(slot->frame.dataLen - 1u);
    slot->payload     = (slot->frame.dataLen > 1u) ? &slot->frame.data[1] : NULL;
}

void FrameQueue_Init(void)
{
    memset(&s_queue, 0, sizeof(s_queue));
}

void FrameQueue_Reset(void)
{
    FrameQueueDiag_t savedDiag = s_queue.diag;
    memset(&s_queue, 0, sizeof(s_queue));
    s_queue.diag = savedDiag;
}

FrameQueueResult_t FrameQueue_Enqueue(const CanFdFrame_t *frame)
{
    uint16_t tailIndex;

    if (!FrameQueue_IsStructurallyValid(frame))
    {
        s_queue.diag.droppedInvalidCount++;
        return FRAME_QUEUE_INVALID_FRAME;
    }

    if (s_queue.count >= FRAME_QUEUE_DEPTH)
    {
        s_queue.diag.droppedFullCount++;
        return FRAME_QUEUE_FULL;
    }

    tailIndex = (uint16_t)((s_queue.head + s_queue.count) % FRAME_QUEUE_DEPTH);
    FrameQueue_PopulateSlot(&s_queue.slots[tailIndex], frame);

    s_queue.count++;
    s_queue.diag.enqueuedTotal++;
    return FRAME_QUEUE_OK;
}

bool FrameQueue_Dequeue(QueuedFrame_t *outFrame)
{
    if ((outFrame == NULL) || (s_queue.count == 0u))
    {
        return false;
    }

    *outFrame = s_queue.slots[s_queue.head];
    /* outFrame->payload above still points into s_queue.slots[head].frame
     * (the source struct), which is not valid once this slot is reused by
     * a future Enqueue. Repoint it into the CALLER's own copy, same
     * pattern as the UART version. */
    outFrame->payload = (outFrame->frame.dataLen > 1u) ? &outFrame->frame.data[1] : NULL;

    s_queue.head = (uint16_t)((s_queue.head + 1u) % FRAME_QUEUE_DEPTH);
    s_queue.count--;
    s_queue.diag.dequeuedTotal++;
    return true;
}

bool FrameQueue_Peek(QueuedFrame_t *outFrame)
{
    if ((outFrame == NULL) || (s_queue.count == 0u))
    {
        return false;
    }

    *outFrame = s_queue.slots[s_queue.head];
    outFrame->payload = (outFrame->frame.dataLen > 1u) ? &outFrame->frame.data[1] : NULL;
    return true;
}

uint16_t FrameQueue_Count(void)
{
    return s_queue.count;
} 

bool FrameQueue_IsEmpty(void)
{
    return (s_queue.count == 0u);
}

bool FrameQueue_IsFull(void)
{
    return (s_queue.count >= FRAME_QUEUE_DEPTH);
}

void FrameQueue_GetDiagnostics(FrameQueueDiag_t *outDiag)
{
    if (outDiag != NULL)
    {
        *outDiag = s_queue.diag;
    }
}
