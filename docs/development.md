# Development and Validation

## Tests and Sanitizers

`BUILD_TESTING=ON` builds `receiver_tests` ([`tests/receiver_tests.cpp`](../tests/receiver_tests.cpp)) and registers it with CTest:

```sh
ctest --test-dir build -C Release --output-on-failure --no-tests=error
```

Tests cover:
- concurrent latest-snapshot handoff and drop accounting
- malformed/bounded scans, precision binning, distance and quality filtering
- generation transitions and `-1` inactive/stale output updates
- blocked connect/read cancellation, retry backoff, stall, and timeout paths
- worker ownership and teardown
- real pinned-SDK protocol fixtures for RPLIDAR C1 (DenseBoost and Standard as typical modes, decoded bins, STOP, reconnect without legacy motor commands), legacy DTR, and PWM/RPM
- normal-scan decoding/overflow and TCP/UDP loopback

### macOS Sanitizers

Configure separate Debug builds with AddressSanitizer or ThreadSanitizer:

```sh
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DSLAMTEC_SANITIZER=address -DBUILD_TESTING=ON
cmake --build build-asan --parallel
ctest --test-dir build-asan --output-on-failure --no-tests=error
```

Replace `address` with `thread` (and `build-asan` with `build-tsan`) for ThreadSanitizer. Sanitizer builds are for diagnostics only; load the Release plugin into TouchDesigner.

## CI Workflow and Cross-Platform Verification

[`.github/workflows/build.yml`](../.github/workflows/build.yml) runs:
- **Pull requests**: `windows-2022` (MSVC x64) once per PR update.
- **Pushes to `main` and `workflow_dispatch`**: both `macos-15` (arm64, deployment target 14.0) and `windows-2022` (MSVC x64).

Each job configures, builds, runs CTest, installs into `dist/`, verifies Mach-O architecture/deployment target on macOS, and uploads both the packaged plugin artifact (`SlamtecCHOP-<os>-<sha>-TD2025.33230`) and build/test evidence (`SlamtecCHOP-evidence-<os>-<sha>`).

### Verifying a PR Merge Commit on macOS

Pull requests build the GitHub test merge commit on Windows. To verify that exact commit locally on macOS, replace `WINDOWS_ARTIFACT_COMMIT_SHA` with the full SHA from the Windows artifact name in a clean checkout:

```sh
commit=WINDOWS_ARTIFACT_COMMIT_SHA
git fetch origin "$commit"
git switch --detach "$commit"
git submodule update --init --recursive
```

Build and install into fresh `build` and `dist` directories, and keep the checkout SHA, CTest log, and package SHA-256 alongside the Mac build evidence.

## Validation Status

- **Automated unit, protocol, and sanitizer suites**: Local macOS arm64 Release build, CTest (`receiver_tests`), AddressSanitizer, and ThreadSanitizer pass. Bundle metadata/exports and 1000 inactive exported-ABI create/destroy cycles pass outside the TouchDesigner host.
- **CI**: Both macOS arm64 and Windows x64 (MSVC 19.44) build, test, and package jobs pass and upload plugin artifacts.
- **TouchDesigner 2025.33230 (macOS arm64)**: Passed UDP loopback testing with synthetic scans covering Polar and Cartesian output at precision 1–4, Info CHOP and DAT, and stale/inactive `-1` output paths.
- **TouchDesigner 2025.33230 (Windows x64)**:
  - Passed UDP loopback testing with DenseBoost Polar and Cartesian output.
  - Verified on a physical **RPLIDAR C1M1** (firmware 1.01, hardware revision 18) over `COM5` at `460800` baud. The device reported `DenseBoost` as its typical mode, decoded new sweeps on each activation, returned `-1` on all four channels after each deactivation, and accepted a new device-info query on `COM5` after the second stop.

## Benchmarking Notes

No real-C1 performance improvement or original crash root cause is claimed.

- Upstream commit `f26f13b` has a broken baud table and is **not a safe C1 benchmark reference**.
- Before making a physical performance comparison, establish a working reference with a bounds-checked baud mapping and identical baud/mode/settings, and document any additional fixes and the exact reference revision.
- An official SDK receiver can benchmark acquisition only, not a TouchDesigner cook baseline.
- Alternatively, replay identical recorded input into both cook paths and label the result **synthetic**.
- Live stability checks should cover USB unplug/replug, `Active` toggles, OP deletion, plugin reload, and TouchDesigner shutdown, recording cook p95/p99, CPU usage, `scanAgeMs`, and `droppedSnapshots`.
