/**
 * @file    can_fd_tx_hal_mcx.c
 * @brief   Target implementation of can_fd_tx_hal.h for the FRDM-MCXN236
 *          board. Replaces can_fd_tx_hal_mock.c.
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Target     : FRDM-MCXN236
 */

#include <string.h>
#include "fsl_flexcan.h"
#include "can_fd_tx_hal.h"

#ifndef EXAMPLE_CAN
#define EXAMPLE_CAN CAN0
#endif

#define APP_TX_MESSAGE_BUFFER_NUM (0U)

/* Inverse of CanFd_DecodeDlc(): map a byte length (0-64) to the raw 4-bit
 * CAN FD DLC code the hardware expects. Computed here rather than trusted
 * from the caller so every producer (ack_nack_builder, test harness,
 * future real ICD code) gets a correct DLC regardless of whether it
 * bothered to set frame->dlc itself. */
static uint8_t EncodeDlcFromLen(uint16_t len)
{
    static const uint16_t lut[16] =
    {
        0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u,
        12u, 16u, 20u, 24u, 32u, 48u, 64u
    };
    uint8_t i;

    for (i = 0u; i < 16u; i++)
    {
        if (lut[i] >= len)
        {
            return i;
        }
    }
    return 15u; /* clamp to 64 bytes */
}

void CanFdTxHal_Init(void)
{
    /* FlexCAN peripheral itself is already initialized by
     * CanFdHal_Init() (can_fd_hal_mcx.c) -- both RX and TX share the same
     * controller instance. Nothing additional required here. */
}

bool CanFdTxHal_SendFrame(const CanFdFrame_t *frame)
{
    flexcan_fd_frame_t hwFrame;
    uint8_t *bytes = (uint8_t *)hwFrame.dataWord;
    uint16_t len;
    status_t status;

    if (frame == NULL)
    {
        return false;
    }

    len = frame->dataLen;
    if (len > CAN_FD_MAX_DATA_LEN)
    {
        return false;
    }

    memset(&hwFrame, 0, sizeof(hwFrame));
    hwFrame.format = (uint8_t)kFLEXCAN_FrameFormatStandard;
    hwFrame.type   = (uint8_t)kFLEXCAN_FrameTypeData;
    hwFrame.id     = FLEXCAN_ID_STD(frame->canId);
    hwFrame.length = EncodeDlcFromLen(len);
    hwFrame.brs    = 1U;
    hwFrame.edl    = 1U;
    memcpy(bytes, frame->data, len);

    status = FLEXCAN_TransferFDSendBlocking(EXAMPLE_CAN, APP_TX_MESSAGE_BUFFER_NUM, &hwFrame);
    return (status == kStatus_Success);
}
