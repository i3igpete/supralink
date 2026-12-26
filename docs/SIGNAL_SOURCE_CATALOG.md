# SupraLink signal source catalog

**Review copy, checked 2026-12-25.** This is an inventory of signal paths visible in the current source, not a vehicle-validation claim. Please review the active/dormant classifications and scaling against the source and vehicle evidence. The implementation remains authoritative until the catalog has been reviewed and any required code/schema changes are made.

## Terms and scope

- **OBD-II PID** here means a standard legislated OBD service/PID (normally service `01`). The dashboard collector does not currently use standard OBD-II PIDs. The OBD port is the physical connection point; it does not make an enhanced diagnostic request an OBD PID.
- **UDS DID** means an enhanced diagnostic read using UDS service `22`, sent by the collector to an ECU over HSFZ/ENET or, for supported DME requests, through the head unit's MOST tunnel.
- **CDS** means a head-unit Car Data Service property subscription. It is not raw CAN access and does not use a DME DID.
- **Vehicle service** means the head unit's DSI/Vehicle endpoint used by the factory tire reader. Its function numbers are not UDS DIDs.
- **Local/QNX** means values sampled from head-unit process or operating-system interfaces; it does not mean ECU RAM or a diagnostic memory read.
- “Active” means reachable from the normal current dashboard page/read path in source. Declared candidate decoders, standalone probes, and test-only paths are called out separately.

Most DME rows below are routed to ECU `0x12`, service `22`. DME UDS reads can use MOST or HSFZ according to the selected transport and request support. DSC rows target ECU `0x29` and are HSFZ-only in the current collector. Intervals in `dashboard.h` are base targets; page and transport overrides plus actual reply latency affect observed cadence. See [dashboard polling](DASHBOARD_POLLING.md).

## Direct dashboard inputs

