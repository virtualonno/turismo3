# Pad negotiation and feedback

Controller input spans three distinct hardware paths on the Emotion Engine: PlayStation 2
controller ports polled through `libpad` DMA buffers, USB steering wheels polled through
[wheel_update.cpp](../../src/core/system/wheel_update.cpp), and multi-console i.LINK
(IEEE 1394) networking through `pdi1394` ([pdi1394.cpp](../../src/core/system/pdi1394.cpp)).
Pad mode selection, pressure interrogation and actuator updates run as separate asynchronous state
machines rather than a single blocking handshake.

## DMA buffer and port-slot addressing

`padDmaBuffers` ([pad_poll.cpp](../../src/core/system/pad_poll.cpp)) reserves eight rows
of 16 quadwords each (`8 × 256 = 2,048` bytes total), matching Sony's 256-byte aligned DMA area
per controller slot across two physical ports with four multitap slots each. The worker indexes
slots linearly from 0 through 7 and converts to Sony's `(port, slot)` pair via `(index >> 2)` and
`(index & 3)`:

- Linear index 4 maps to port 1, slot 0 (`(4 >> 2, 4 & 3) = (1, 0)`).
- Linear index 7 maps to port 1, slot 3 (`(7 >> 2, 7 & 3) = (1, 3)`).

## Mode, pressure and actuator negotiation

```mermaid
flowchart TD
  A["PadWorkerSlot::requestMode: port index shifted by 2, slot index AND 3"] --> B["scePadInfoMode: prefer nonzero extended mode"]
  B -->|available 7 and not current| C["scePadSetMainMode with lock 3"]
  C -->|result 1| D["modeStep waiting and pressureStep query"]
  E["PadWorkerSlot::stepMotors: request"] --> F["scePadInfoAct: motor count"]
  F -->|zero| G["padStepDone"]
  F -->|nonzero| H["scePadSetActAlign: six entries"]
  H -->|accepted, subsequent waiting step| I["PadWorkerSlot::updateActuators"]
  I -->|record differs| J["scePadSetActDirect then save sentActuators"]
```

Each slot advances two independent step machines:

1. **Main mode and analog pressure (`requestMode()`, `awaitRequest()`, `queryPressure()`):**
   queries the controller's extended mode list via `scePadInfoMode`. When DualShock 2 mode 7 is
   available and not already active, the slot requests `scePadSetMainMode` with lock parameter 3,
   waits for completion, and separately queries button-pressure capability before enabling pressure
   reads.
2. **Motor alignment and rumble output (`stepMotors()`, `updateActuators()`):** queries the motor
   count via `scePadInfoAct`. Zero motors transition directly to `padStepDone`. Nonzero motors
   send a six-byte alignment map via `scePadSetActAlign`:
   - Two motors: `00 01 ff ff ff ff`.
   - One motor: `00 ff ff ff ff ff`.

Waiting for a pending `libpad` request never issues an actuator transfer. Once aligned,
`PadWorkerSlot::updateActuators()` builds the six-byte actuator command and calls
`scePadSetActDirect` only when the output differs from `sentActuators`.

## Actuator remapping, USB wheels, and link identifiers

### Single-motor actuator remapping

For controller report IDs `0x41`, `0x53`, `0x73` and `0x79`, a one-motor controller remaps the
requested `(small, large)` pair inside `PadWorkerSlot::updateActuators()`: when `small == 0`,
output byte 0 becomes `large > 96` (0 or 1), while output byte 1 is unconditionally set to `0x40`
(64). A nonzero `small` request passes through unchanged:

- Request `(0, 96)` on report `0x79` produces actuator bytes `00 40`.
- Request `(0, 97)` on report `0x79` produces actuator bytes `01 40`.
- Request `(1, 0)` on report `0x79` produces actuator bytes `01 40`.

See [one-motor pad threshold](../findings.md#a-one-motor-pad-treats-96-and-97-differently). On the
race side, Europe explicitly submits resting force levels `(0, 0, 128)` during AI control or pit
stops ([control_tuning.cpp](../../src/core/race/control_tuning.cpp)), whereas Japan and North America omit
those calls while the pad reader clears its local request state between polls.

### USB wheels and i.LINK (`pdi1394`) identifiers

USB steering wheels map 10 buttons in Japan and 12 in North America and Europe with distinct button
indices ([wheel_update.cpp](../../src/core/system/wheel_update.cpp)).

For multi-console link battles, `initializeLinkLayer()`
([port_startup.cpp](../../src/core/system/port_startup.cpp)) passes regional identifier `0x10001`
(Japan), `0x20002` (North America) or `0x20003` (Europe) to `pdi1394::pdi1394()`
([pdi1394.cpp](../../src/core/system/pdi1394.cpp)). Because the constructor shifts an
already shifted value by 0, 8, 16 and 24 bits, the four transmitted bytes are `01 00 00 00`,
`02 00 00 00` and `03 00 00 00` — discarding the upper version byte `0x01` or `0x02` before
`sendId()` transmits them. `checkIds()` compares all four bytes only for packets tagged 64 (see
[link ID truncation](../findings/regional-revisions.md#a-link-identifier-loses-the-upper-version-byte-before-transmission)).

Proof: `src/core/system/pad_poll.cpp`, `padDmaBuffers`, `PadWorkerSlot::requestMode()`, `PadWorkerSlot::awaitRequest()`, `PadWorkerSlot::queryPressure()`, `PadWorkerSlot::stepMotors()`, `PadWorkerSlot::updateActuators()`; `src/core/system/wheel_update.cpp`; `src/core/system/port_startup.cpp`, `initializeLinkLayer()`; `include/core/system/link_protocol.h`, `pdi1394::id`; `src/core/system/pdi1394.cpp`, `pdi1394::pdi1394()`, `sendId()`, `checkIds()`.
