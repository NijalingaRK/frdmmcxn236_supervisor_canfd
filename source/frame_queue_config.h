/**
 * @file    frame_queue_config.h
 * @brief   Editable configuration for the Frame Queue.
 *
 * @details Each slot now costs sizeof(QueuedFrame_t) ~= sizeof(CanFdFrame_t)
 *          (~74 bytes) + ~8 bytes of derived metadata, vs. ~273 bytes per
 *          slot in the UART version (UART_RX_MAX_FRAME_SIZE=263 + meta).
 *          That is roughly a 3.5x reduction in per-slot RAM cost, so the
 *          depth has been increased accordingly for the same RAM budget
 *          the UART version used at depth 4 (~1.1 KB) while still leaving
 *          headroom for CAN FD's higher potential burst rate.
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Phase      : CAN FD Migration
 */

#ifndef FRAME_QUEUE_CONFIG_H
#define FRAME_QUEUE_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Maximum number of validated frames the queue can hold simultaneously.
 */
#define FRAME_QUEUE_DEPTH  (8u)

#ifdef __cplusplus
}
#endif

#endif /* FRAME_QUEUE_CONFIG_H */