| Dashboard signal(s) | Source mechanism and request | Implemented decoding / output | Status and source locator |
|---|---|---|---|
| Boost | DME UDS `22 42 05` | `raw * 20 / 256000 - 1.013` bar, then `* 14.5038` to PSI (gauge-pressure style conversion). | Active. `dashboard.h`: `channels[]`, `scalar_value()`; collector schedules Overview/Intake. |
| Engine RPM | DME UDS `22 48 07` | Big-endian word `/ 2` RPM. | Active. `dashboard.h`; grouped with fast values where supported. |
| DME bus accelerator | DME UDS `22 55 45` | Big-endian word `* 0.025` percent; accepts through raw 4000. | Decoder/request metadata exists, but normal Overview pedal bar uses CDS below; not in normal page masks. Do not confuse with the displayed pedal source. |
| Intake air temperature | DME UDS `22 58 0F` | `raw * 0.75 - 48` °C; rejects out-of-range and `FF`. | Active. `dashboard.h`; Overview/Intake. |
| Outside air temperature | DME UDS `22 55 12` | `raw * 0.5 - 40` °C; rejects `FF`. | Active. `dashboard.h`; Overview/Intake. |
| Oil temperature | DME UDS `22 44 02` | `raw * 0.75 - 48` °C; rejects values above 200 °C. | Active. `dashboard.h`; Overview/Oil & Cooling. |
| Coolant temperature | DME UDS `22 43 00` | `raw * 0.1 - 273.14` °C; bounded to -48…150 °C. | Active. `dashboard.h`; Overview/Oil & Cooling. |
| Transmission temperature | DME UDS `22 46 50` | `raw * 0.75 - 48` °C; rejects out-of-range and `FF`. | Active. `dashboard.h`; Overview. |
| Measured AFR / lambda | DME UDS `22 58 89` | `lambda = raw * 16 / 65535`; require 0.5–2.0; display gasoline-equivalent AFR as `lambda * 14.7`. The Intake topic converts the displayed value back to lambda by `/14.7`. | Active. `dashboard.h`, `topic_values.h`; DME definition and historical observation are discussed in [factory telemetry](SUPRALINK_FACTORY_TELEMETRY_AND_UI.md). |
| Oil pressure | DME UDS `22 44 36` | `raw * 0.0145038` PSI; rejects `FFFF`. | Active. `dashboard.h`; foreground pages and background drive watch. |
| Radiator outlet temperature | DME UDS `22 58 90` | `raw * 0.75 - 48` °C; rejects out-of-range and `FF`. | Active on Oil & Cooling; `dashboard.h`. |
| Manifold pressure | DME UDS `22 4A 2D` | Same raw-to-gauge-PSI formula as boost. | Active on Intake & Fuel; `dashboard.h`. The exact physical interpretation/validation is evidence-sensitive. |
| Cylinder ignition angles 1–6 | DME UDS DIDs `4A49`, `4A4A`, `4A4C`–`4A4F` (service `22`) | Signed big-endian word `/10` degrees. | Active on Ignition and in drive watch. Each angle is compared only under the sweep/freshness rules in `DASHBOARD_POLLING.md`. |
| DME output, actual, target ignition angles | DME UDS `22 56 24`, `22 59 FA`, `22 59 FD` | Signed byte `* 0.75` degrees. | Active on Ignition; `dashboard.h`. |
| Turbo coolant pump feedback: speed and current | One DME UDS read `22 40 E6`, 13-byte payload supplies both | Speed uses `data[5]` as-is; current is `data[2] / 5`, except `FF` is unavailable. | Active on Oil & Cooling; `dashboard.h`. Scaling/units require signal-definition and vehicle confirmation. |
| Turbo coolant pump target | DME UDS `22 59 10` | Raw byte as-is. | Active on Oil & Cooling; `dashboard.h`. Scaling/units require confirmation. |
| Radiator fan request | DME UDS `22 55 93` | Big-endian word `/100`; valid through raw 10000. | Active on Oil & Cooling; `dashboard.h`. |
| Pre-throttle air temperature | DME UDS `22 59 D4` | `raw * 0.0234375 - 273.15` °C; bounded to -48…200 °C. | Active on Intake & Fuel; `dashboard.h`. |
| Actual and target fuel rail pressure | DME UDS `22 56 58` and `22 56 C1` | Big-endian word `* 0.002 * 145.038` PSI; rejects above 25,000 raw (500 bar decoder ceiling). | Active on Intake & Fuel; grouped when possible. `dashboard.h`. |
| Fuel temperature | DME UDS `22 4A D5` | `raw * 0.75 - 48` °C; rejects out-of-range and `FF`. | Active on Intake & Fuel; `dashboard.h`. |
| Fuel mass flow | DME UDS `22 45 21` | Big-endian word `/10`, accepts raw through 2000. | Active on Intake & Fuel; `dashboard.h`. The source comment calls this a mapping from supra-can and asks for independent vehicle confirmation. |
| Four diagnostic wheel pressures and temperatures | DSC UDS service `22`: `F150` identity check, then `DC98`–`DC9B` corner reads over HSFZ | 24-byte wheel reply; decoder extracts corner, pressure and temperature, tracks per-wheel change/status, converts pressure and temperature, and assigns FL/FR/RL/RR. | Active on Overview when eligible; HSFZ only. `collector.c`, `dashboard.h`, `factory_tires.h`. Historical car evidence exists, but it does not establish current sample validity. |

## Other direct inputs

