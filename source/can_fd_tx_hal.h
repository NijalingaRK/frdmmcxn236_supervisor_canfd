/**
 * @file    can_fd_tx_hal.h
 * @brief   Portable interface for transmitting a complete CAN FD frame
 *          (ACK-1/NACK-1 built by the Command Validation Controller, or
 *          ACK-2/NACK-2 built by the Command Dispatcher) over the
 *          Supervisor MCU <-> Satellite Bus CAN FD link.
 *
 * @details Mirrors the old uart_tx_hal.h pattern: a portable interface
 *          with a PC/host mock implementation for development and
 *          testing, swappable for a real target implementation without
 *          changing any calling code. Unlike UART TX, no manual byte
 *          framing (delimiters/CRC) is needed here - the caller supplies
 *          a structured CanFdFrame_t and the controller/peripheral
 *          handles bus-level framing itself.
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Phase      : CAN FD Migration
 */

#ifndef CAN_FD_TX_HAL_H
#define CAN_FD_TX_HAL_H

#ifdef __cplusplus
extern "C" {
#endif

#include "can_fd_types.h"

/** @brief Initialize the CAN FD transmit path. */
void CanFdTxHal_Init(void);

/**
 * @brief Transmit a complete CAN FD frame.
 *
 * @param[in] frame  Pointer to the frame to send (ID/DLC/data already
 *                     populated by the caller).
 *
 * @return true if the frame was accepted for transmission, false on
 *         failure (e.g. NULL frame, oversized data, bus-off, or a real
 *         target's TX path reporting an error/arbitration loss).
 */
bool CanFdTxHal_SendFrame(const CanFdFrame_t *frame);

#ifdef __cplusplus
}
#endif

#endif /* CAN_FD_TX_HAL_H */
