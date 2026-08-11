/**
 * @file    cmd_validation_controller.c
 * @brief   Implementation of the Command Validation Controller (CVC).
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Phase      : CAN FD Migration (was cmd_validator.c)
 */

#include <string.h>
#include "cmd_validation_controller.h"
#include "cmd_validation_controller_config.h"

/**
 * @brief Look up a CAN ID's expected data length in the allow-list.
 *
 * @return true if canId was found (outExpectedLen populated), false if
 *         canId is not in the allow-list.
 */
static bool Cvc_LookupIdEntry(uint32_t canId, uint16_t *outExpectedLen)
{
    size_t i;
    for (i = 0u; i < CVC_ALLOWED_IDS_COUNT; i++)
    {
        if (CVC_ALLOWED_IDS[i].canId == canId)
        {
            *outExpectedLen = CVC_ALLOWED_IDS[i].expectedDataLen;
            return true;
        }
    }
    return false;
}

/**
 * @brief Check whether a Command Type byte is in the whitelist.
 */
static bool Cvc_IsCommandWhitelisted(uint8_t cmdType)
{
    size_t i;
    for (i = 0u; i < CVC_ALLOWED_COMMANDS_COUNT; i++)
    {
        if (CVC_ALLOWED_COMMANDS[i] == cmdType)
        {
            return true;
        }
    }
    return false;
}

void Cvc_Init(void)
{
    /* Stateless today; placeholder for future counters/statistics. */
}

bool Cvc_ProcessFrame(const CanFdFrame_t *frame, ValidatedCommand_t *outCmd)
{
    uint16_t expectedLen;

    if (outCmd == NULL)
    {
        return false;
    }
    memset(outCmd, 0, sizeof(*outCmd));

    if (frame == NULL)
    {
        outCmd->result = CVC_MALFORMED_FRAME;
        return false;
    }

    outCmd->canId = frame->canId;

    /* Defensive: a frame with no data bytes carries no Command Type and
     * cannot be classified at all - this should not occur for frames
     * sourced from CanFdRx_GetFrame(), same defensive-layering rationale
     * as the UART version's malformed-frame check. */
    if (frame->dataLen == 0u)
    {
        outCmd->result = CVC_MALFORMED_FRAME;
        return false;
    }

    /* Check 1: CAN ID valid? */
    if (!Cvc_LookupIdEntry(frame->canId, &expectedLen))
    {
        outCmd->result = CVC_INVALID_CAN_ID;
        return true;
    }

    /* Check 2: DLC valid? (decoded data length matches this ID's
     * expected length) */
    if (frame->dataLen != expectedLen)
    {
        outCmd->result = CVC_INVALID_DLC;
        return true;
    }

    outCmd->cmdType    = frame->data[0];
    outCmd->payloadLen = (uint16_t)(frame->dataLen - 1u);
    outCmd->payload    = (frame->dataLen > 1u) ? &frame->data[1] : NULL;

    /* Check 3: Command Type valid? */
    if (!Cvc_IsCommandWhitelisted(outCmd->cmdType))
    {
        outCmd->result = CVC_UNKNOWN_COMMAND;
        return true;
    }

    outCmd->result = CVC_OK;
    return true;
}