| Dashboard signal(s) | Source mechanism and request | Implemented decoding / output | Status and source locator |
|---|---|---|---|
| Accelerator bar | CDS property `driving.acceleratorPedal`; change subscription requested at 50 ms, plus asynchronous initial read | JSON `acceleratorPedal.position`; finite numeric value in 0–100 percent. `ecoPosition` is not used. | Active and displayed on Overview. `cds_pedals.h`, `cds_percent.h`; source semantics and T24081I firmware evidence in [factory telemetry](SUPRALINK_FACTORY_TELEMETRY_AND_UI.md). |
| Brake bar | CDS property `driving.brakeContact`; change subscription requested at 50 ms, plus asynchronous initial read | JSON `brakeContact`; finite numeric value in 0–100 percent. This is a contact percentage, not calibrated pedal travel. | Active and displayed on Overview. `cds_pedals.h`, `cds_percent.h`; see evidence limitations in [factory telemetry](SUPRALINK_FACTORY_TELEMETRY_AND_UI.md). |
| Lateral and longitudinal acceleration | CDS property `driving.acceleration`; change subscription requested at 50 ms | JSON `acceleration.lateral` and `.longitudinal` in m/s² (`raw * 0.002 - 65` per T24081I analysis); each axis independently rejects missing/unavailable/out-of-range data and converts to g by `/9.80665`. | Active only on G Meter. The first notification is treated as a cached registration-time sample and ignored. `cds_acceleration.h`, `cds_percent.h`. |
| Fuel remaining | CDS property `sensors.fuel`; change subscription requested at 1000 ms | JSON `fuel.tanklevel` in litres, accepted 0–65; dashboard converts for selected units. Re-registers after 20 seconds without a callback and expires after 30 seconds. | Active on Intake & Fuel. `cds_fuel.h`, `cds_percent.h`; vehicle scaling still needs confirmation. |
| Factory tire pressure and temperature fallback | DSI `Vehicle` endpoint on MOST, FBlock `0x05`, instance `0`; Get functions `0xC01` status, `0xC1F` units, `0xC02` pressure, `0xC09` temperature | Four cached FL/FR/RL/RR measurements; status and units gate use. Raw pressure is `/10` in reported units, then converted to PSI; temperature is raw `-40`, then converted from reported °F if needed. Each measurement/status expires after 3.5 s. | Active fallback/fill for missing diagnostic wheel fields. `factory_tire_worker.c`, `factory_tires.h`. This is a Vehicle-service path, not a DID and not raw CAN. Delivery from the installed app context remains an explicit evidence boundary. |
| Head-unit and worker statistics | Local QNX interfaces; no ECU request | CPU from idle-thread clocks; total RAM from the QNX system page and free estimate from `/proc` size; uptime from monotonic clock; worker/HMI CPU and address-space sizes from `ClockId` and `/proc/<pid>/as`; disk via `statvfs`; network via `getifaddrs` and route-table `sysctl`; active/configured ENET target from collector state. | Optional Head unit stats page. `stats_sampler.h`, `head_unit_stats.h`. These are local OS/process measurements, not ECU memory or vehicle RAM channels. |

## Locally derived or aggregated values

These are not independent ECU channels. They are calculated from direct inputs or accumulated locally.

| Display/output | Inputs and calculation | Source |
|---|---|---|
| Lambda display | Measured AFR divided by 14.7. | `topic_values.h` |
| Oil pressure minimum and margin | RPM + oil temperature feed `limits::oilPressureFloor`; margin is measured pressure minus calculated minimum. | `topic_values.h`, `value_limits.h` |
| Coolant-to-radiator delta; intake heat-soak delta | Difference between the corresponding fresh temperature inputs. | `topic_values.h` |
| Ignition median, cylinder deviations, spread, drive history and warnings | Validated angle sweep(s); median and per-cylinder deviation are computed locally with timing/freshness qualification. | `ignition_sweep.h`, `topic_values.h`, `drive_watch.h` |
| G Meter resultant, directional peaks, reach area, sustained-g summaries, turn oil-pressure minimum/RPM | Local calculations over CDS acceleration plus DME RPM/oil-pressure observations with timestamps and coverage limits. | `g_meter.h` |
| Temperature/pressure unit presentation, tire profile colors, warning colors, stale indicators, and peaks | Presentation and local history derived from direct readings and preferences; not additional source channels. | `topic_values.h`, `value_limits.h`, settings and display code |

