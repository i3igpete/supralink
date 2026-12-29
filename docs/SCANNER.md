# SupraLink Diagnostic Scanner v0.1.3

A standalone Windows x64 console tool for a parked B58 GR Supra. The primary mode uses wired ENET as the laptop network connection to the head unit. Only a temporary helper inside the head unit talks to the DME over MOST. The tool does not change the installed SupraLink app, enable SSH or fall back to the gateway.

[See the original survey and follow-up readings](diagnostics/README.md) · [Windows source](../installer/cmd/scanner/) · [MOST reader](../native/scanner/main.c)

## 18-request follow-up

Use the separate **SupraLink DME18 v0.1.0** Windows x64 package for the [18 additional DME identifiers](diagnostics/README.md#18-follow-up-requests). The standard v0.1.3 scanner and its bundled MOST reader do not include them.

If Windows blocks the launcher after download, verify the ZIP against the SHA-256 from the build. For a trusted, matching file, open the ZIP's **Properties**, select **Unblock** if available, then extract again.

1. Extract the whole ZIP and open **Run-DME18.cmd**. Choose **4** for an optional offline demonstration. Simulated results stay separate from vehicle comparisons.
2. Park at idle, cold or warm. Close gauges and other diagnostic tools, connect wired ENET and keep the same engine state for both passes where practical. No second temperature cycle is required to check responses.
3. Choose **1** for both passes. Select the wired adapter and confirm the head-unit address for MOST. Follow the **PARKED** and trusted SSH fingerprint prompts described [below](#first-run). This requires existing SSH access on NBTevo_T24081I. Wait for temporary reader cleanup.
4. At the pause press Enter to run HSFZ. Confirm the adapter, type **PARKED** again and check the gateway address. HSFZ connects directly to the gateway. Neither route substitutes for the other.
5. Use **2** to repeat MOST or **3** to repeat HSFZ in the same session. **Q** exits. Each attempt has its own numbered folder under `%USERPROFILE%\Documents\SupraLink Scans\DME18-...`. Keep both JSONL journals and the comparison CSV. Journals contain timestamps, so review them before sharing.

Each pass sends one UDS service `22` read per candidate to DME `0x12`. The journal also records the scanner's connection checks (RPM on both routes, boost and coolant on MOST). **Raw only** means the ECU echoed the DID with at least one data byte. The launcher exports raw bytes. The [December 28 results](diagnostics/README.md#conversions-and-readings) apply DME8FF_R conversions offline. An empty payload, a rejection and a timeout are different outcomes. Idle readings can stay constant even for supported signals.

The launcher pairs the latest available reports by request, including partial exports. For example, `Comparison-MOST1-HSFZ3.csv` pairs attempts 1 and 3. **Not queried** marks skipped rows. A connection failure or a truncated CSV leaves the previous comparison intact. The launcher skips incomplete files and lets you retry. Check attempt numbers and any partial reports before updating the catalog.

To build from source on Windows x64, use the Go toolchain below, Ubuntu WSL and the [native build prerequisites](../README.md#development) including the staged T24081I libraries. Run `.\tools\build-dme18.ps1` from the repository root. Use `-Inputs` for a separate local-inputs directory. The script builds and checks a dedicated ARM reader, runs Go tests and a simulated pass, and writes the ZIP under `build/dme18/`.

## Build and open on Windows

Download the full repository ZIP from the branch containing this guide and extract it. Use Windows x64 with Python 3.10 or newer and the Go version in [installer/go.mod](../installer/go.mod) (1.27.3 or later in the 1.27 series). Open PowerShell in the extracted repository root.

```powershell
.\tools\build-scanner.ps1 -Run
```

The [PowerShell script](../tools/build-scanner.ps1) checks the reference tables and bundled ARM reader against pinned hashes, runs scanner tests and an offline demonstration, then opens the menu. The first build needs internet access for the reference pages and any missing Go modules. If a reference page changes, the build stops for review. Neither WSL nor the QNX SDK is needed for this path.

For later runs, copy **build/SupraLink-Scanner-v0.1.3-Windows-x64.exe** to the laptop. The EXE contains the catalog and helper and works offline. It runs independently of the dashboard installer. The published scans predate this build's gateway discovery changes. The current build has been tested with simulated transports.

## First run

1. Copy the EXE to the laptop and double-click it. Choose **3** to try the offline demonstration. Its workbook and journal are marked **SIMULATED**. They contain invented test values and rejections.
2. For a live survey, park, switch the ignition fully on, close other diagnostic apps and exit the gauges. Connect the ENET cable. Head-unit SSH must already be enabled for mode **1**.
3. Choose **1**, select the wired adapter and check the head-unit address. Press Enter to accept the displayed defaults only if they match your setup. The default head address is `169.254.199.119`. Enter the actual SSH endpoint if different.
4. Type **PARKED** to start. Compare the displayed SHA-256 host key with a trusted fingerprint for your head unit before typing **YES**. The scanner tries Windows OpenSSH agent keys and can prompt for a hidden password. Credentials stay out of the report.
5. The scanner verifies QNX 6.5.0 ARM and `NBTevo_T24081I`, stages the helper, compares it byte for byte and checks RPM. If RPM times out on MOST, the scanner checks boost, then coolant if needed. These are normal catalog reads. One decoded value establishes communication, and the original timeout stays in the report. If all three time out, check the ignition state. iDrive can be awake independently of the engine computer. A single request is in flight. Allow several minutes and keep the connection up. Use **Ctrl+C** during polling for a partial export. Wait for the saved path and cleanup before disconnecting.
6. Find the Excel file and matching JSONL journal under `%USERPROFILE%\Documents\SupraLink Scans`. If the connection drops, check for a partial report. Forced termination may leave only the journal. Remote cleanup is best effort. If verification fails the scanner prints the temporary file path. This version stages one unique file and never calls the unavailable rmdir command. It leaves previous runs untouched.

Choose **2** for a separate direct HSFZ survey of the DME over ENET. It does not use SSH. Select the wired adapter and confirm **PARKED**. On a link-local adapter the scanner requests gateway identification over UDP 6811. Press Enter to accept a single detected gateway or type the actual gateway IP. With no reply or multiple replies, enter a known gateway or press Enter to cancel. Do not use the head-unit SSH address. The survey starts only after TCP 6801 connects. **4** checks local link-local adapter addresses without contacting the car. Manual selection also supports private IPv4 adapters.

## Reading the results

The **Summary** sheet counts matching positive and negative replies by request. It counts decoded fields and warnings by measurement. **Raw replies** shows all distinct warnings for each positive request. A two-sensor response can provide one useful measurement while the other sensor is absent. The progress counter counts a request once if at least one field decodes.

- **Decoded** means that the response echoed the requested identifier and matched the expected structure. The sheet applies the reference formula. A zero, unchanged value or plausible number alone does not prove physical sensor availability or correct scaling.
- **NRC** is a negative ECU response. **Route refused** means the MOST tunnel rejected the request. **Timeout** means no final matching reply before the deadline. Five consecutive transport failures stop the survey. The scanner never substitutes simulated data on a live run.
- **Check sentinel** flags a possible unavailable marker. Review the raw bytes. The standard OBD table uses offsets after the echo and accounts for the sensor mask in 67 and 68. Multiple rows may share a request. Scanner v0.1.3 also flags `7FFF` on `224ACC`, `224ACD` and `2255A5`. Verify the sensor state before interpreting these values.
- The two diagnostic tables include 543 enhanced identifiers and 35 standard PIDs for 582 measurements. The 33 PT-CAN signals are passive references only. This tool cannot monitor raw PT-CAN over the diagnostic tunnel.
- Each session records one sample per attempted request. If an HSFZ timeout is followed by a failed reconnect, the next identifier stays **Not queried**. The summary explains why the run stopped. Inspect the local journal before sharing.
- MOST checks the host key again if SSH renegotiates during the survey. The approved key stays pinned for that connection. A different key ends the session.

The reference data comes from The SECRET Ingredient! [B58](https://thesecretingredient.neocities.org/bmw/dme/b58/), [G29/J29 standard OBD](https://thesecretingredient.neocities.org/bmw/obd/g29/) and [G29/J29 PT-CAN](https://thesecretingredient.neocities.org/bmw/can/g29/) tables. The script generates the local decoder tables at build time.

## Optional native rebuild

Scanner v0.1.3 reuses the unchanged v0.1.2 reader. The default build copies [the versioned ARM reader](../native/scanner/most-v0.1.2.qnx) into the scanner's generated data directory. Its SHA-256 is `331b7583005eb4259832a13f0f1215a2bea146f6099f3c2aa1eac4d6fd159f39`. It handles a fixed list of reads to DME 0x12. It runs on the head unit only in MOST mode.

To rebuild that helper from source, use `./tools/build-scanner.ps1 -RebuildHelper` with Ubuntu WSL and the [native build prerequisites](../README.md#development). The script regenerates the allowlist, runs the host helper against fake DSI and cross-compiles for ARM. The result is used for that build only. Optional parameters are `-Go`, `-Python`, `-Inputs` (absolute path to local-inputs) and `-Distro`. To repeat the offline demonstration, run the EXE with `-mode demo -out <directory>`.
