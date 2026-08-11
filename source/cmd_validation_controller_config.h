 /**
 * @file    cmd_validation_controller_config.h
 * @brief   Editable configuration for the Command Validation Controller
 *          (CVC): the CAN ID allow-list, per-ID expected data length,
 *          Command Type whitelist, and reserved ACK-1/NACK-1 CAN IDs.
 *
 * @warning PLACEHOLDER CONTENT. The Satellite Bus ICD's final CAN ID map
 *          has not been provided yet. Replace CVC_ALLOWED_IDS and
 *          CVC_ALLOWED_COMMANDS with the real ICD values once available -
 *          nothing else in the CVC needs to change.
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Phase      : CAN FD Migration (was cmd_validator_config.h)
 */

#ifndef CMD_VALIDATION_CONTROLLER_CONFIG_H
#define CMD_VALIDATION_CONTROLLER_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>

/**
 * @brief One allow-listed CAN ID and the data length it is expected to
 *        carry (used for the DLC-valid? check).
 *
 * @note In a real deployment this expected length should also be backed
 *       by the CAN FD controller's hardware acceptance filters, so
 *       frames with an unrecognized ID never reach software at all -
 *       this table is the software-side backstop / single source of
 *       truth for both filter configuration and the CVC's own check.
 */
typedef struct
{
    uint32_t canId;
    uint16_t expectedDataLen;   /* CmdType(1) + payload, in bytes */
} CvcIdEntry_t;

/**
 * PLACEHOLDER allow-list of valid incoming CAN IDs and their expected
 * data length. Any CAN ID not present here is rejected with
 * CVC_INVALID_CAN_ID. Edit freely - list order doesn't matter.
 */
static const CvcIdEntry_t CVC_ALLOWED_IDS[] =
{
    { 0x100u, 5u },  /* Placeholder: e.g. Telemetry Request   (CmdType+4B) */
    { 0x101u, 1u },  /* Placeholder: e.g. Heartbeat / Ping    (CmdType only) */
	{ 0x102u, 12u }, /* Placeholder: e.g. Configuration Write (CmdType+8B, padded to 12B CAN FD DLC) */  /* Placeholder: e.g. Configuration Write (CmdType+8B) */
    { 0x103u, 2u },  /* Placeholder: e.g. Mode Change Request (CmdType+1B) */
};

#define CVC_ALLOWED_IDS_COUNT \
    (sizeof(CVC_ALLOWED_IDS) / sizeof(CVC_ALLOWED_IDS[0]))

/**
 * PLACEHOLDER whitelist of valid Command Type values (payload byte 0).
 * Direct analog of the old CMD_VALIDATOR_ALLOWED_COMMANDS.
 */
static const uint8_t CVC_ALLOWED_COMMANDS[] =
{
    0x01u,
    0x02u,
    0x03u,
    0x04u,
};

#define CVC_ALLOWED_COMMANDS_COUNT \
    (sizeof(CVC_ALLOWED_COMMANDS) / sizeof(CVC_ALLOWED_COMMANDS[0]))

/**
 * Reserved CAN IDs used ONLY for CVC-generated ACK-1/NACK-1 response
 * frames (never expected as incoming commands). Distinct from the
 * Dispatcher's ACK-2/NACK-2 IDs (cmd_dispatcher_config.h) so a
 * response's origin (validation stage vs. dispatch stage) is
 * unambiguous on the bus.
 */
#define CVC_ACK1_CAN_ID   (0x7F0u)
#define CVC_NACK1_CAN_ID  (0x7F1u)

#ifdef __cplusplus
}
#endif

#endif /* CMD_VALIDATION_CONTROLLER_CONFIG_H */
