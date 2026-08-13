# frdmmcxn236_supervisor_canfd

Bare-metal firmware for a **Supervisor MCU CAN FD command link**, built and tested on the NXP **FRDM-MCXN236** (Cortex-M33) board using MCUXpresso IDE / NXP MCUXpresso SDK.

This is a hardware validation harness for the receive → validate → queue → parse → dispatch pipeline that a Supervisor MCU uses to accept Telecommand (TC) / Telemetry (TM) packets over a CAN FD satellite bus, acknowledge them at two checkpoints, and forward them to a subsystem or telemetry handler. It is a CAN FD migration of an earlier UART-based version of the same pipeline.

## Pipeline overview

```
FlexCAN RX ISR
      │
      ▼
CAN FD Receive (ring buffer)  ──────────────►  Command Validation Controller (CVC)
                                                 │  CAN ID → DLC → CmdType checks
                                                 ▼
                                     ACK-1 "Frame Received" / NACK-1 "Invalid Frame Discarded"
                                                 │ (on OK)
                                                 ▼
                                            Frame Queue (FIFO, depth 8)
                                                 │
                                                 ▼
                                           Packet Parser
                                                 │
                                                 ▼
                                          Command Dispatcher
                                        ┌────────┴────────┐
                                        ▼                 ▼
                               Subsystem HAL (TC)   Telemetry Handler (TM)
                                        │                 │
                                        └────────┬────────┘
                                                  ▼
                                   ACK-2 "Processing Complete" / NACK-2 "Processing Failed"
```

Each stage is a small, independently testable module with a clean C API and a single responsibility:

| Module | Responsibility |
|---|---|
| `can_fd_hal_mcx.c` / `can_fd_hal.h` | FlexCAN FD peripheral driver (internal loopback on this board) — decoded frames handed up via an ISR-safe ring buffer |
| `can_fd_rx.c` / `.h` | Buffers complete CAN FD frames (8-deep ring buffer), independent of validation/routing logic |
| `cmd_validation_controller.c` / `.h` | Validates CAN ID (allow-list), DLC, and Command Type; produces `CVC_OK` or a rejection verdict |
| `ack_nack_builder.c` / `.h` | Builds ACK-1/NACK-1 (validation stage) and ACK-2/NACK-2 (dispatch stage) response frames |
| `can_fd_tx_hal_mcx.c` / `can_fd_tx_hal.h` | Transmits response frames back onto the bus |
| `frame_queue.c` / `.h` | Fixed-depth (8), statically allocated FIFO decoupling validation from parsing/dispatch |
| `packet_parser.c` / `.h` | Extracts a clean `Packet_t` (CmdType + payload + CAN ID) from a queued frame |
| `cmd_dispatcher.c` / `.h` | Classifies TC vs TM, forwards to the subsystem/telemetry handler, sends ACK-2/NACK-2 |
| `subsystem_hal_mcx.c` / `subsystem_hal.h` | Stand-in interface for forwarding a TC to its target subsystem |
| `telemetry_handler_mcx.c` / `telemetry_handler.h` | Stand-in interface for handling a TM packet |

Each module's `_config.h` (e.g. `cmd_validation_controller_config.h`, `cmd_dispatcher_config.h`) holds the editable, project-specific tables — CAN ID allow-list, expected data lengths, Command Type whitelist, and reserved response IDs. These currently hold **placeholder values** pending the final Satellite Bus ICD.

## What `main.c` does

On boot, `main()` initializes every pipeline stage and then runs four scripted scenarios over FlexCAN's internal loopback, printing each stage's result over the debug UART:

- **Scenario A** — valid TC, subsystem processing succeeds → ACK-1, ACK-2
- **Scenario B** — valid TM, telemetry handler succeeds → ACK-1, ACK-2
- **Scenario C** — CAN ID not in the allow-list → NACK-1, frame discarded
- **Scenario D** — DLC mismatch for a known CAN ID → NACK-1, frame discarded

This exercises the full RX → validate → ACK/NACK → queue → parse → dispatch → ACK/NACK round trip on real FlexCAN FD hardware without needing a second board or external bus.

## Hardware

- **Board:** NXP FRDM-MCXN236 (Cortex-M33)
- **Peripheral:** on-chip FlexCAN, configured for CAN FD **internal loopback** (single-board bring-up; no external transceiver/second node required)
- **Console:** debug UART, printed via `PRINTF`

## Toolchain

- NXP MCUXpresso IDE + MCUXpresso SDK (NXP driver sources for FlexCAN, clocks, ports, GPIO, LPUART, etc. are vendored under `drivers/`, `CMSIS/`, `utilities/`, `component/`, `startup/`, `board/`)
- LinkServer for flash/debug (`.launch` files included for MCUXpresso IDE)

## Building & running

1. Import the project into **MCUXpresso IDE** (`File → Import → Existing Projects into Workspace`).
2. Build the `frdmmcxn236_supervisor_canfd` target (Debug configuration).
3. Flash and debug onto an FRDM-MCXN236 board via the included LinkServer debug launch configuration.
4. Open a serial terminal on the board's debug COM port (115200 8N1) to view the scenario output.

## Status

Command Type and CAN ID tables in the `_config.h` files are **placeholders** — they are structured to match the final Satellite Bus ICD but do not yet contain its real values. `subsystem_hal_mcx.c` and `telemetry_handler_mcx.c` are stand-in target implementations, not connected to real subsystem hardware or persistent telemetry storage.
