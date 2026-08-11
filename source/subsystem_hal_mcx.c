/**
 * @file    subsystem_hal_mcx.c
 * @brief   Stand-in target implementation of subsystem_hal.h for the
 *          FRDM-MCXN236 board, used to validate the Supervisor MCU
 *          pipeline in hardware BEFORE the real subsystem link/target
 *          MCU is available. Replaces subsystem_hal_mock.c.
 *
 * @details There is no real downstream subsystem wired up yet, so this
 *          implementation gives a visible, physical proof that a TC
 *          reached this layer: it toggles the board's green LED once per
 *          call and prints the command details over the debug console
 *          (LPUART4 / VCOM, already confirmed working). Replace the body
 *          of SubsystemHal_ProcessCommand() with a real bus transaction
 *          (SPI/I2C/UART/etc.) once the actual subsystem hardware
 *          arrives -- the interface itself does not need to change.
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Target     : FRDM-MCXN236 (hardware-in-the-loop stand-in)
 */

#include "fsl_debug_console.h"
#include "board.h"
#include "subsystem_hal.h"

void SubsystemHal_Init(void)
{
    LED_GREEN_INIT(LOGIC_LED_OFF);
}

SubsystemStatus_t SubsystemHal_ProcessCommand(uint8_t cmdType,
                                               const uint8_t *payload,
                                               uint16_t payloadLen)
{
    uint16_t i;

    LED_GREEN_TOGGLE();

    PRINTF("  [SubsystemHal] TC dispatched: CmdType=0x%02X PayloadLen=%u Payload=",
           cmdType, (unsigned)payloadLen);
    for (i = 0u; i < payloadLen; i++)
    {
        PRINTF("%02X", payload[i]);
    }
    PRINTF("\r\n");

    return SUBSYSTEM_STATUS_OK;
}
