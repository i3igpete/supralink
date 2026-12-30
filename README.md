<div align="center">

<h1>SupraLink</h1>

<p><b>Live engine, oil, cooling, tire and g-force readings on the GR Supra's own iDrive screen.</b></p>

<img src="docs/screenshots/home-gt7.png" width="100%" alt="SupraLink Home in GT7 Bold with 18.6 PSI of boost, a 23.2 PSI peak, oil pressure, temperatures and four tire readings">

<p>Home on <code>main</code> with simulated readings · <a href="#fonts">Compare Standard and GT7 Bold</a></p>

<p>
<a href="https://github.com/kchan438/supralink/releases/tag/v0.1.0-beta.9"><b>Download v0.1.0-beta.9</b></a>
&nbsp;&nbsp;|&nbsp;&nbsp;
<a href="https://github.com/kchan438/supralink/blob/v0.1.0-beta.9/docs/INSTALL.md"><b>Beta.9 installation guide</b></a>
&nbsp;&nbsp;|&nbsp;&nbsp;
<a href="#using-supralink">Using it</a>
&nbsp;&nbsp;|&nbsp;&nbsp;
<a href="https://github.com/kchan438/supralink/issues">Report a problem</a>
</p>

</div>

Open **My Vehicle → SupraLink** on the Toyota GR Supra's NBT Evo (iDrive 6) head unit. Its pages show what the engine computer, the tire sensors and the pedals report, drawn by the head unit itself. There is nothing to plug in while you drive, and no phone or tablet on the dash. SupraLink installs next to BoostDeck and the other iDriveDeck apps and leaves them as they are.

> [!WARNING]
> SupraLink is an experimental pre-release and still far from complete. It changes the software of your head unit. Install, configure and test it only while parked, and keep the backup path the Windows installer shows you. You use SupraLink at your own risk. It is provided as is, without warranty: see the [MIT license](LICENSE).

## What’s new since beta.9

