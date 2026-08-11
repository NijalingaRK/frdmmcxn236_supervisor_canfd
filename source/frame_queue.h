/**
 * @file    frame_queue.h
 * @brief   Public API for the Frame Queue.
 *
 * @details A fixed-depth, statically-allocated FIFO that decouples the
 *          Command Validation Controller from the Packet Parser /
 *          Dispatcher stage. No dynamic memory allocation, no OS/RTOS
 *          dependency - unchanged design from the UART version
 *          (frame_queue.c's ring-buffer mechanics are reused verbatim);
 *          only the stored payload type changed from a raw UART byte
 *          buffer to a CanFdFrame_t.
 *
 *          Responsibilities (unchanged from the UART version):
 *              - Store a complete CAN FD frame + its parsed CmdType/payload
 *              - Retrieve frames in FIFO (first-in, first-out) order
 *              - Reject (fail-safe) new frames when full, keeping the
 *                oldest data rather than silently overwriting it
 *
 *          Explicitly OUT of scope (deferred further):
 *              - Deciding which frames are eligible for queuing (the
 *                caller's job, informed by the CVC's verdict)
 *              - Dispatching/routing a dequeued frame to a handler
 *              - Thread/ISR synchronization (same single-context
 *                assumption as the UART version - see note below)
 *
 * @note Concurrency: Enqueue/Dequeue/Peek are assumed to be called from
 *       a single execution context (e.g. the main super-loop), NOT from
 *       an ISR. If CAN FD's higher frame rate ever requires enqueuing
 *       directly from an interrupt handler, add critical-section guards
 *       around the head/count updates in frame_queue.c at that time.
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Phase      : CAN FD Migration (was frame_queue.h)
 */

#ifndef FRAME_QUEUE_H
#define FRAME_QUEUE_H

#ifdef __cplusplus
extern "C" {
#endif

#include "can_fd_types.h"
#include "frame_queue_config.h"

/**
 * @brief Result codes returned by FrameQueue_Enqueue().
 */
typedef enum
{
    FRAME_QUEUE_OK = 0,           /**< Frame stored successfully          */
    FRAME_QUEUE_FULL,             /**< Queue at FRAME_QUEUE_DEPTH capacity;
                                        new frame rejected, oldest kept    */
    FRAME_QUEUE_INVALID_FRAME     /**< frame failed a basic structural
                                        sanity check (dataLen out of range
                                        / no Command Type byte present)
                                        and was not stored                */
} FrameQueueResult_t;

/**
 * @brief One stored frame: the complete CAN FD frame plus already-parsed
 *        convenience fields.
 */
typedef struct
{
    CanFdFrame_t frame;             /**< Full CAN FD frame (ID/DLC/data)  */
    uint8_t  cmdType;                /**< Command Type byte (data[0])     */
    uint16_t payloadLen;             /**< dataLen - 1                     */
    const uint8_t *payload;          /**< Points INTO this struct's own
                                           frame.data[] (valid for the
                                           lifetime of this struct)        */
} QueuedFrame_t;

/** @brief Initialize (or reset) the frame queue to empty. */
void FrameQueue_Init(void);

/**
 * @brief Reset the queue to empty, discarding any stored frames.
 *
 * @details Identical effect to FrameQueue_Init() but named separately for
 *          call-site clarity (e.g. invoking on a fault-recovery path).
 */
void FrameQueue_Reset(void);

/**
 * @brief Copy a CAN FD frame into the queue (enqueue at the tail).
 *
 * @param[in] frame  Pointer to the frame to store.
 *
 * @return FRAME_QUEUE_OK on success.
 *         FRAME_QUEUE_FULL if the queue already holds FRAME_QUEUE_DEPTH
 *         frames - the new frame is dropped, queue left unchanged.
 *         FRAME_QUEUE_INVALID_FRAME if frame fails a basic structural
 *         sanity check - nothing is stored.
 *
 * @note Performs a full copy into internal storage; the caller's frame
 *       may be reused/overwritten immediately after this call returns.
 */
FrameQueueResult_t FrameQueue_Enqueue(const CanFdFrame_t *frame);

/**
 * @brief Remove and return the oldest queued frame (dequeue from head).
 *
 * @param[out] outFrame  Populated with a full copy of the oldest frame.
 * @return true if a frame was dequeued, false if the queue was empty.
 */
bool FrameQueue_Dequeue(QueuedFrame_t *outFrame);

/**
 * @brief Copy the oldest queued frame WITHOUT removing it.
 *
 * @param[out] outFrame  Populated with a full copy of the oldest frame.
 * @return true if a frame was available to peek, false if empty.
 */
bool FrameQueue_Peek(QueuedFrame_t *outFrame);

/** @return Number of frames currently stored (0..FRAME_QUEUE_DEPTH). */
uint16_t FrameQueue_Count(void);

/** @return true if the queue holds zero frames. */
bool FrameQueue_IsEmpty(void);

/** @return true if the queue holds FRAME_QUEUE_DEPTH frames. */
bool FrameQueue_IsFull(void);

/**
 * @brief Diagnostic counters, useful for FDIR / telemetry reporting.
 */
typedef struct
{
    uint32_t enqueuedTotal;        /**< Total successful enqueues ever    */
    uint32_t dequeuedTotal;        /**< Total successful dequeues ever    */
    uint32_t droppedFullCount;     /**< Enqueue attempts rejected: FULL   */
    uint32_t droppedInvalidCount;  /**< Enqueue attempts rejected: invalid
                                         frame                            */
} FrameQueueDiag_t;

/**
 * @brief Read the current diagnostic counters.
 *
 * @param[out] outDiag  Populated with a copy of the current counters.
 */
void FrameQueue_GetDiagnostics(FrameQueueDiag_t *outDiag);

#ifdef __cplusplus
}
#endif

#endif /* FRAME_QUEUE_H */
