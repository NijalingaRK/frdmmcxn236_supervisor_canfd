/**
 * @file    can_fd_hal.h
 * @brief   Hardware Abstraction Layer interface for CAN FD reception.
 *
 * @details Decouples can_fd_rx.c from any specific CAN FD controller.
 *          A real target implementation talks to actual controller
 *          registers/RX FIFO and calls CanFdRx_FrameReceivedISR() once
 *          per received frame (NOT once per byte - CAN FD hardware
 *          delivers whole frames, unlike the UART peripheral this
 *          replaces).
 *
 *          For host-side development/testing, can_fd_hal_sim.c
 *          implements this same interface on a PC, sourcing frames from
 *          a predefined array and invoking the receive module exactly as
 *          a real RX FIFO ISR would - one frame per call.
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Phase      : CAN FD Migration
 */

#ifndef CAN_FD_HAL_H
#define CAN_FD_HAL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Initialize the physical (or simulated) CAN FD controller.
 *
 * Configures bit timing (nominal + data phase), acceptance filters, and
 * enables RX FIFO interrupts. On the PC simulation target, this prepares
 * the chosen frame source (static array).
 */
void CanFdHal_Init(void);

/** @brief Enable CAN FD RX interrupt generation. */
void CanFdHal_EnableRxInterrupt(void);

/** @brief Disable CAN FD RX interrupt generation. */
void CanFdHal_DisableRxInterrupt(void);

/**
 * @brief Query the controller's bus-error state.
 *
 * @details CAN has no UART equivalent for this: error-active, error-
 *          passive, and bus-off states are derived from hardware TX/RX
 *          error counters. Bus-off must gate all transmission, including
 *          ACK/NACK frames.
 */
typedef enum
{
    CAN_FD_BUS_ERROR_ACTIVE = 0,
    CAN_FD_BUS_ERROR_PASSIVE,
    CAN_FD_BUS_OFF
} CanFdBusState_t;

CanFdBusState_t CanFdHal_GetBusState(void);

#ifdef __cplusplus
}
#endif

#endif /* CAN_FD_HAL_H */