## Declared candidates and apparent gaps to review

The scalar registry in `dashboard.h` is broader than the ordinary page poll masks. These entries need explicit disposition before calling the document a complete runtime inventory:

| Registry entry | Declared request | What current source shows |
|---|---|---|
| DME pedal (`PEDAL`) | DME `22 55 45` | Decoder and scalar metadata exist, but the visible bar uses CDS and the signal is absent from `page_channels()`. Confirm whether to retain as an unused candidate or remove it. |
| Brake travel (`BRAKE`) | DSC `22 DB F5`, 8-byte definition | Decoder metadata and `brake_setup.h` expect travel in 0.01 mm counts, but `BRAKE` is absent from ordinary page masks. `collector.c`'s chassis path currently polls `F150` and `DC98`–`DC9B` for wheel records, not `DBF5`. The current Overview brake display is the separate CDS brake-contact percentage. Clarify whether the calibration helper is still intended to be wired in. |
| Vehicle speed (`SPEED`) | DME `22 4A B1` | Decoder metadata and `brake_setup.h` use it for stationary brake calibration, but it is absent from ordinary page masks. Confirm whether calibration is an active supported feature or dormant code. |
| Engine water-pump probes (`PUMP_TARGET`, `PUMP_ACTUAL`, `PUMP_AMPS`) | DME `22 43 06`, `22 58 EA`, `22 58 ED` | These have decoder and pump-test result plumbing, but are not in ordinary page channel masks. Mark as standalone diagnostic probes if the pump test UI is intended to be supported; otherwise mark dormant. |
| Standard OBD-II PIDs | None in dashboard channel registry | `docs/diagnostics/` and the Windows scanner catalog contain standard OBD service `01` observations, but that scanner is a separate tool. Do not treat its results as dashboard source mappings. |

## Review questions

1. Are the five candidate/probe rows above still intended features, tests, or obsolete declarations?
2. Are the scaling and engineering units for the marked DME water-pump, fan, manifold/boost, speed, and fuel-flow channels supported by primary definitions or only inherited mappings?
3. Should the catalog cover only dashboard-visible runtime signals, or also diagnostics exposed by the standalone scanner and developer/probe tools? This copy separates them to avoid conflating the products.

## Cross-project alignment and likelihood

**Checked 2026-12-26.** This is a comparison of selected public projects, not an exhaustive survey of every BMW or Supra display app. “High / medium / low” describes the likelihood that the specific statement in the row is correct given the cited source. It is not a probability that a signal will work on every car. Source code can establish what an app requests or displays; only matching vehicle, firmware and fresh-response evidence can establish what the car actually supplies.

