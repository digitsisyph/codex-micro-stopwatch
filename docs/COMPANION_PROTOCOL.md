# Mac companion to StopWatch protocol

This is a project-owned protocol. It is not part of Codex Micro.

## GATT

| Item | UUID |
| --- | --- |
| Service | `7f0d4e66-2ac2-4a71-bfbe-4ef61a0e5c01` |
| Quota write characteristic (C02) | `7f0d4e66-2ac2-4a71-bfbe-4ef61a0e5c02` |
| Capabilities characteristic (C03) | `7f0d4e66-2ac2-4a71-bfbe-4ef61a0e5c03` |
| Command characteristic (C04) | `7f0d4e66-2ac2-4a71-bfbe-4ef61a0e5c04` |

The v2 firmware advertises with a stable random-static BLE identity derived on
the device. This prevents macOS from reusing a v1 attribute cache that contains
only C02. After upgrading from v1, remove the stale `Codex Micro` entry and pair
the newly advertised one; no hardware address is stored in this repository.

C02 accepts Write and Write Without Response over an encrypted, bonded BLE
link. The first companion write therefore uses the same BLE bond as HID.
Payloads are UTF-8 JSON and must be no larger than 512 bytes.

C03 is read-only over the encrypted link and advertises protocol versions:

```json
{"protocol_versions":[1,2],"firmware":"0.2.0-stopwatch-port"}
```

A Mac that finds no C03 (or only `1` in `protocol_versions`) must keep sending
v1 snapshots; the firmware then renders the legacy dashboard unchanged.

C04 is the watch-to-Mac command channel. The watch is the GATT server, so per
BLE convention server-to-client data uses notifications on a readable
characteristic: the Mac reads or subscribes, the firmware updates the value and
notifies. The Mac never writes this characteristic.

```json
{"action":"focus","slot":1}
{"action":"refresh"}
```

`focus` carries only the work-item slot; the slot-to-session mapping lives on
the Mac. `refresh` asks the Mac to send fresh payloads.

## Snapshot schema (v1)

```json
{
  "remaining_percent": 26,
  "reset_in_seconds": 356400
}
```

| Field | Type | Required | Notes |
| --- | --- | --- | --- |
| `remaining_percent` | number | yes | Clamped to 0 through 100 |
| `reset_in_seconds` | integer | yes | Relative countdown avoids a watch clock dependency |

## Payload schema (v2)

A v2 payload is a superset written to the same C02 characteristic:

```json
{
  "v": 2,
  "provider_id": "codex",
  "windows": [
    {"id": "5h", "remaining_percent": 72, "reset_in_seconds": 900}
  ],
  "work_items": [
    {"slot": 0, "name": "review", "source": "codex", "state": "running", "latest": true}
  ],
  "active_count": 4,
  "synced_at": 1787616000,
  "settings": {"theme": "data", "wake": "raise", "hour_format": "system"}
}
```

| Field | Type | Required | Notes |
| --- | --- | --- | --- |
| `v` | integer | yes | Must be `2`; anything else takes the v1 path |
| `provider_id` | string | yes | Stable provider id; the watch keeps up to 5 providers |
| `windows` | array | no | At most 3; extra or invalid entries are skipped |
| `work_items` | array | no | At most 3; replaces the full slot set when present |
| `active_count` | integer | no | Full count of `running` + `needs_input` sessions; independent of the 3 display slots |
| `synced_at` | integer | no | Mac wall clock; informational only |
| `settings` | object | no | `theme`: `data`/`pet`; `wake`: `raise`/`tap`; `hour_format`: `system`/`h12`/`h24` |

`work_items[].name` is at most 12 printable ASCII characters (the firmware
truncates defensively). `state` is one of `running`, `needs_input`,
`complete`, `failed`. The newest item may carry `latest: true`; older firmware
ignores it. `active_count` lets Home show every active Codex session even when
only three rows fit on the watch. Unknown top-level fields are ignored. `focus` commands
are honored only for `source: "codex"` items.

## Companion behavior

1. Start or attach to a local Codex App Server using the user's existing local
   ChatGPT/Codex login context.
2. Call `account/rateLimits/read` at startup and after a rate-limit update.
3. Choose the primary Codex bucket explicitly; do not silently substitute a
   Spark or secondary bucket.
4. Convert the reset timestamp to `reset_in_seconds` at send time.
5. For v2, write one payload for every selected provider during the same sync;
   the watch merges provider rows and replaces the Mac-managed work-item set.
6. Require the Mac-specific CoreBluetooth UUID captured during the demo-only
   binding step, scan for that exact paired peripheral, discover this service,
   and write one complete JSON object. Never send real account quota to the
   first matching advertiser.
7. Refresh at most once per minute unless the App Server sends a change event.

In v2, horizontal swipes change pages and vertical swipes move the visible
Quota/Session selection locally. Taps only activate labeled watch controls;
the screen does not emit HID Send, Voice Chat, or configurable joystick
actions. The legacy v1 dashboard retains its original HID behavior.

## Optional maintenance request

Only the USB-microphone image accepts this write-with-response request:

```json
{"op":"enter_bootloader","version":1,"confirm":true}
```

The firmware accepts it only while USB power is present and only from the same
BLE peer that completed a valid Codex HID RPC in the current connection epoch.
It checks USB power again after a short delay before restarting into the
ESP32-S3 serial bootloader. The default wireless image ignores this operation.

An ATT acknowledgement proves delivery, not a restart. The companion reports
success only after the BLE link disconnects; the flashing workflow must still
discover and verify the newly enumerated `/dev/cu.*` port.

Do not send account identifiers, access tokens, prompts, task text, or other
private content to the watch.
