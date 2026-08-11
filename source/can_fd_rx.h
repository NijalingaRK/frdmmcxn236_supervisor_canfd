/**
 * @file    can_fd_rx.h
 * @brief   Public API for the Supervisor MCU CAN FD Receive Module.
 *
 * @details Replaces uart_rx.h. This module is responsible ONLY for
 *          accepting complete CAN FD frames handed to it by the RX
 *          FIFO/mailbox ISR and buffering them (ring buffer) for pickup
 *          by the application/main loop. It performs:
 *              - Interrupt-driven, one-frame-at-a-time acceptance
 *              - Ring-buffer storage (burst tolerant, unlike the old
 *                single-slot "FrameReady" model - see can_fd_rx_config.h)
 *              - FrameAvailable signaling to the application layer
 *
 *          This module explicitly does NOT perform (deferred to later
 *          stages, same separation of concerns as the UART design):
 *              - CAN ID / DLC / Command Type validation
 *              - ACK / NACK generation
 *              - Frame routing or queuing to other subsystems
 *
 *          Unlike uart_rx.c, there is NO byte-level state machine here:
 *          CAN FD controller hardware already guarantees frame framing,
 *          bit-stuffing, and data-link CRC - this module's whole "walk
 *          the wire byte by byte" reason for existing on the UART side
 *          is gone.
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Phase      : CAN FD Migration
 */

#ifndef CAN_FD_RX_H
#define CAN_FD_RX_H

#ifdef __cplusplus
extern "C" {
#endif

#include "can_fd_types.h"
#include "can_fd_rx_config.h"

/**
 * @brief Initialize the CAN FD receive module.
 *
 * Resets the ring buffer and counters, and initializes the underlying
 * CAN FD controller (via the HAL) for interrupt-driven reception.
 */
void CanFdRx_Init(void);

/**
 * @brief Reset the ring buffer, discarding any buffered frames.
 *
 * Does NOT touch the underlying CAN FD controller configuration. Safe to
 * call from either interrupt or application context.
 */
void CanFdRx_Reset(void);

/**
 * @brief Feed one fully-received CAN FD frame into the ring buffer.
 *
 * @details This is the sole entry point that advances frame reception.
 *          Intended to be called from the CAN FD RX FIFO/mailbox
 *          interrupt handler (ISR context) with the frame the peripheral
 *          just delivered, but is written as plain reentrant-safe C so
 *          it can equally be called from a simulation harness.
 *
 * @param[in] frame  Pointer to the newly received frame. Copied into the
 *                     ring buffer; the caller's storage may be reused
 *                     immediately after this call returns.
 *
 * @return true if the frame was accepted (ring buffer had room), false
 *         if the ring buffer was full and the frame was dropped
 *         (diagnostic counter incremented - see CanFdRx_GetOverflowCount()).
 */
bool CanFdRx_FrameReceivedISR(const CanFdFrame_t *frame);

/** @return true if at least one frame is currently buffered. */
bool CanFdRx_IsFrameAvailable(void);

/**
 * @brief Pop the oldest buffered frame (FIFO order).
 *
 * @param[out] outFrame  Populated with the oldest frame on success.
 * @return true if a frame was available and copied out, false if the
 *         ring buffer was empty.
 */
bool CanFdRx_GetFrame(CanFdFrame_t *outFrame);

/** @return Number of frames dropped due to ring-buffer overflow. */
uint32_t CanFdRx_GetOverflowCount(void);

/** @return Total number of frames successfully received since Init(). */
uint32_t CanFdRx_GetFramesReceivedCount(void);

#ifdef __cplusplus
}
#endif

#endif /* CAN_FD_RX_H */
