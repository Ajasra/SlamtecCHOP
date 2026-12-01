# TouchDesigner Slamtec Lidar CHOP

Cross-platform C++ CHOP for **TouchDesigner 2025.33230** (macOS arm64 and Windows x64).
This fork adds the **RPLIDAR C1** receive path and a non-blocking, bounded receiver worker while retaining A-series/S-series motor policies and Serial/TCP/UDP transports.

## Quick Start

1. Download or [build](#building-from-source) the plugin:
   - **macOS arm64**: `dist/SlamtecCHOP.plugin`
   - **Windows x64**: `dist/SlamtecCHOP.dll`
2. Load it in a **CPlusPlus CHOP**, or install it as a custom operator (`Slamtec`) via TouchDesigner's normal plugin workflow. Keep `dist/licenses/rplidar_sdk/LICENSE` when redistributing.
3. Configure connection parameters **before** enabling `Active` (defaults **off**):
   - **RPLIDAR C1 (Serial)**: set `COM Port` (e.g. `/dev/cu.SLAB_USBtoUART` on macOS or `COM5` on Windows), set `Baudrate` to **460800**, and leave `Standart Mode` **off** so the device's reported typical mode (such as `DenseBoost`) is selected.
   - **Network (TCP/UDP)**: toggle `Serial / TCP` on, choose `TCP / UDP`, and enter a numeric IPv4 or IPv6 address and port (hostname resolution is excluded to keep setup bounded).
4. Toggle `Active` **on**.

## Parameters

Parameters marked **Locked when Active** are disabled while `Active` is on; deactivate the CHOP to change them. Parameter names (including `Standartmode`) and channel names are preserved for compatibility with existing `.toe` files.

### Lidar Settings

| Name | Label | Default | Notes |
| --- | --- | --- | --- |
| `Active` | Active | Off | Starts/stops the receiver worker. |
| `Standartmode` | Standart Mode | Off | Off selects the device's reported typical scan mode; on selects standard measurement mode. Locked when Active. |

### Connection Settings

| Name | Label | Default | Notes |
| --- | --- | --- | --- |
| `Connectiontype` | Serial / TCP | Off (Serial) | Off = Serial, On = Network (TCP or UDP). Locked when Active. |
| `Comport` | COM Port | `/dev/cu.SLAB_USBtoUART` (macOS) / `COM3` (Windows) | Serial device path or COM port. Active only in Serial mode; locked when Active. |
| `Baudrate` | Baudrate | `1000000` | Menu: `115200`, `256000`, `460800`, `1000000` (bounds-checked). Active only in Serial mode; locked when Active. |
| `Networktype` | TCP / UDP | On (UDP) | Off = TCP, On = UDP. Active only in Network mode; locked when Active. |
| `Ipaddress` | IP Address | `192.168.11.2` | Numeric IPv4 or IPv6 address only. Active only in Network mode; locked when Active. |
| `Ipport` | Network port | `8089` | Network port number. Active only in Network mode; locked when Active. |

### Output Settings

| Name | Label | Default | Notes |
| --- | --- | --- | --- |
| `Precision` | Precision | `2` | Integer `1`–`4`; outputs `360 * Precision` angular bins (`360`–`1440` samples at `1 / Precision` degrees). Locked when Active. |
| `Quality` | Quality Check | Off | Opt-in filter keeping only nodes with `flag >= 2` and `quality >= 150`. |
| `Distance` | Distance (m) | `0` – `40` | Min/max distance filter in **metres** (clamped >= 0). |
| `Coordsystem` | Coordinate System | `Polar` | `Polar` or `Cartesian`. |

## Outputs and Diagnostics

- **CHOP channels**:
  - **Polar**: `angle`, `distance`, `quality`, `flag`
  - **Cartesian**: `x`, `y`, `quality`, `flag`
- **Units**: `angle` is in degrees; `distance`, `x`, and `y` are in **millimetres** (retaining quarter-mm SDK conversion).
- **Sweep semantics**: Each complete sweep replaces the previous sweep and zeroes `distance`/`quality`/`flag` (and Cartesian `x`/`y`) in empty bins while keeping each bin's Polar `angle`. When inactive, disconnected, obsolete-generation, or stale (`scanAgeMs > 500`), all channels output `-1` so partial or old sweeps are never mistaken for live readings.
- **Diagnostics**: Attach an **Info CHOP** or **Info DAT** for connection state, `scanAgeMs`, drop/timeout/error/reconnect counters, device metadata, scan modes, and motor policy. See [Architecture and Reference](https://github.com/joshuahhn/SlamtecCHOP/blob/main/docs/architecture.md) for the full channel and row tables.

## Building from Source

Requires **CMake 3.22+**, **Git**, and either **Xcode Command Line Tools** (macOS) or **Visual Studio 2022** with *Desktop development with C++* (Windows).

```sh
git clone --recurse-submodules https://github.com/joshuahhn/SlamtecCHOP.git
cd SlamtecCHOP
git submodule update --init --recursive
```

### macOS arm64

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=14.0 -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
cmake --install build --prefix dist
```

### Windows x64

Run from a Visual Studio 2022 Developer Command Prompt / PowerShell:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure --no-tests=error
cmake --install build --config Release --prefix dist
```

Outputs are installed to `dist/`:

- `dist/SlamtecCHOP.plugin` (macOS) or `dist/SlamtecCHOP.dll` (Windows)
- `dist/licenses/rplidar_sdk/LICENSE`
- `dist/README.md`

### Build Options and Targets

CMake requires C++17, enforces 64-bit on Windows (`-A x64`), verifies that `third_party/rplidar_sdk` is clean at the pinned commit, and applies `cmake/sdk-safety.patch` to a build-directory copy (`build/sdk-source/`) without mutating the submodule.

| Option | Default | Notes |
| --- | --- | --- |
| `BUILD_TESTING` | `ON` (via CTest) | Builds `receiver_tests` and registers it with CTest. |
| `CMAKE_OSX_ARCHITECTURES` | `arm64` (macOS) | Target architecture for TouchDesigner on Apple Silicon. |
| `CMAKE_OSX_DEPLOYMENT_TARGET` | *(toolchain default)* | Set `14.0` to match CI release builds. |
| `SLAMTEC_SANITIZER` | `""` | Optional `address` or `thread` on non-MSVC builds (use with Debug for diagnostics; load the Release plugin into TD). |

Main targets:
- `SlamtecCHOP` — TouchDesigner C++ CHOP plugin (`.plugin` bundle on macOS, `.dll` on Windows).
- `slamtec_receiver` — thread-safe worker, scan binning, and `LatestMailbox` handoff (`drvlogic/Receiver.cpp`).
- `slamtec_device` — SDK backend and non-blocking network channel (`drvlogic/RPLidarDevice.cpp`, `drvlogic/NetworkChannel.cpp`).
- `rplidar_sdk` — static library built from the patched build copy of `third_party/rplidar_sdk`.
- `receiver_tests` — unit, protocol fixture, and TCP/UDP loopback test executable (`tests/receiver_tests.cpp`).

## Project Structure

```text
SlamtecCHOP/
├── SlamtecCHOP.{h,cpp}        # TouchDesigner CHOP entry points, cook, Info CHOP/DAT
├── Parameters.{h,cpp}         # CHOP parameter definitions and evaluators
├── TDHeaders.h                # Scoped vendor-header wrapper for TD 2025.33230 C++ SDK headers
├── drvlogic/
│   ├── Receiver.{h,cpp}       # Worker thread, generations, backoff, scan binning, LatestMailbox
│   ├── RPLidarDevice.{h,cpp}  # SDK backend, motor policies, finite-timeout guarded channel
│   └── NetworkChannel.cpp     # Non-blocking numeric IPv4/IPv6 TCP/UDP channel
├── tests/
│   └── receiver_tests.cpp     # Receiver, C1/legacy protocol fixture, and loopback tests
├── cmake/
│   ├── Info.plist.in          # macOS .plugin bundle metadata
│   └── sdk-safety.patch       # Safety/timeout patch applied to the build copy of the SDK
├── third_party/
│   └── rplidar_sdk/           # Pinned Slamtec RPLIDAR SDK submodule (99478e5)
├── docs/
│   ├── architecture.md        # Lifecycle, timeouts, Info CHOP/DAT tables, SDK/compiler policy
│   └── development.md         # Sanitizers, CI workflow, validation status, benchmarking notes
├── .github/workflows/
│   └── build.yml              # GitHub Actions build, test, and artifact packaging
└── CMakeLists.txt             # Cross-platform CMake build and install configuration
```

> `Debug/` and `libs/` are legacy upstream Windows artifacts kept for historical reference; the CMake build compiles everything from source and does not link against them.

## Documentation

- [Architecture and Reference](https://github.com/joshuahhn/SlamtecCHOP/blob/main/docs/architecture.md) — receive worker lifecycle, timeouts, motor policies, Info CHOP/DAT tables, and SDK/header build policy.
- [Development and Validation](https://github.com/joshuahhn/SlamtecCHOP/blob/main/docs/development.md) — tests, sanitizers, CI workflow, cross-platform verification, validation history, and benchmarking notes.

## Credits

Original plugin by Vasily Betin. [Support the original author](https://www.buymeacoffee.com/vasilyonl).
