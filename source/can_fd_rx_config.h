/**
 * @file    can_fd_rx_config.h
 * @brief   Compile-time configuration for the CAN FD receive module.
 *
 * @details Replaces uart_rx_config.h's delimiter/byte-offset constants
 *          (meaningless for CAN FD - the controller already delimits
 *          frames) with the one thing the RX layer genuinely needs to
 *          size itself: how many frames its ISR-to-main ring buffer must
 *          hold to survive a burst without dropping frames.
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Phase      : CAN FD Migration
 */

#ifndef CAN_FD_RX_CONFIG_H
#define CAN_FD_RX_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Depth of the ISR-to-main-loop ring buffer in can_fd_rx.c. CAN FD frames
 * can arrive back-to-back far faster than the old single-slot
 * "FrameReady" flag (borrowed from the byte-oriented UART design) could
 * safely absorb, so this module uses a real ring buffer sized for burst
 * tolerance rather than a one-frame flag.
 */
#define CAN_FD_RX_RING_DEPTH (8u)

#ifdef __cplusplus
}
#endif

#endif /* CAN_FD_RX_CONFIG_H */
