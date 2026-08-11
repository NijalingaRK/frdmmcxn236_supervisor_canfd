/**
 * @file    cmd_dispatcher_config.h
 * @brief   Editable configuration for the Command Dispatcher: the
 *          CmdType -> {TC, TM} classification table and reserved
 *          ACK-2/NACK-2 CAN IDs.
 *
 * @warning PLACEHOLDER CONTENT - same status as the UART version; the
 *          table shape is UNCHANGED by the CAN FD migration, only the
 *          reserved response IDs moved from CmdType space to CAN ID
 *          space (see CVC_ACK1_CAN_ID/CVC_NACK1_CAN_ID for the stage-1
 *          equivalents).
 *
 * Project    : Supervisor MCU - Satellite Bus CAN FD Link
 * Phase      : CAN FD Migration (was cmd_dispatcher_config.h)
 */

#ifndef CMD_DISPATCHER_CONFIG_H
#define CMD_DISPATCHER_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>

/**
 * @brief One CmdType -> PacketKind mapping entry. UNCHANGED shape from
 *        the UART version.
 */
typedef struct
{
    uint8_t cmdType;
    uint8_t kind;   /* 0 = TC (Telecommand), 1 = TM (Telemetry) */
} CmdDispatcherTypeEntry_t;

/**
 * PLACEHOLDER TC/TM classification table. Every entry here is expected
 * to also appear in cmd_validation_controller_config.h's
 * CVC_ALLOWED_COMMANDS whitelist (only whitelisted CmdTypes ever reach
 * the dispatcher in the normal pipeline).
 */
static const CmdDispatcherTypeEntry_t CMD_DISPATCHER_TYPE_TABLE[] =
{
    { 0x01u, 0u },  /* Placeholder: Telecommand  */
    { 0x02u, 0u },  /* Placeholder: Telecommand  */
    { 0x03u, 1u },  /* Placeholder: Telemetry    */
    { 0x04u, 1u },  /* Placeholder: Telemetry    */
};

#define CMD_DISPATCHER_TYPE_TABLE_COUNT \
    (sizeof(CMD_DISPATCHER_TYPE_TABLE) / sizeof(CMD_DISPATCHER_TYPE_TABLE[0]))

/**
 * Reserved CAN IDs used ONLY for dispatcher-generated ACK-2/NACK-2
 * response frames. Deliberately distinct from the CVC's ACK-1/NACK-1 IDs
 * (0x7F0/0x7F1) so a response's origin is unambiguous on the bus.
 */
#define CMD_DISPATCHER_ACK2_CAN_ID   (0x7E0u)
#define CMD_DISPATCHER_NACK2_CAN_ID  (0x7E1u)

#ifdef __cplusplus
}
#endif

#endif /* CMD_DISPATCHER_CONFIG_H */
