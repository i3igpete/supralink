# SupraLink project context

This is the maintained orientation note for agents working in this repository. It summarizes the product and the evidence-backed architecture; source and focused docs remain authoritative. Refresh the dated upstream comparison and status notes when the checkout changes.

## Repository and upstream

- This checkout is `i3igpete/supralink`, on `main`, with `origin` pointing to that fork.
- Its upstream is `kchan438/supralink`. No separate upstream Git remote is configured.
- Checked 2026-12-25: local `HEAD` and upstream `main` were both `948d32ef07e16903e1889323652a98a76102d06c` (`Merge #88 to discover ENET gateways and explain connection failures`); GitHub reported the branches identical. At that point, this fork had no code delta from upstream `main`. Do not infer that future fork/upstream revisions are identical.
- Refresh with `git rev-parse HEAD`, `gh api repos/kchan438/supralink/commits/main --jq .sha`, and `gh api repos/kchan438/supralink/compare/main...i3igpete:main --jq '{status, ahead_by, behind_by}'`. Review the resulting diff before describing variant-specific behavior.

## What SupraLink does

SupraLink is a native telemetry dashboard for the Toyota GR Supra (J29) with BMW NBT Evo / iDrive 6. The supported display layout is 1280 × 480; the documented vehicle validation target is NBTevo_T24081I. It presents engine and chassis readings on the head unit's own display. Vehicle diagnostics are read-only; installation does modify the head unit, so deployment and hardware checks are parked-car tasks.

The app installs under `/var/opt/hmi/data/ID5/Plugins/SupraLink`, with its own `libSupraLink.so`, `supralink-collector-qnx` worker, resources, and connector 130. This lets it coexist with BoostDeck rather than replacing it. The native plugin runs in the HMI process; the separate collector polls diagnostic data and exchanges snapshots with the plugin. The plugin renders the same dashboard in standard RHMI and native fullscreen modes.

The dashboard has five usual pages: Overview, Oil & Cooling, Intake & Fuel, Ignition, and G Meter. Head unit stats is an optional sixth page and uses local QNX readings rather than ECU requests. Settings and drive peaks are generally stored or held by the app on the head unit; check the relevant feature docs for restart and update persistence.

## Telemetry and transport model

- The collector is native C and owns diagnostic polling, source selection, decoding, freshness, and worker IPC. HMI and artwork/menu code is mostly C++ plus Python-generated resources.
- MOST is the preferred route in Auto. It carries DME (`0x12`) diagnostic requests through the head unit's DSI tunnel. Auto verifies a DME RPM reading before selecting MOST; failed MOST access falls back to ENET/HSFZ, with periodic recovery checks. Options also expose MOST-only and ENET-only modes.
- HSFZ/ENET can address other ECUs, including DSC. Do not assume that an HSFZ-only signal or ECU is available through MOST: the documented SupraLink MOST tunnel is DME-only.
- Local Vehicle/CDS readers provide separate signal paths, including accelerator/brake indications, acceleration, fuel, and factory tire measurements. They are not raw CAN access. Tire sources can be combined with diagnostic readings; source precedence and expiry are per signal.
- Poll intervals are targets, not guaranteed ECU sampling or display rates. The collector serializes diagnostic requests; actual cadence depends on response latency, page, transport, and competing requests. A held value is not proof of a new ECU sample.
- The gateway lease coordinates SupraLink with cooperating diagnostics clients. Gateway discovery is temporary; it does not activate an interface or persist a discovered address.

Read [MOST transport notes](MOST.md), [dashboard polling and freshness](DASHBOARD_POLLING.md), and [factory telemetry and UI evidence](SUPRALINK_FACTORY_TELEMETRY_AND_UI.md) before changing routing, signal semantics, or display behavior.

## Code map

| Area | Entry points |
|---|---|
| On-head-unit plugin identity and UI | `native/supralink/app_identity.h`, `native/supralink/plugin.cpp`, `native/supralink/dashboard.h`, `native/supralink/topic_screen.h` |
| Diagnostic worker and scheduling | `native/supralink/collector.c`, `native/supralink/worker_process.h`, `native/src/diag_link.c`, `native/src/gauge_core.c`, `native/src/most/` |
| CDS, factory tire data, and freshness | `native/supralink/cds_*.h`, `native/supralink/factory_tire_worker.c`, `native/supralink/factory_tires.h`, `native/supralink/reading_hold.h` |
| Menus, settings, artwork, and resources | `native/supralink/*_menu.py`, `native/supralink/*_art.py`, `native/supralink/resources.py`, `assets/` |
| Evidence and telemetry notes | `knowledge/README.md`, `knowledge/signals.json`, `docs/MOST.md`, `docs/DASHBOARD_POLLING.md`, `docs/SUPRALINK_FACTORY_TELEMETRY_AND_UI.md` |
| Installers and packaging | `tools/package-windows.py`, `tools/package-nbtapps.py`, `tools/package-dashboard.py`, `windows/`, `nbtapps/`, `installer/` |
| Host tests and simulators | `tools/test-host.sh`, `native/supralink/test_*.py`, `native/supralink/test_*.c`, `native/supralink/test_*.cpp`, `tests/simulators/` |

## Evidence and validation boundaries

- Use [the signal source catalog](SIGNAL_SOURCE_CATALOG.md) for the cross-source dashboard inventory, `knowledge/README.md` as the evidence index, and `knowledge/signals.json` for the currently limited signal provenance register. Follow cited primary sources and record vehicle, head-unit firmware, observation, confidence, date, and limitations for new claims.
- Separate source capability, host simulation, emulator behavior, historical captures, and current-car validation. A passing host test does not establish DSI, gateway, CDS, or timing behavior on a vehicle.
- The current evidence is version-specific. NBTevo_T24081I is the documented validation target; acceptance of other ID6 firmware by an installer is not evidence that the dashboard works there.
- MOST forwarding and diagnostic reads are distinct from factory service notifications. Do not claim a general CAN subscription or infer one service's availability from another.
- Keep uncertain signal scaling, sensor validity, freshness, source age, and driver-visible estimates explicit. Do not turn unavailable/invalid data into a plausible zero or a confirmed physical measurement.
- Do not contact or deploy to a car unless the user explicitly requests that work and the relevant hardware-validation workflow allows it. Offline fixtures are the default for transport and parser regressions.

## Build and test entry points

- `bash tools/test-host.sh` runs the broad offline host suite, including transport fallback/recovery fixtures, cadence checks, parsers, dashboard logic, and UI-related tests.
- `bash tools/build-native.sh` builds the QNX/ARM native payload and requires the staged T24081I framework and local CRT/toolchain inputs described by the script. It is not a generic host build.
- `python3 tools/package-windows.py --payload PATH` packages a selected native payload for Windows; `python3 tools/package-nbtapps.py` builds the NBTApps package. Read each installer's README before changing deployment or release behavior.
- CI/package checks are in `.github/workflows/check.yml`. Run the narrowest relevant host test for a change, then the package/build checks required by its affected surface.

For troubleshooting, establish the last successful operation and first failed operation on a common timeline. Prefer saved logs, captures, and offline reproductions; distinguish what a test proves from what still needs a parked vehicle check.
