# Architecture and Reference

## Receive Lifecycle

A single joinable worker thread (`slamtec::Receiver`) owns SDK setup, scan reads, stop, reconnect, and destruction.

- **Non-blocking TD cook**: `SlamtecCHOP::execute` submits parameter changes with `try_lock` (if the short control mutex is busy, it retries on the next cook) and consumes the latest sweep from a preallocated, lock-free, three-slot `LatestMailbox<Snapshot>`. `Snapshot` is `std::is_trivially_copyable`, so cook handoff never allocates or waits on SDK I/O.
- **Snapshot replacement**: If the worker produces a newer sweep before TouchDesigner cooks, the pending slot is replaced and `droppedSnapshots` increments.
- **Generations and cancellation**: Connection or active-state changes increment the generation revision, cancelling the previous session and retiring it before starting a new one. Output from an obsolete generation is discarded.
- **Deadlines and backoff**: First-scan deadline is **5 s**, stalled-scan deadline is **2 s**, and reconnect retries back off exponentially from **250 ms** to **4 s**.
- **OP destruction**: `~Receiver()` sets shutdown, wakes the worker, and joins it before releasing resources.

## Finite I/O Waits and Motor Policy

Application waits are bounded:

| Operation | Timeout |
| --- | --- |
| SDK queries (info, health, motor capability, scan modes, start/stop) | 500 ms |
| Scan reads / RX waits | 100 ms |
| Network connect (nonblocking socket) | 500 ms |
| Network send | 100 ms |

Cancellation is checked during setup, socket connect, and read/write loops. Native serial-driver `open`/`ioctl` and Windows cancellation completion still depend on the OS driver; physical unplug and host-shutdown tests remain necessary.

Motor control follows device capabilities reported by the SDK:

- **Device-managed (none)**: Devices such as RPLIDAR C1 that report no motor-control capability receive no legacy DTR or default motor commands.
- **Legacy DTR**: Older models (`modelMajor < 4`) without PWM/RPM support retain DTR startup/shutdown on serial ports.
- **PWM / RPM**: Advertised PWM and RPM motor control remain supported (RPM devices stop the motor on close).

## Info CHOP Channels

| Channel | Description |
| --- | --- |
| `executeCount` | Total CHOP `execute()` invocations. |
| `received Samples` | Raw node count in the latest accepted sweep (legacy channel name retained). |
| `Random` | Always `0` (legacy channel retained for compatibility). |
| `scanSequence` | Monotonic count of accepted complete sweeps. |
| `scanAgeMs` | Milliseconds since the worker accepted the latest complete sweep (`-1` when none). Measures host acceptance age, not sensor timestamp or USB latency. |
| `droppedSnapshots` | Number of unread snapshots overwritten in the mailbox before TD cooked. |
| `receiveTimeouts` | Count of finite read timeouts. |
| `receiveErrors` | Count of receive/connect errors. |
| `reconnects` | Count of reconnect attempts. |
| `capacityHits` | Sweeps that reached the `8192`-node buffer ceiling (warns of possible truncation). |
| `invalidNodes` | Nodes discarded for non-finite or out-of-range angle/distance values. |

## Info DAT Rows

| Row | Value |
| --- | --- |
| `executeCount` | Total CHOP `execute()` invocations. |
| `Lidar status` | Current status or error message (e.g. `Inactive`, `Streaming`, backoff error). |
| `Serial number` | Device serial number (hex). |
| `Firmware version` | Device firmware `major.minor`. |
| `Hardware version` | Device hardware revision. |
| `Model` | SDK model description string. |
| `Motor max/min/desired speed` | `Not queried`. |
| `Last reading` | Raw node count in the latest sweep. |
| `Available scan modes` | ` \| `-separated list of device-reported scan modes. |
| `Current scan mode` | Active scan mode name. |
| `Motor control` | `PWM`, `RPM`, `Legacy DTR`, or `Device-managed (none)`. |
| `SDK source` | `99478e5 + tracked safety patch`. |
| `TouchDesigner target` | `2025.33230`. |
| `Output units` | `degrees / millimetres`. |

When `Active` is on and the receiver is not streaming (or `scanAgeMs > 500`), `getWarningString` reports either `"Scan data is stale"` or the current status/error message.

## SDK, Headers, and Compiler Policy

- **SDK submodule**: `third_party/rplidar_sdk` is pinned to commit `99478e5fb90de3b4a6db0080acacd373f8b36869`. CMake verifies the exact commit and refuses to build if the submodule has local modifications.
- **Safety patch**: [`cmake/sdk-safety.patch`](../cmake/sdk-safety.patch) is applied to a **build-directory copy** of the SDK so the submodule stays clean. It adds:
  - finite timeout forwarding
  - bounded, NUL-terminated metadata and protocol payloads
  - capability-aware motor startup
  - channel-open and partial-write error propagation
  - serial startup and write safety
  - bounded RX queue
  - synchronized SDK receive/decode/teardown state
- **TouchDesigner headers**: Sourced from the TouchDesigner 2025.33230 C++ CHOP sample (CHOP API 10 / Common 3) with license and ABI checks intact. [`TDHeaders.h`](../TDHeaders.h) scopes vendor-header warning suppressions strictly to those includes.
- **Warnings as errors**: Plugin source and tests compile as C++17 with `-Wall -Wextra -Wpedantic -Werror` (Clang/GCC) and `/W4 /WX /permissive-` (MSVC).
