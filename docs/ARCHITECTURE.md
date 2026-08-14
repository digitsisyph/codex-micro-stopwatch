# Architecture

## Decision

Use two BLE services on one ESP32-S3 connection:

1. **Codex Micro-compatible HID over GATT** for native ChatGPT Desktop
   detection, Agent status, button mappings, and voice actions.
2. **Private quota GATT service** for a local Mac companion to write a compact
   rate-limit snapshot.

This split is necessary because the observed Codex Micro protocol has no
account quota or reset method.

```mermaid
flowchart TD
    Buttons["C152 buttons\nACT10 + ACT09"] --> HID["Vendor HID report 6"]
    HID <--> Desktop["ChatGPT Desktop"]
    Desktop --> Threads["Agent status colors"]
    Threads --> Display["466 x 466 dashboard"]

    AppServer["Codex App Server"] -->|"account/rateLimits/read"| Companion["Mac companion"]
    Companion -->|"quota snapshot JSON"| GATT["Private write characteristic"]
    GATT --> Display
```

## Trust boundary

- ChatGPT Desktop owns all first-party device actions and microphone behavior.
- The companion owns Codex App Server startup, local authentication inheritance,
  polling, reset-time conversion, and CoreBluetooth writes.
- Firmware owns rendering, button events, BLE reconnection, and transient quota
  state.
- Firmware stores no OpenAI token and makes no OpenAI network request.

## Voice boundary

The default build uses the Mac microphone. The optional
`usb-mic` build exposes the StopWatch ES8311/MEMS capture path
as a standard USB Audio Class mono input. That path is independent of Codex
Micro compatibility: Bluetooth still carries control events, USB carries only
microphone PCM, and no speaker interface is present.

The left button uses Mic key `ACT10`. The tested ChatGPT Desktop layout exposed
only one Mic-key assignment, so the right button uses configurable Command Key 4
(`ACT09`) and is assigned to Toggle voice chat on the host.

## Health model

Connection and quota freshness are deliberately independent:

- `OFFLINE`: no BLE GATT connection;
- `BLE ONLY`: at least one BLE connection, but no recent complete host HID RPC;
- `CODEX LIVE`: a supported host RPC with a valid parameter shape was handled
  during the current connection epoch within the last five minutes;
- `SYNC STALE`: no accepted quota write arrived within three minutes. This can
  appear at the same time as `CODEX LIVE`.

Only a supported, successfully handled HID RPC with a valid parameter shape
proves Codex host activity. Unknown methods, malformed parameters, outgoing
keys, raw fragments, the quota companion, and a generic BLE connection do not
promote the link to `CODEX LIVE`.

## Power lifecycle

Both firmware images have four display/power states:

1. active;
2. dimmed;
3. desk sleep, with display brightness set to zero while the CO5300 and shared
   AMOLED/audio/motor L3B rail remain powered alongside the ESP32 and BLE;
4. Travel Mode, using M5PM1 shutdown so BLE and Agent alerts stop completely.

The pinned M5GFX framebuffer wrapper did not forward physical AMOLED sleep or
repeat initialization. `scripts/patch_m5gfx_amoled_sleep.py` still applies a
narrow, checked build-time patch so recovery experiments can replay the panel
initialization sequence, but normal desk sleep does not enter that path.

USB input voltage selects Dock Mode: battery policy dims/sleeps after 2/5
minutes, while Dock Mode uses 10/30 minutes. Both images keep L3B powered and
use brightness-only desk sleep. Physical C152 testing showed that cutting and
restoring the rail could leave the display black even though BLE, touch, and
buttons were awake. A short red-power-button click toggles desk sleep; a fast
double-click runs the clean Travel shutdown path. The firmware disables
PM1's immediate double-click cut so it can release HID controls and show the
offline warning first. A six-second center-dial hold provides a slower fallback.
The red button's hardware long-hold download path remains available for
recovery. This release relies on the PM1 power button or VIN
insertion for cold wake; no IMU or scheduled RTC wake is configured.

## Failure modes

- ChatGPT update rejects the emulated identity or changes RPC behavior.
- macOS caches an old HID descriptor; forget/re-pair is required.
- HID plus custom 128-bit service exceeds an advertising payload assumption.
- CoreBluetooth cannot reliably rediscover the private service while HOGP is
  connected.
- Companion stops updating; the UI marks data stale after three minutes.
- Reset countdown reaches zero before a refreshed snapshot arrives.
- Brightness-only desk sleep uses more standby power than cutting L3B, but
  avoids the observed black-display wake failure.
- A future M5GFX source change no longer matches the checked AMOLED patch; the
  build fails instead of silently dropping the recovery support.
