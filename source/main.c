/**
 * @file    main.c
 * @brief   FRDM-MCXN236 hardware harness for the Supervisor MCU CAN FD
 *          pipeline: CAN FD Receive, Command Validation Controller (CVC),
 *          Frame Queue, Packet Parser, and Command Dispatcher.
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Target     : FRDM-MCXN236
 */

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "fsl_debug_console.h"
#include "board.h"
#include "app.h"

#include "can_fd_rx.h"
#include "cmd_validation_controller.h"
#include "ack_nack_builder.h"
#include "can_fd_tx_hal.h"
#include "frame_queue.h"
#include "packet_parser.h"
#include "cmd_dispatcher.h"
#include "cmd_dispatcher_config.h"

/* Drains ISR staging into the CanFdRx ring buffer & clears staging state */
extern void CanFdHalMcx_Poll(void);
extern void CanFdHalMcx_ClearStaging(void);

#define RX_WAIT_TIMEOUT_LOOPS (100000u)

static const char *CvcResultToString(CvcResult_t r)
{
    switch (r)
    {
        case CVC_OK:              return "OK";
        case CVC_INVALID_CAN_ID:  return "INVALID_CAN_ID";
        case CVC_INVALID_DLC:     return "INVALID_DLC";
        case CVC_UNKNOWN_COMMAND: return "UNKNOWN_COMMAND";
        case CVC_MALFORMED_FRAME: return "MALFORMED_FRAME";
        default:                  return "?";
    }
}

static const char *DispatchOutcomeToString(DispatchOutcome_t o)
{
    switch (o)
    {
        case DISPATCH_OUTCOME_TC_SUCCESS:          return "TC_SUCCESS";
        case DISPATCH_OUTCOME_TM_SUCCESS:          return "TM_SUCCESS";
        case DISPATCH_OUTCOME_TC_SUBSYSTEM_FAILED: return "TC_SUBSYSTEM_FAILED";
        case DISPATCH_OUTCOME_TM_HANDLER_FAILED:   return "TM_HANDLER_FAILED";
        case DISPATCH_OUTCOME_UNKNOWN_PACKET_KIND: return "UNKNOWN_PACKET_KIND";
        case DISPATCH_OUTCOME_NULL_PACKET:         return "NULL_PACKET";
        default:                                   return "?";
    }
}

static CanFdFrame_t BuildFrame(uint32_t canId, uint8_t cmdType, const uint8_t *payload, uint16_t payloadLen)
{
    CanFdFrame_t f;
    memset(&f, 0, sizeof(f));
    f.canId = canId;
    f.data[0] = cmdType;
    if ((payload != NULL) && (payloadLen > 0u))
    {
        memcpy(&f.data[1], payload, payloadLen);
    }
    f.dataLen = (uint16_t)(payloadLen + 1u);
    return f;
}

static bool WaitForRxFrame(void)
{
    uint32_t i;
    for (i = 0u; i < RX_WAIT_TIMEOUT_LOOPS; i++)
    {
        CanFdHalMcx_Poll();
        if (CanFdRx_IsFrameAvailable())
        {
            return true;
        }
    }
    return false;
}

static void RunScenario(const char *description, const CanFdFrame_t *frame)
{
    ValidatedCommand_t verdict;
    CanFdFrame_t resp;

    PRINTF("\r\n--- %s ---\r\n", description);
    PRINTF("  TX CAN ID=0x%03X CmdType=0x%02X DataLen=%u\r\n",
           (unsigned)frame->canId, frame->data[0], (unsigned)frame->dataLen);

    /* Reset software ring buffer and clear staging area before sending */
    CanFdRx_Reset();
    CanFdHalMcx_ClearStaging();

    (void)CanFdTxHal_SendFrame(frame);

    if (!WaitForRxFrame())
    {
        PRINTF("  RX timeout -- no frame arrived (unexpected).\r\n");
        return;
    }

    {
        CanFdFrame_t received;
        (void)CanFdRx_GetFrame(&received);

        (void)Cvc_ProcessFrame(&received, &verdict);
        PRINTF("  CVC Verdict=%s CmdType=0x%02X\r\n", CvcResultToString(verdict.result), verdict.cmdType);

        if (verdict.result != CVC_OK)
        {
            if (AckNack_BuildNack1(verdict.canId, (uint8_t)verdict.result, &resp))
            {
                (void)CanFdTxHal_SendFrame(&resp);
                PRINTF("  -> NACK-1 sent: \"Invalid Frame Discarded\", frame discarded\r\n");
            }
            CanFdRx_Reset();
            return;
        }

        if (AckNack_BuildAck1(verdict.canId, &resp))
        {
            (void)CanFdTxHal_SendFrame(&resp);
            PRINTF("  -> ACK-1 sent: \"Frame Received\"\r\n");
        }

        if (FrameQueue_Enqueue(&received) != FRAME_QUEUE_OK)
        {
            PRINTF("  Enqueue failed (unexpected for this demo).\r\n");
            CanFdRx_Reset();
            return;
        }
    }

    {
        QueuedFrame_t queued;
        Packet_t packet;

        (void)FrameQueue_Dequeue(&queued);

        if (PacketParser_Parse(&queued, &packet) != PACKET_PARSE_OK)
        {
            PRINTF("  Packet parse failed (unexpected for this demo).\r\n");
            CanFdRx_Reset();
            return;
        }

        {
            DispatchOutcome_t outcome = CmdDispatcher_Process(&packet);
            PRINTF("  Dispatch Outcome=%s\r\n", DispatchOutcomeToString(outcome));
        }
    }

    /* Clear any remaining looped-back ACK/NACK responses */
    CanFdRx_Reset();
}

int main(void)
{
    uint8_t tcPayload[4] = { 0xDE, 0xAD, 0xBE, 0xEF };
    uint8_t tmPayload[8] = { 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08 };
    uint8_t badLenPayload[3] = { 0xAA, 0xBB, 0xCC };
    CanFdFrame_t f;

    BOARD_InitHardware();

    PRINTF("\r\n=======================================================\r\n");
    PRINTF(" Supervisor MCU - CAN FD Link - Hardware Validation Demo\r\n");
    PRINTF(" (FRDM-MCXN236, FlexCAN FD internal loopback)\r\n");
    PRINTF("=======================================================\r\n");

    CanFdRx_Init();
    Cvc_Init();
    FrameQueue_Init();
    CmdDispatcher_Init();

    /* Scenario A: valid TC */
    f = BuildFrame(0x100u, 0x01u, tcPayload, sizeof(tcPayload));
    RunScenario("Scenario A: valid TC (subsystem will succeed)", &f);

    /* Scenario B: valid TM */
    f = BuildFrame(0x102u, 0x03u, tmPayload, sizeof(tmPayload));
    RunScenario("Scenario B: valid TM (handler will succeed)", &f);

    /* Scenario C: CAN ID not in allow-list */
    f = BuildFrame(0x999u, 0x01u, tcPayload, sizeof(tcPayload));
    RunScenario("Scenario C: CAN ID not in allow-list", &f);

    /* Scenario D: DLC mismatch */
    f = BuildFrame(0x101u, 0x02u, badLenPayload, sizeof(badLenPayload));
    RunScenario("Scenario D: DLC mismatch for this CAN ID", &f);

    PRINTF("\r\nDemo complete.\r\n");

    while (1)
    {
    }
}