[**v0.1.0-beta.9**](https://github.com/kchan438/supralink/releases/tag/v0.1.0-beta.9) is the latest published pre-release. The changes below are on `main` and are **not included in the beta.9 downloads**.

- **Dashboard.** Choose [Standard or GT7 Bold](#fonts) on all five driving pages. Units stay in place as numbers change. The boost arc moves in 0.05 PSI steps while the digital readout keeps its usual precision.
- **Warnings.** Oil pressure and its color respond immediately. The warning marker and red alert require sustained low pressure. The dashboard avoids recording a false zero at shutdown. Tire colors now follow the rounded values you see.
- **ENET.** [Search for gateway](docs/INSTALL.md#enet-readings) shows the connected gateway’s IP when fresh readings are available. Otherwise it searches eligible networks, including supported private subnets. **Gateway found** alone means a candidate replied.
- **Windows installer.** [Uninstall SupraLink](docs/INSTALL.md#removing-supralink) backs up the dashboard and lets you keep your settings for the next Windows install.
- **Tuning.** [Optional controls](docs/TUNING.md) for MHD+, bootmod3 and MG Flasher are off by default. These controls can write to the vehicle. Compatibility remains unverified.
- **Diagnostics.** The [B58 catalog](#b58-diagnostic-catalog-and-windows-scanner) now includes 18 more requests and a searchable comparison of five parked scans.

## Does it fit my car?

<table>
<tr><th align="left" valign="top" width="24%">Car</th><td valign="top">Toyota GR Supra (J29) with the NBT Evo iDrive 6 head unit</td></tr>
<tr><th align="left" valign="top" width="24%">Display</th><td valign="top">1280 × 480 only. Both installers check the display size when available.</td></tr>
<tr><th align="left" valign="top" width="24%">iDrive software</th><td valign="top">Tested on <b>NBTevo_T24081I</b>. The installers accept other ID6 versions with the same display size. Compatibility still needs verification. Please <a href="https://github.com/kchan438/supralink/issues">tell us how it went</a>.</td></tr>
<tr><th align="left" valign="top" width="24%">Other apps</th><td valign="top">SupraLink has its own plugin folder, <code>SupraLink</code>, and its own connector, 130. BoostDeck and the other iDriveDeck apps stay installed beside it.</td></tr>
<tr><th align="left" valign="top" width="24%">State</th><td valign="top">The screenshots show the development build. Vehicle testing varies by feature. See <a href="#project-status">Project status</a>.</td></tr>
</table>

## The pages

Turn the iDrive controller, swipe across the gauges or tap a footer icon to move between the five driving pages.

| Page | What to look for |
| --- | --- |
| **Home** | The blue arc shows live boost. The yellow marker shows the peak. Check oil pressure, air and fluid temperatures, AFR, pedals and all four tires at a glance. |
| **Oil & Cooling** | Compare oil pressure with the minimum calculated from RPM and oil temperature. In the [example below](#fonts), 70.0 PSI is 10.2 PSI above that minimum. The right side shows coolant, radiator outlet temperature, fan request and turbo pump speed. |
| **Intake & Fuel** | Compare intake, outside and pre-throttle air temperatures. The fuel panel shows rail pressure against its target, measured lambda, fuel temperature and fuel remaining. Peak fuel flow covers only time spent on this page. |
| **Ignition** | Each bar compares a cylinder’s ignition angle with the median of all six. Live comparisons work at any RPM. Drive history and alerts require fresh readings at 3,000–7,000 RPM and at least 60% relative air filling. These thresholds are provisional. Angle differences alone cannot establish knock. |
| **G Meter** | The dot shows current acceleration over the area reached this drive. The lower panel pairs the last sustained turn’s minimum oil pressure with engine speed at that moment. |

### Optional pages

| Tuning options · experimental | Head unit stats |
| --- | --- |
| ![MHD+ tab with map, cooling and exhaust controls](docs/previews/tuning-options/mhd-fullscreen.png) | ![Head unit stats with CPU, memory, storage and network status](docs/screenshots/head-unit-stats.png) |
| **Options → Tuning options** adds one platform after G Meter. **Stock** keeps it hidden. A tap can write to the vehicle immediately. [Read the platform limits](docs/TUNING.md#platform-limits) before use. | **Options → Developers options → Show head unit stats** adds the last tab. It shows system resources, the diagnostic route and SupraLink’s own CPU and memory use. |

These two captures come from emulators. [See all three tuning previews](docs/previews/tuning-options/README.md).

## Fonts

On `main`, open **Options → Display → Fonts** and choose **Standard** (the default) or **GT7 Bold**. Return to the dashboard to see the change. Your choice survives restarts and upgrades. Both styles use the same gauges, limits and peak markers. The optional pages keep their own lettering.

Each pair shows the same simulated readings in SupraLink’s native fullscreen renderer. Open a screenshot at **1280 × 480** to compare the numerals and unit spacing.

<table>
<tr><th width="50%">Standard</th><th width="50%">GT7 Bold</th></tr>
<tr><th colspan="2">Home</th></tr>
<tr>
<td width="50%"><a href="docs/screenshots/home-standard.png"><img src="docs/screenshots/home-standard.png" alt="Home in Standard with 18.6 PSI boost and a 23.2 PSI peak"></a></td>
<td width="50%"><a href="docs/screenshots/home-gt7.png"><img src="docs/screenshots/home-gt7.png" alt="Home in GT7 Bold with 18.6 PSI boost and a 23.2 PSI peak"></a></td>
</tr>
<tr><th colspan="2">Oil &amp; Cooling</th></tr>
<tr>
<td width="50%"><a href="docs/screenshots/oil-and-cooling-standard.png"><img src="docs/screenshots/oil-and-cooling-standard.png" alt="Oil &amp; Cooling in Standard with 70.0 PSI oil pressure and a 10.2 PSI margin"></a></td>
<td width="50%"><a href="docs/screenshots/oil-and-cooling-gt7.png"><img src="docs/screenshots/oil-and-cooling-gt7.png" alt="Oil &amp; Cooling in GT7 Bold with 70.0 PSI oil pressure and a 10.2 PSI margin"></a></td>
</tr>
<tr><th colspan="2">Intake &amp; Fuel</th></tr>
<tr>
<td width="50%"><a href="docs/screenshots/intake-standard.png"><img src="docs/screenshots/intake-standard.png" alt="Intake &amp; Fuel in Standard with 1,450 PSI rail pressure against a 1,600 PSI target"></a></td>
<td width="50%"><a href="docs/screenshots/intake-gt7.png"><img src="docs/screenshots/intake-gt7.png" alt="Intake &amp; Fuel in GT7 Bold with 1,450 PSI rail pressure against a 1,600 PSI target"></a></td>
</tr>
<tr><th colspan="2">Ignition</th></tr>
<tr>
<td width="50%"><a href="docs/screenshots/ignition-standard.png"><img src="docs/screenshots/ignition-standard.png" alt="Ignition in Standard with cylinder 2 at 6.4 degrees below the median"></a></td>
<td width="50%"><a href="docs/screenshots/ignition-gt7.png"><img src="docs/screenshots/ignition-gt7.png" alt="Ignition in GT7 Bold with cylinder 2 at 6.4 degrees below the median"></a></td>
</tr>
<tr><th colspan="2">G Meter</th></tr>
<tr>
<td width="50%"><a href="docs/screenshots/g-meter-standard.png"><img src="docs/screenshots/g-meter-standard.png" alt="G Meter in Standard with 0.52 g combined and 38.6 PSI minimum oil pressure in the last turn"></a></td>
<td width="50%"><a href="docs/screenshots/g-meter-gt7.png"><img src="docs/screenshots/g-meter-gt7.png" alt="G Meter in GT7 Bold with 0.52 g combined and 38.6 PSI minimum oil pressure in the last turn"></a></td>
</tr>
</table>

## Built for the drive

**Warnings that wait for you.** Readings turn amber or red at limits you choose. A short red event, such as one cylinder pulling timing for a moment, stays marked above its footer tab until you open that page. You can keep your eyes on the road and check afterwards. With **Flash for red alerts** the shift strip on Home flashes red as well.

**Signal freshness.** By default, delayed readings show a STALE tag until they expire and change to `--`. Engine readings come over the car's MOST diagnostic tunnel first. When that is unavailable, SupraLink switches to Ethernet (ENET) and returns to MOST once it recovers. Tire pressures and temperatures fall back to the factory tire data when diagnostic readings go quiet.

**Drive peaks.** Small pointers mark drive peaks on the bars. **Options → Reset peak values** clears those peaks, the boost peak and the G Meter reach area. The last turn’s minimum oil pressure remains until the next sustained turn or an app restart.

**Dashboard polling.** The dashboard sends only diagnostic read requests. It reads what the open page shows, checks the warning values of the other pages in spare turns, and stops its diagnostic worker when the dashboard is hidden. While Head unit stats is open, the collector continues polling the previous page. The stats sampler uses local system readings.

## Install

Use the same installer for updates. A copy installed through NBTApps must be managed through NBTApps.

| | NBTApps, from your phone | Windows installer, from a laptop |
| --- | --- | --- |
| **You need** | An Android 13 phone or newer with the [NBTApps](https://nbtapps.com) app, and the NBTApps Agent 1.6.0 or later on the head unit | A Windows PC (x64 or ARM64), an ENET cable, [Bavarian SSH Client](https://ssh.bavarian-aa.uk/) and an authorized head-unit password or SSH key |
| **Connection** | Wireless | ENET cable to the car's OBD port |
| **Updates** | In the NBTApps app | Install a newer release over the old one. Your settings carry over. |
| **Removing** | In the NBTApps app | [Manual steps for beta.9](https://github.com/kchan438/supralink/blob/v0.1.0-beta.9/docs/INSTALL.md#removing-supralink) · [Uninstall option on `main`](docs/INSTALL.md#removing-supralink) |
| **Available** | Enable prereleases in the community catalogue. [Beta.8 was accepted](https://github.com/tom-pryor/nbtapps-packages/pull/87). Each new version needs separate approval. | [Setup EXE](https://github.com/kchan438/supralink/releases/download/v0.1.0-beta.9/SupraLink-v0.1.0-beta.9-Setup-Windows.exe) or [portable ZIP](https://github.com/kchan438/supralink/releases/download/v0.1.0-beta.9/SupraLink-v0.1.0-beta.9-T24081I-Installer-Windows.zip) |

**Update the Windows installer before installing a dashboard with swipe navigation.** Older installers omit the gesture widget. Use the matching setup EXE or [portable installer](docs/INSTALL.md#1-prepare-at-home). The app requires Microsoft Edge WebView2 Evergreen.

1. At home, download [SupraLink-v0.1.0-beta.9-Setup-Windows.exe](https://github.com/kchan438/supralink/releases/download/v0.1.0-beta.9/SupraLink-v0.1.0-beta.9-Setup-Windows.exe), run it, open **SupraLink Installer** online and confirm that beta.9 is selected and **Ready for offline use**. Also download [Bavarian SSH Client for Windows](https://ssh.bavarian-aa.uk/).
2. Park, wake iDrive and connect the ENET cable. In **Bavarian SSH Client**, leave **SSH IP** blank, choose **Enable SSH** and wait for confirmation. Repeat this step after an iDrive restart before checking or updating again.
3. Return to **SupraLink Installer** and choose **Check compatibility**. Verify the head-unit fingerprint and enter the head-unit password if prompted. Once the check passes, choose **Install SupraLink** and save the backup path.
4. Restart iDrive: hold the volume knob until the screen goes dark, about 30 to 45 seconds, then release it. Press the volume knob once, then wait for the animated Supra logo.
5. Open **My Vehicle → SupraLink**.

**With NBTApps**, pair your phone with the head unit, enable prereleases and select SupraLink in the community catalogue. Check the version before installing and wait for iDrive to restart.

Before you go to the car, **[read the beta.9 installation guide](https://github.com/kchan438/supralink/blob/v0.1.0-beta.9/docs/INSTALL.md)** and review the [parked compatibility check](windows/README.md#check-compatibility-before-installing). The guide covers what to prepare, each compatibility result, updating from older releases, removing SupraLink, going back to the previous version and what to do when something fails.

## Using SupraLink

Open **My Vehicle → SupraLink**.

- **Change pages** by turning the controller or tapping a footer icon. In either view, swipe left across the gauges to advance one page or right to go back. Swipes stop at Home and the last visible page.
- **Leave:** press **Back** to return to My Vehicle.
- **Settings:** press **OPTION** on the controller.
- **Quick taps:** tap the boost dial to set its peak to the current reading. Tap a temperature tile to switch its unit, or the tire panel to switch all four tire temperatures.

**Colors.** Blue is cold or below range, green is normal, amber is a caution and red is critical. A small bar above a footer icon means a warning occurred on that page since you last looked. An amber bar blinks while the condition lasts. A red bar blinks until you open the page.

**Options on `main`.** Look under **Display** for units, colors, peak markers and fonts. **Alerts and limits** contains warning limits, tire profiles and shift lights. To edit a value, select it, turn the controller to change it and press to save. **Back** leaves the saved value as it was.

| Option | What it does | Default |
| --- | --- | --- |
| **SupraLink on full screen** | Opens the dashboard without the iDrive frame from the next launch on. | Off |
| **Units** | Imperial (°F, PSI, lb/h and US gallons) or Metric (°C, bar, kg/h and litres). | Imperial |
| **Color coding → Colored values** | Colors readings by their warning limits. When off, the numbers are white, but bars and footer markers still warn. | On |
| **Color coding → Bar colors** | **All zones** lights the cold, normal and hot zones with a tick at the value. **Active zone** lights only the zone that holds the value. **Fill** fills the bar in the color of its zone. | All zones |
| **Peak markers** | A small pointer on each bar marks the peak of the drive. | On |
| **[Display → Fonts](#fonts)** | Choose Standard or GT7 Bold numerals for the five driving pages. The dashboard remembers your choice. | Standard |
| **Reset peak values** | Clears the drive peaks, the boost peak, the G meter area and the footer markers. | |
| **Warning limits** | Where oil, coolant, gearbox and intake temperatures, the oil pressure margin and the ignition deviation turn amber or red. **Restore defaults** brings back the starting values. | Oil 125 °C, coolant 115 °C, gearbox 120 °C, intake 50 °C and 65.6 °C, margin 5 PSI, ignition 3° and 6° |
| **Tire profile** | **Tire temperature** sets where Warm and Hot begin. **Tire pressure** sets front and rear ranges for cold and for warmed-up tires. | Warm from 95 °F, hot from 140 °F, pressure colors off |
| **Shift lights → RPM shift lights** | Shows the twelve-segment shift strip across the top of Home. | On |
| **Shift lights → Shift points** | **Lights from**, **Red from** and **Flash from**, in steps of 100 RPM. | 4,500, 6,200 and 6,500 RPM |
| **Shift lights → Flash for red alerts** | Flashes the strip red while a reading is red. | Off |
| **[Tuning options](docs/TUNING.md)** | Select MHD+, bootmod3 or MG Flasher for an already tuned vehicle. | Stock |
| **Developers options → Diagnostic connection** | **Auto** reads over MOST and falls back to ENET. **MOST only** and **ENET only** keep one route. | Auto |
| **Developers options → [Search for gateway](docs/INSTALL.md#enet-readings)** | Checks for a live ENET gateway before searching. MOST only keeps Ethernet off. | On demand |
| **Developers options → Show STALE** | Tags a held reading STALE until it expires. | On |
| **Developers options → Show head unit stats** | Adds Head unit stats as the last tab. | Off |

SupraLink keeps these settings in its plugin folder. The Windows installer carries them over to a new release.

## Project status

<table>
<tr><th align="left" valign="top" width="24%">Tested in the car</th><td valign="top">Beta.7 ran on a parked T24081I Supra with all five pages and live MOST and ENET readings. A later local Windows installer also installed successfully with all pages working, including Ignition. The selected dashboard version was not recorded.</td></tr>
<tr><th align="left" valign="top" width="24%">Tested on the host</th><td valign="top">Beta.9 passed host tests for grouped ignition readings, load filtering, gateway handoff and dashboard rendering. A simulated upgrade from beta.8 preserved the dashboard settings and backed up the previous files.</td></tr>
<tr><th align="left" valign="top" width="24%">Still to check in a car</th><td valign="top">The numbered beta.9 release, ignition thresholds under load, gateway handoff, swipe and controller navigation in both views, including both optional tabs, head-unit readings and load, fuel level and peak flow, shift points, G meter behavior and installation through NBTApps. See the <a href="native/supralink/README.md#t24081i-parked-display-check">test notes</a>.</td></tr>
<tr><th align="left" valign="top" width="24%">MOST follow-up</th><td valign="top">Beta.8 fixes gaps reproduced during page changes. The AFR dropout during revs reported in <a href="https://github.com/kchan438/supralink/issues/41">#41</a> still needs a parked check.</td></tr>
<tr><th align="left" valign="top" width="24%">Planned</th><td valign="top">Settings that survive reinstalls and a USB export (<a href="https://github.com/kchan438/supralink/issues/45">#45</a>), parked validation of tuning integrations (<a href="https://github.com/kchan438/supralink/issues/87">#87</a>) and a plain-language developer guide (<a href="https://github.com/kchan438/supralink/issues/47">#47</a>).</td></tr>
</table>

Release notes for each version are on the [Releases](https://github.com/kchan438/supralink/releases) page.

## B58 diagnostic catalog and Windows scanner

[Browse 596 DME requests and 600 measurements](docs/diagnostics/README.md) from five parked GR Supra scans. The catalog covers 561 enhanced B58 identifiers and 35 standard OBD PIDs. Across both dates, 447 requests returned data on MOST and 398 on HSFZ. All 18 additions from December 28 returned data on both routes.

[Search the CSV on GitHub](docs/diagnostics/idle-comparison.csv) by request, measurement or reply bytes. For scan filters and a raw-byte toggle, open the [offline HTML report](docs/diagnostics/idle-comparison.html), choose **Download raw file**, then open the saved file in your browser.

On Windows, use the [standard scanner](docs/SCANNER.md) for the original 578 requests or the [DME18 launcher](docs/SCANNER.md#18-request-follow-up) for the 18 additions. Both include an offline demo.

## Questions

<details>
<summary><b>Does SupraLink replace BoostDeck?</b></summary>
<br>

No. Since v0.1.0-beta.7, SupraLink has its own folder and connector and installs beside BoostDeck. Releases up to v0.1.0-beta.6 used BoostDeck's folder. If you still have one of those, the Windows installer moves it into its backup and keeps your settings. Reinstall BoostDeck with the iDriveDeck installer if you want it back.
</details>

<details>
<summary><b>Can SupraLink harm my car?</b></summary>
<br>

Normal dashboard telemetry is read-only. **Tuning controls can write vehicle settings.** Stock disables tuning communication. Selecting a platform changes the interface only. Review the [tuning controls and compatibility limits](docs/TUNING.md) before using them. Vehicle support is unverified.

The plugin runs inside the program that draws iDrive, so a fault can keep iDrive from starting properly. The Windows installer works in a reversible transaction and keeps the version it replaced. Keep its backup path, and read [going back to the previous version](docs/INSTALL.md#going-back-to-the-previous-version).
</details>

<details>
<summary><b>Can I use it while driving?</b></summary>
<br>

SupraLink is meant for quick glances, like the factory sport displays. Change settings, edit limits and test new releases only while parked.
</details>

<details>
<summary><b>Why does a reading show STALE or <code>--</code>?</b></summary>
<br>

STALE means SupraLink still shows the last good value, but no new one has arrived in time. `--` means there is no valid reading, because it expired or the car does not report it. A dash for a few seconds after opening a page is normal. If readings stay blank, see [troubleshooting](docs/INSTALL.md#troubleshooting).
</details>

<details>
<summary><b>Why is the G meter area empty?</b></summary>
<br>

SupraLink only subscribes to the car's acceleration while G Meter is on screen, so the area only grows while the page is open. **Reset peak values** and an iDrive restart clear it.
</details>

<details>
<summary><b>Will my settings survive an update?</b></summary>
<br>

Yes. The Windows installer copies units, colors, peak markers, warning limits, tire profiles, shift points and the developer settings into the new release. With the [Windows uninstall option on `main`](docs/INSTALL.md#removing-supralink), you can keep settings for the next Windows install or start with defaults. The recovery backup includes them either way. NBTApps keeps settings on an update and deletes them when you remove SupraLink.
</details>

<details>
<summary><b>Does it work in my BMW?</b></summary>
<br>

SupraLink was laid out for the Supra and reads the Supra's engine computer. The installers accept other NBT Evo iDrive 6 head units with a 1280 × 480 display. Check model and firmware compatibility before installing. The iDriveDeck apps support more cars.
</details>

## For developers

| Folder | What is in it |
| --- | --- |
| [`native/supralink`](native/supralink/README.md) | The plugin, the diagnostic worker, the artwork and menu generators, and their tests. Its README covers signals, timing, display behavior and fixtures. |
| [`installer`](installer) | The Windows installer in Go, the dashboard payload it installs and the firmware compatibility registry |
| [`windows`](windows/README.md) | The setup script and the installer's own guide |
| [`nbtapps`](nbtapps/README.md) | The NBTApps package: manifest, install and remove scripts, catalogue listing and release steps |
| [`tools`](tools) | Build, packaging and test scripts |
| [`docs`](docs) and [`knowledge`](knowledge/README.md) | Notes on MOST, telemetry and the UI, design plans, previews and the evidence index |

**Test on Linux.** Run `bash tools/test-host.sh` with GCC, G++, Python 3 with Pillow, zlib development files and loopback access. It builds the host worker and exercises failover, recovery, tires, replay, local CDS pedals and both dashboard renderers.

[Polling rates by dashboard page](docs/DASHBOARD_POLLING.md) lists the fixed targets, measured MOST reply gaps and freshness rules.

**Testing dashboard builds.** In the Windows installer, choose **Refresh releases**, select a published version and choose **Download for offline use**. To test a trusted dashboard ZIP from `tools/package-dashboard.py`, choose **Add local build…**. Check the selected build before installing. See the [Windows installation guide](docs/INSTALL.md#1-prepare-at-home) for startup and offline behavior.

**Build the vehicle binaries.** The local native build uses Ubuntu with Clang/LLD, Python with Pillow, a host C++ compiler and zlib development files. It runs the full-screen renderer and footer focus tests against the freshly generated atlas.

- To compile fresh vehicle binaries with Clang/LLD, set `STAGED_ROOT` to the staged T24081I runtime, and set `IDRIVE_QNX_CLANG` and `IDRIVE_QNX_LD` to the ARM-capable Clang and LLD executables. The recipe reads `local-inputs/libc-imports.S` and the five QNX startup objects in `local-inputs/crt/`. Run `bash tools/build-native.sh`, then `python3 tools/package-windows.py --payload build/native/SupraLink` for a local Windows ZIP. Framework libraries and QNX runtime inputs are local prerequisites and are not part of this repository.
- The QNX SDP 6.5 build is also available in `native/supralink/build.sh`. Stage `SupraLink.xml`, `SupraLink_ALL_Images.zip` and `SupraLink_ALL_Widgets.zip` under the output directory's `SupraLink/` folder and set `SUPRALINK_VEHICLE_GATEWAY=installer` for a vehicle worker. The compiler takes generated headers from the output directory first and uses the checked-in headers under `assets/generated/` for the remaining artwork and profiles.

After a native change, refresh the bundled payload from the same successful build. Copy `libSupraLink.so`, `supralink-collector-qnx` and their matching `SupraLink.manifest` from `build/native/SupraLink/` into `installer/payload/SupraLink/` and `build/native/native.sha256` into `installer/`. Packaging from either the default local build or the bundled dashboard checks the source, compiled artwork inputs and native binary fingerprints before creating the archive.

### Packaging a numbered release

For a dashboard-only release, run the first command and attach its ZIP to the matching GitHub release. To ship the desktop installer as well, use Go 1.27.3 or later in the 1.27 series and NSIS 3.11 or newer, cache the pinned Go modules with `go -C installer mod download`, and run both commands with the same tag and payload directory.

```powershell
python tools/package-dashboard.py --release v0.1.0-beta.6 --payload installer/payload/SupraLink
python tools/package-windows.py --release v0.1.0-beta.6 --payload installer/payload/SupraLink --setup
```

Release tags can be up to 32 characters. Replace the example tag with the version being published. The commands write the release-numbered files to `build/`. Each ZIP extracts into its own named folder. Local development builds can omit the tag.

The Windows packager verifies x64 and ARM64 executables and their embedded payloads. The setup EXE, portable EXEs, ZIPs and top-level ZIP folders all include the full release number.

**NBTApps.** `python3 tools/package-nbtapps.py --version VERSION --key KEY` runs the native build, then creates the signed package and its catalogue record. [nbtapps/README.md](nbtapps/README.md) has the release steps.

Please do not commit head unit firmware or files copied from a car. Tests use synthetic data only.

## Credits and license

Ajdin Hakic contributed the three tuning integrations, artwork and [original previews](docs/TUNING.md#source-and-credits) in [#58](https://github.com/kchan438/supralink/pull/58).

SupraLink builds on ID6 Apps and iDriveDeck. Some native components in this repository came from the iDriveDeck v0.7.18 Windows release. [NBTApps](https://github.com/tom-pryor/nbtapps) supports wireless installation of signed packages. See the [project license](LICENSE), the [upstream licenses](licenses/) and the [Windows third-party notices](windows/Licenses/).

SupraLink is an independent project. It is not affiliated with, endorsed by or supported by Toyota or BMW. Toyota, GR Supra, BMW and iDrive are trademarks of their owners and are named here only to say what SupraLink works with.
