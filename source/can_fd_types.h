/**
 * @file    can_fd_types.h
 * @brief   Shared CAN FD frame representation used across the whole
 *          receive -> validate -> queue -> parse -> dispatch pipeline.
 *
 * @details Replaces the UART version's flat "raw byte buffer + length"
 *          representation. A CAN FD frame is delivered by the controller
 *          hardware as an already-decoded unit (ID + DLC + data), so
 *          there is no delimiter/length-field byte layout to define here
 *          the way uart_rx_config.h had to for UART.
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Phase      : CAN FD Migration
 */

#ifndef CAN_FD_TYPES_H
#define CAN_FD_TYPES_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/** Maximum CAN FD data field size in bytes (DLC code 15 -> 64 bytes). */
#define CAN_FD_MAX_DATA_LEN (64u)

/**
 * @brief One complete CAN FD frame, as delivered by the controller.
 *
 * @note `dlc` is the raw 4-bit DLC code (0-15) as it appears on the bus;
 *       `dataLen` is that code already decoded into a byte count via the
 *       standard CAN FD DLC table (see CanFd_DecodeDlc()). Both are kept
 *       so higher layers never need to re-derive one from the other.
 */
typedef struct
{
    uint32_t canId;                        /**< 11-bit or 29-bit CAN ID   */
    uint8_t  dlc;                          /**< Raw DLC code, 0-15        */
    uint16_t dataLen;                      /**< Decoded byte length, 0-64 */
    uint8_t  data[CAN_FD_MAX_DATA_LEN];    /**< Frame data field          */
    bool     brs;                          /**< Bit Rate Switch used      */
    bool     esi;                          /**< Error State Indicator     */
} CanFdFrame_t;

/**
 * @brief Decode a raw CAN FD DLC code (0-15) into a byte length (0-64).
 *
 * @details DLC codes 0-8 map 1:1 to byte counts 0-8 (classic CAN range).
 *          FD-only codes 9-15 map to 12/16/20/24/32/48/64 respectively.
 *
 * @param[in] dlc  Raw DLC code, expected in range 0-15.
 * @return Decoded byte length, or 0 if dlc is out of the valid 0-15 range.
 */
static inline uint16_t CanFd_DecodeDlc(uint8_t dlc)
{
    static const uint16_t lut[16] =
    {
        0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u,
        12u, 16u, 20u, 24u, 32u, 48u, 64u
    };
    return (dlc < 16u) ? lut[dlc] : 0u;
}

#ifdef __cplusplus
}
#endif

#endif /* CAN_FD_TYPES_H */
