/**
 * @file    can_fd_rx.c
 * @brief   Implementation of the CAN FD Receive Module.
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Phase      : CAN FD Migration (was uart_rx.c)
 */

#include <string.h>
#include "can_fd_rx.h"
#include "can_fd_hal.h"

typedef struct
{
    CanFdFrame_t slots[CAN_FD_RX_RING_DEPTH];
    uint16_t head;
    uint16_t count;
    uint32_t overflowCount;
    uint32_t framesReceivedCount;
} CanFdRxCtrl_t;

static CanFdRxCtrl_t s_rx;

void CanFdRx_Init(void)
{
    memset(&s_rx, 0, sizeof(s_rx));
    CanFdHal_Init();
    CanFdHal_EnableRxInterrupt();
}

void CanFdRx_Reset(void)
{
    uint32_t savedOverflow = s_rx.overflowCount;
    uint32_t savedTotal = s_rx.framesReceivedCount;
    memset(&s_rx, 0, sizeof(s_rx));
    s_rx.overflowCount = savedOverflow;
    s_rx.framesReceivedCount = savedTotal;
}

bool CanFdRx_FrameReceivedISR(const CanFdFrame_t *frame)
{
    uint16_t tailIndex;

    if (frame == NULL)
    {
        return false;
    }

    if (s_rx.count >= CAN_FD_RX_RING_DEPTH)
    {
        s_rx.overflowCount++;
        return false;
    }

    tailIndex = (uint16_t)((s_rx.head + s_rx.count) % CAN_FD_RX_RING_DEPTH);
    s_rx.slots[tailIndex] = *frame;
    s_rx.count++;
    s_rx.framesReceivedCount++;

    return true;
}

bool CanFdRx_IsFrameAvailable(void)
{
    return (s_rx.count > 0u);
}

bool CanFdRx_GetFrame(CanFdFrame_t *outFrame)
{
    if ((outFrame == NULL) || (s_rx.count == 0u))
    {
        return false;
    }

    *outFrame = s_rx.slots[s_rx.head];
    s_rx.head = (uint16_t)((s_rx.head + 1u) % CAN_FD_RX_RING_DEPTH);
    s_rx.count--;

    return true;
}

uint32_t CanFdRx_GetOverflowCount(void)
{
    return s_rx.overflowCount;
}

uint32_t CanFdRx_GetFramesReceivedCount(void)
{
    return s_rx.framesReceivedCount;
}