| Signal or mechanism | Cross-project alignment | Likelihood of correctness and boundary |
|---|---|---|
| Engine RPM | SupraLink actively reads DME DID `4807` and divides the big-endian word by 2. The separate [Supra-native-HUD](https://github.com/bryanmishkin/supra-native-hud) reads factory Vehicle service FBlock `05/00`, function `0x0CD0`, and decodes quarter-RPM. Both projects target NBTevo_T24081I; the other project's release notes report an installed build and one normal restart on a 2026 Supra. | **High** that RPM is a real shared dashboard metric and that these are the two projects' implemented paths. The paths are not equivalent, and the external report does not establish road endurance, source freshness, or SupraLink's access to that factory service. |
| ECU diagnostics | SupraLink, [iDriveDeck](https://github.com/inotbarnacle/iDriveDeck), [GR Deck](https://github.com/TBK-Labs/gr-deck) and [FuelDeck](https://github.com/Daemon125/FuelDeck) all document ECU diagnostic reads. The specific transports and services differ: UDS DIDs, UDS memory reads, HSFZ and/or MOST are not interchangeable. | **High** for the broad claim that these apps use ECU diagnostics. There is no corresponding agreement on exact DID, ECU, scaling, routing or vehicle support. Do not use this alignment to validate an individual mapping. |
| CDS properties | SupraLink subscribes to `driving.acceleration`, `driving.acceleratorPedal`, `driving.brakeContact` and `sensors.fuel`. The [EntryNav2 CDS catalog](https://github.com/MGD4096/Gauge-App-for-NBTEvo-and-EntryNav2/blob/main/docs/EntryNav2/CDS.md) also lists properties such as `driving.acceleration`; its scan was on a BMW F40 EntryNav2, not the Supra. | **Medium** that these property names and formats are useful cross-project schema leads. Low confidence that another vehicle's observed values, units, cadence or availability apply to the Supra without matching firmware evidence. |
| Fuel level | SupraLink uses CDS `sensors.fuel` and interprets `tanklevel` as litres. FuelDeck reads standard OBD-II service `01`, PID `2F`, as a percentage. Both represent fuel quantity, but they are different source channels and units. FuelDeck separately documents a tune-specific ethanol memory address. | **Medium** that the apps expose a comparable fuel-level concept; **low** that one source or scale can substitute for the other. The ethanol address is explicitly CustomROM-specific and is not a stock-Supra mapping. |
| Factory tire service | SupraLink uses the Vehicle service FBlock `05/00` functions `C02` and `C09`. The [F30 NBT Evo HUD project](https://github.com/ronpyvn/nbtevo-hud-sport) also names those functions, but reports `FFFE` (no value) on its different car. SupraLink's separate factory-telemetry report traces the service and getter behavior in the target T24081I firmware. | **High** that these function IDs are relevant to the documented Supra factory path; **low** that the same functions return usable measurements on every vehicle or app context. A function identifier alone is not evidence of a fresh value. |
| Transmission temperature DIDs | SupraLink's active DME path uses `4650`. GR Deck's README says EGS DID `DA12` returns NRC `31` on a Supra and lists `D117` and `4005` as candidates awaiting a read-only A90 capture; the reviewed repository does not cite a saved reply for the `DA12` result. | **Low** that the GR Deck candidates are correct or that `DA12` support generalizes. This is not independent confirmation of SupraLink's `4650` mapping; keep the candidates unvalidated. |
| Raw CAN | The [A90 CAN shift-light project](https://github.com/rwense/A90-Supra-CANShiftLights) reads a raw CAN frame using separate hardware. SupraLink's head-unit plugin uses CDS and addressed diagnostic/service paths; it is not a raw-CAN listener. | **High** that this is a distinct architecture, not a shared SupraLink input. The CAN decoding cannot be treated as evidence that the same frame is available to an HMI plugin. |

The comparison supports a curated catalog with explicit per-signal evidence, not a scraper that merges projects into one source of truth. Keep cross-project observations as leads or corroboration with their platform and limits attached. In particular, a shared display metric does not imply a shared request, and a shared request identifier does not imply the same response validity or engineering scale.

## Suggested source-of-truth direction

Do not build a recurring scraper that tries to infer this catalog from C/C++ branches and prose. The meaning of a signal includes routing, units, validation, fallback, and whether it is actually scheduled; those relationships are spread across runtime code, and source parsing would be brittle and likely produce a confident-looking but incomplete table.

For this review, the catalog is intentionally a **curated documentation draft** with source locators and explicit uncertainty. If the review confirms that a maintained master is useful, the better next step is a small machine-readable registry for stable declarative facts (signal key, display label, mechanism, ECU/property/function, request IDs, payload width, nominal units/cadence, active pages, fallback, validation status, and implementation links), with generated Markdown. Then either generate `channels[]` metadata from that registry or add tests that compare the registry to runtime declarations. Keep complex decoding/validation logic in code and make it cite the registry; do not duplicate decoder formulas without checks. This gives one maintained source for the facts without trying to scrape behavior that only the implementation can establish.
