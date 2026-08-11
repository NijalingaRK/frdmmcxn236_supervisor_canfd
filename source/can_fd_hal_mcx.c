/**
 * @file    can_fd_hal_mcx.c
 * @brief   Target implementation of can_fd_hal.h for the FRDM-MCXN236
 *          board, driving the real on-chip FlexCAN peripheral in CAN FD
 *          mode.
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Target     : FRDM-MCXN236 (single board, FlexCAN internal loopback)
 */

#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "fsl_flexcan.h"
#include "fsl_debug_console.h"
#include "board.h"
#include "can_fd_hal.h"
#include "can_fd_rx.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/
#ifndef EXAMPLE_CAN
#define EXAMPLE_CAN               CAN0
#endif
#ifndef EXAMPLE_CAN_CLK_FREQ
#define EXAMPLE_CAN_CLK_FREQ      CLOCK_GetFreq(kCLOCK_BusClk)
#endif
#ifndef EXAMPLE_FLEXCAN_IRQn
#define EXAMPLE_FLEXCAN_IRQn      CAN0_IRQn
#endif
#ifndef EXAMPLE_FLEXCAN_IRQHandler
#define EXAMPLE_FLEXCAN_IRQHandler CAN0_IRQHandler
#endif

#define APP_RX_MESSAGE_BUFFER_NUM (1U)
#define APP_TX_MESSAGE_BUFFER_NUM (0U)
#define APP_BYTES_IN_MB           kFLEXCAN_64BperMB

/*******************************************************************************
 * Variables
 ******************************************************************************/
static volatile bool s_rxMbFull = false;
static flexcan_fd_frame_t s_rxHwFrame;

/*******************************************************************************
 * Helper Functions
 ******************************************************************************/

/* Convert one hardware flexcan_fd_frame_t into the portable CanFdFrame_t.
 * Payload bytes are packed 4-per-word in dataWord[]. */
static void ConvertHwFrameToPortable(const flexcan_fd_frame_t *hw, CanFdFrame_t *out)
{
    const uint8_t *bytes = (const uint8_t *)hw->dataWord;
    uint16_t len;

    memset(out, 0, sizeof(*out));
    out->canId = hw->id >> CAN_ID_STD_SHIFT;
    out->dlc = (uint8_t)hw->length;

    len = CanFd_DecodeDlc(out->dlc);
    if (len > CAN_FD_MAX_DATA_LEN)
    {
        len = CAN_FD_MAX_DATA_LEN;
    }
    out->dataLen = len;
    memcpy(out->data, bytes, len);
    out->brs = (hw->brs != 0U);
    out->esi = (hw->esi != 0U);
}

/*******************************************************************************
 * Interrupt Handler
 ******************************************************************************/

void EXAMPLE_FLEXCAN_IRQHandler(void)
{
    if (0U != FLEXCAN_GetMbStatusFlags(EXAMPLE_CAN, (uint64_t)1U << APP_RX_MESSAGE_BUFFER_NUM))
    {
        FLEXCAN_ClearMbStatusFlags(EXAMPLE_CAN, (uint64_t)1U << APP_RX_MESSAGE_BUFFER_NUM);
        (void)FLEXCAN_ReadFDRxMb(EXAMPLE_CAN, APP_RX_MESSAGE_BUFFER_NUM, &s_rxHwFrame);
        s_rxMbFull = true;

        /* Re-arm the RX mailbox immediately */
        {
            flexcan_rx_mb_config_t mbConfig;
            mbConfig.format = kFLEXCAN_FrameFormatStandard;
            mbConfig.type   = kFLEXCAN_FrameTypeData;
            mbConfig.id     = FLEXCAN_ID_STD(0x0U);
            FLEXCAN_SetFDRxMbConfig(EXAMPLE_CAN, APP_RX_MESSAGE_BUFFER_NUM, &mbConfig, true);
        }
    }
    SDK_ISR_EXIT_BARRIER;
}

/*******************************************************************************
 * Non-HAL Driver Interface Functions
 ******************************************************************************/

/**
 * @brief Resets any pending staged RX frame flag in the driver.
 */
void CanFdHalMcx_ClearStaging(void)
{
    s_rxMbFull = false;
}

/**
 * @brief Drains the ISR's single-frame staging area into the CanFdRx ring buffer.
 */
void CanFdHalMcx_Poll(void)
{
    if (s_rxMbFull)
    {
        CanFdFrame_t portable;
        ConvertHwFrameToPortable(&s_rxHwFrame, &portable);
        s_rxMbFull = false;
        (void)CanFdRx_FrameReceivedISR(&portable);
    }
}

/*******************************************************************************
 * Public HAL Functions (can_fd_hal.h API)
 ******************************************************************************/

void CanFdHal_Init(void)
{
    flexcan_config_t flexcanConfig;
    flexcan_rx_mb_config_t mbConfig;

    FLEXCAN_GetDefaultConfig(&flexcanConfig);
    flexcanConfig.enableLoopBack = true;

    FLEXCAN_FDInit(EXAMPLE_CAN, &flexcanConfig, EXAMPLE_CAN_CLK_FREQ, APP_BYTES_IN_MB, true);

    FLEXCAN_SetRxMbGlobalMask(EXAMPLE_CAN, 0x0U);

    mbConfig.format = kFLEXCAN_FrameFormatStandard;
    mbConfig.type   = kFLEXCAN_FrameTypeData;
    mbConfig.id     = FLEXCAN_ID_STD(0x0U);
    FLEXCAN_SetFDRxMbConfig(EXAMPLE_CAN, APP_RX_MESSAGE_BUFFER_NUM, &mbConfig, true);
    FLEXCAN_SetFDTxMbConfig(EXAMPLE_CAN, APP_TX_MESSAGE_BUFFER_NUM, true);
}

void CanFdHal_EnableRxInterrupt(void)
{
    FLEXCAN_EnableMbInterrupts(EXAMPLE_CAN, (uint64_t)1U << APP_RX_MESSAGE_BUFFER_NUM);
    (void)EnableIRQ(EXAMPLE_FLEXCAN_IRQn);
}

void CanFdHal_DisableRxInterrupt(void)
{
    FLEXCAN_DisableMbInterrupts(EXAMPLE_CAN, (uint64_t)1U << APP_RX_MESSAGE_BUFFER_NUM);
    (void)DisableIRQ(EXAMPLE_FLEXCAN_IRQn);
}

CanFdBusState_t CanFdHal_GetBusState(void)
{
    uint32_t faultState = (EXAMPLE_CAN->ESR1 & CAN_ESR1_FLTCONF_MASK) >> CAN_ESR1_FLTCONF_SHIFT;
    if (faultState >= 2U)
    {
        return CAN_FD_BUS_OFF;
    }
    else if (faultState == 1U)
    {
        return CAN_FD_BUS_ERROR_PASSIVE;
    }
    return CAN_FD_BUS_ERROR_ACTIVE;
}
