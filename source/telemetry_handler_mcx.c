/**
 * @file    telemetry_handler_mcx.c
 * @brief   Target implementation of telemetry_handler.h for the
 *          FRDM-MCXN236 board. Replaces telemetry_handler_mock.c.
 *
 * @details The PC version appends each TM packet to telemetry_log.txt on
 *          the host filesystem. There is no filesystem on this target,
 *          so this implementation prints the same information over the
 *          debug console (LPUART4 / VCOM) in the same
 *          "CAN ID=.. CmdType=.. Payload=.." format used by the PC
 *          demo's log entries, so output is directly comparable between
 *          the two. Swap this for a real persistent telemetry store
 *          (flash log, SD card, ground-link buffer, etc.) once that
 *          subsystem is defined.
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Target     : FRDM-MCXN236
 */

#include "fsl_debug_console.h"
#include "telemetry_handler.h"

void TelemetryHandler_Init(void)
{
    /* Nothing to initialize -- console is already brought up by
     * BOARD_InitHardware() in main(). */
}

TelemetryHandlerStatus_t TelemetryHandler_Process(uint32_t canId,
                                                   uint8_t cmdType,
                                                   const uint8_t *payload,
                                                   uint16_t payloadLen)
{
    uint16_t i;

    PRINTF("  [TelemetryHandler] CAN ID=0x%03X CmdType=0x%02X Payload=",
           (unsigned)canId, cmdType);
    for (i = 0u; i < payloadLen; i++)
    {
        PRINTF("%02X", payload[i]);
    }
    PRINTF("\r\n");

    return TELEMETRY_HANDLER_OK;
}
