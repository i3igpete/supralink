# How often each dashboard reading updates

The collector schedules work for the selected page. A target interval determines when a request is eligible to run. MOST sends one DME request at a time, so the number of other signals on the page and the duration of each exchange determine how often a value actually arrives.

## HSFZ Ignition

On ENET/HSFZ the optional six-cylinder group also requests RPM (`4807`) and relative air filling (`5813`) for visible and background sweeps. This adds four request bytes and seven reply bytes to each supported group without a separate polling turn. The visible page requests the combined group first, with a 20 ms target. The three engine timing values share a separate 100 ms request. A refusal or malformed response disables only that request shape. The collector can still use the six-angle group without load data, or individual reads if neither group works. A busy response or disconnect allows a later retry after 4 s, doubling up to 30 s on repeated failures. Three incomplete or overlong sweeps also trigger a retry delay. These private readings cannot refresh oil pressure pairing.

The 125 ms sweep limit and 250 ms comparison lifetime still apply. Three consecutive complete angle groups taking 40 ms or longer trigger one measured individual pass on that connection. If every angle is available and comparable individually and the group took at least 90% as long, subsequent foreground reads use individual requests in place of that group for this connection. The two cylinder request formats have separate cost checks. The timing group remains eligible independently. With Head unit stats over Ignition, timing reads pause. Background cylinder checks start at least one second apart and at least five times the previous pass cost apart, including a possible confirmation. Switching views clears pending confirmation while keeping accepted history.

**UNDER LOAD** enables drive minima and new deviation alerts at 3,000–7,000 RPM inclusive and at least 60% relative filling. **LIVE ONLY** keeps current comparisons and earlier history visible while inputs are missing, stale or outside the window. A large deviation requires two qualifying observations before it takes on a warning color or enters drive history. With stale labels enabled, expired comparisons show **STALE** while the angles remain available. Missing angles show **NO DATA**. The limits and extended group need B58 validation in [#68](https://github.com/kchan438/supralink/issues/68). The two transports use separate polling schedules.

## Fixed MOST polling

The collector uses [one set of targets](../native/supralink/dashboard.h) for every MOST connection. The individual gauge targets stay fixed. Visible Ignition gives priority to the six-cylinder group. All requests are sequential. The collector selects the next due request as soon as the previous exchange finishes. A 20 ms target cannot produce a 20 ms update when a single reply takes longer.

- **Overview** targets 20 ms for boost, RPM and oil pressure, and 50 ms for measured AFR. A group refreshes the three fastest gauges together after at most one intervening read when due. With individual reads, all three compete at 20 ms. After two intervening exchanges and 40 ms, RPM and boost get extra priority so oil pressure can still compete in the earlier slots. Pressure and AFR have reserved turns and gain priority over boost after a 1.5 s wait. The same fixed deadline gives slower readings room to update.
- **Oil & Cooling and G-meter** request pressure and RPM every 20 ms, together when supported. The collector requests coolant on entering Oil & Cooling so the shorter Overview deadline does not cause a gap.
- **Intake & Fuel** targets 33 ms for manifold pressure and 50 ms for boost, RPM, lambda, both rail pressures and fuel flow. It reserves turns for manifold, boost, RPM, lambda and rail pressures after seven exchanges with paired rails or eight with separate rails. After twelve exchanges, a due fuel-flow request takes priority over temperatures and background checks. These are limits on waiting for priority. The collector can read any due value sooner.
- **Ignition** starts with all six cylinders in one request. The next request reads output angle, actual angle and torque target together with RPM and relative air filling when supported. After startup, three cylinder requests precede each summary. If the third group contains a pending outlier, one extra cylinder request can confirm it before the summary. Confirmed outliers do not add turns. If temporary startup failures force individual reads, the visible page retries the cylinder group after a complete successful pass. A slow pass proves that the cylinders respond even if the first value has expired. It cannot create a comparison outside the 125 ms window. A timeout delays the probe by at least four seconds. Repeated failures increase the wait up to 30 seconds. A refused or malformed group stays disabled. Due drive-watch readings can still run before the summary.
- **Head unit stats** is an optional local page. It samples at entry, after 1 s and then every 2 s. The collector stays on the last telemetry page. When that page is Ignition, MOST skips the timing summary and checks the cylinders at most once a second. The RPM and filling check immediately before a grouped sweep counts toward the same time budget. The interval between starts is at least five times the cost of the previous group or full individual pass, including failed reads. Short events can be missed. See the [system, storage and network sources](../native/supralink/README.md).
- **Background warnings** use spare capacity for oil, coolant, radiator, transmission and intake temperatures and the oil pressure/RPM pair. On a busy MOST connection the scheduler offers a background turn every four seconds when foreground reservations and ongoing sweeps permit. Several hidden readings share that budget.

When changing telemetry pages on MOST, the collector keeps the request history for shared signals. A carried boost, RPM, oil pressure or AFR reading waiting at least 1.5 s gets priority for its first due refresh. Intake temperatures that are due on entry can run immediately, with their wait counted from entry. Returning to Overview gives shared temperatures a head start among slower gauges. A page change never extends a display deadline.

Except on Ignition, the collector starts with individual reads before trying a group. A rejected or malformed group, a busy route, or repeated missing values can trigger individual reads. A successful MOST group stays enabled regardless of its duration. See [group validation and transport recovery](../native/supralink/README.md).

## MOST Ignition load filter

[Parked B58 captures](diagnostics/idle-comparison.csv) show individual replies for RPM (`4807`, 0.5 RPM per count) and relative air filling (`5813`, 0.75% per count) on MOST and HSFZ. The regular background pressure/RPM pair is too infrequent for load transitions, and the accelerator cache has no sample timestamp. The provisional filter requires **3,000–7,000 RPM inclusive** and **at least 60% filling**. A missing, unavailable or late input stops new history and ignition warnings. The six angles, Now, Median and Spread retain their normal update rules.

Visible MOST adds four request bytes and seven response bytes per timing summary at the diagnostic payload level. The six-cylinder request and number of scheduled foreground exchanges stay the same. Each load reply has a 600 ms deadline. To record comparisons between two qualifying summaries, their spacing must fit the current window. It starts at 600 ms. The next window uses the last measured spacing plus 25% for a possible confirmation turn, bounded to 600–1,200 ms. A slow first interval teaches the next window without recording that interval. A gap over 1,200 ms resets the window. Each accepted comparison is within 600 ms of at least one qualifying summary. A refused extension falls back to the original shorter group with live readings only. Individual reads alone cannot establish load. A timeout, disconnect or three busy replies pause optional load requests for 4 seconds. Repeated failures extend this to 8, 16 and at most 30 seconds. The collector retries in a normal slot. Visible and hidden checks recover independently. See [collector behavior](../native/supralink/README.md).

Validate the extended MOST summary and hidden check and measure reply times in [vehicle benchmark #64](https://github.com/kchan438/supralink/issues/64). Compare synchronized B58 logs at idle, light cruise, increasing load and lift-off before treating the thresholds as calibrated. Parked captures establish neither group support nor the filling range during acceleration.

## Measured MOST reply gaps

Host simulations used a new connection per page, with all requests succeeding and a fixed cost per exchange. The grouped run charges one exchange for the whole group. The single run disables groups. Each page ran for one simulated hour. Median and maximum gaps exclude the first minute. These are collector measurements. Sensor sampling, variable tunnel latency and rendering add uncertainty in the car.

With 10 ms replies, median Overview boost, RPM and oil pressure gaps were 20 ms grouped and 30 ms individually. With 50 ms replies the worst grouped Oil & Cooling coolant gap fell from 8.35 s at `5522660` to 2.25 s. The worst grouped Intake air temperature gap fell from 3.6 s to 1.9 s at the same cost.

**Median reply gaps for the 50 ms AFR and fuel targets** (milliseconds)

| Signal | 5 ms grouped | 5 ms single | 10 ms grouped | 10 ms single |
|---|---:|---:|---:|---:|
| Overview AFR | 50 | 60 | 60 | 100 |
| Intake lambda | 50 | 50 | 70 | 80 |
| Actual and target rail pressure | 50 | 50 | 50 | 50 |
| Fuel mass flow | 50 | 50 | 70 | 80 |

**Worst steady-state Overview gap in milliseconds**

| Exchange | Grouped boost, RPM and pressure | Grouped mode AFR | Single RPM | Single boost | Single pressure | Single AFR |
|---:|---:|---:|---:|---:|---:|---:|
| 5 | 20 | 50 | 20 | 35 | 35 | 60 |
| 10 | 20 | 80 | 40 | 40 | 110 | 110 |
| 20 | 40 | 120 | 60 | 60 | 180 | 180 |
| 50 | 100 | 300 | 150 | 150 | 450 | 450 |
| 100 | 200 | 600 | 300 | 300 | 900 | 900 |
| 150 | 300 | 900 | 450 | 450 | 1350 | 1350 |
| 200 | 400 | 1200 | 600 | 600 | 1800 | 1800 |
| 300 | 600 | 1800 | 900 | 1800 | 1800 | 1800 |

At 300 ms per exchange, the previous scheduler at `3acb99b` had a worst grouped Overview gap of 1.8 s for boost, RPM and pressure. Its single reads reached 6.3 s for pressure and AFR. The single-read tradeoff is slower boost (0.9 to 1.8 s) and longer waits for temperatures. At 20 ms per exchange the worst grouped gap fell from 80 to 40 ms. With the faster AFR target the median grouped gap at that exchange cost is 40 ms.

**All pages at 300 ms per exchange** (median / maximum in seconds)

| Page | Signal | DME DID | Target ms (Hz) | Grouped | Single |
|---|---|---|---|---|---|
| Overview | Boost | 4205 | 20 (50) | 0.6 / 0.6 | 1.8 / 1.8 |
| Overview | RPM and shift lights | 4807 | 20 (50) | 0.6 / 0.6 | 0.9 / 0.9 |
| Overview | Oil pressure | 4436 | 20 (50) | 0.6 / 0.6 | 1.8 / 1.8 |
| Overview | Measured AFR | 5889 | 50 (20) | 1.8 / 1.8 | 1.8 / 1.8 |
| Overview | Intake, oil, coolant, transmission | 580F, 4402, 4300, 4650 | 1000 (1) | 4.8 / 5.4 | 10.8 / 12.6 |
| Overview | Outside air | 5512 | 2000 (0.5) | 5.4 / 6.0 | 10.8 / 12.6 |
| Oil & Cooling | RPM | 4807 | 20 (50) | 0.6 / 0.6 | 0.9 / 0.9 |
| Oil & Cooling | Oil pressure | 4436 | 20 (50) | 0.6 / 0.6 | 1.8 / 1.8 |
| Oil & Cooling | Oil temperature | 4402 | 1000 (1) | 4.2 / 4.2 | 3.6 / 3.6 |
| Oil & Cooling | Coolant, radiator, fan request, pump target, pump speed and current | 4300, 5890, 5593, 5910, 40E6 (shared feedback) | 2000 (0.5) | 4.2 / 4.2 | 4.5 / 4.5 |
| Intake & Fuel | Manifold pressure | 4A2D | 33 (30.3) | 2.1 / 2.1 | 2.4 / 2.4 |
| Intake & Fuel | Boost and RPM | 4205, 4807 | 50 (20) | 2.1 / 2.1 | 2.4 / 2.4 |
| Intake & Fuel | Lambda | 5889 | 50 (20) | 2.1 / 2.1 | 2.4 / 2.4 |
| Intake & Fuel | Actual and target rail pressure | 5658, 56C1 | 50 (20) | 2.1 / 2.1 | 2.4 / 2.4 |
| Intake & Fuel | Fuel mass flow | 4521 | 50 (20) | 4.2 / 4.2 | 4.8 / 4.8 |
| Intake & Fuel | Intake air | 580F | 1000 (1) | 8.4 / 8.4 | 9.6 / 9.6 |
| Intake & Fuel | Outside and pre-throttle air | 5512, 59D4 | 2000 (0.5) | 8.4 / 8.4 | 9.6 / 9.6 |
| Intake & Fuel | Fuel temperature | 4AD5 | 2500 (0.4) | 8.4 / 8.4 | 9.6 / 9.6 |
| Ignition | Cylinders 1–6 | 4A49, 4A4A, 4A4C, 4A4D, 4A4E, 4A4F | 20 (50) | 0.3 / 1.2 | 3.0 / 3.3 |
| Ignition | Output, actual and target angles | 5624, 59FA, 59FD | 100 (10) | 1.2 / 1.8 | 3.0 / 3.3 |
| G-meter | RPM and pressure | 4807, 4436 | 20 (50) | 0.3 / 0.6 | 0.6 / 0.9 |

At 60 ms per simulated exchange, the first cylinder group completed at 60 ms and the summary at 120 ms. Cylinder gaps had a median of 60 ms and a maximum of 240 ms. Summary gaps had a median of 240 ms and a maximum of 360 ms. These figures include background work with successful replies. Vehicle timing remains unverified. The individual targets above apply to fallback on Ignition.

Run on Linux with Python 3 and C/C++ compilers. The CSV includes time to first reply, median, maximum and mean frequency for each signal. The host suite checks exact request intervals in the dashboard unit test and measures delivery at all eight exchange costs. It also replays page changes against a 33 ms display timer at 10–300 ms per exchange. The 1,936 switches include the first busy rounds at 200 and 300 ms, when consecutive pages can otherwise defer the same gauge past expiry.

```sh
python3 native/supralink/test_most_cadence.py --reply-ms 5
python3 native/supralink/test_most_cadence.py --reply-ms 300
python3 native/supralink/test_most_cadence.py --reply-ms 300 --single-only
```

ENET has its own [page targets](../native/supralink/dashboard.h). See the [ENET comparison](../native/supralink/README.md) for measured HSFZ latency.

## Other sources and display freshness

- Overview accelerator and brake use local CDS change subscriptions with a requested 50 ms interval. On MOST the local Vehicle reader requests tire pressure and temperature for all four corners once a second. Cached factory readings expire after 3.5 s. On ENET, eligible DSC wheel readings take precedence.
- Fuel remaining uses local CDS `sensors.fuel` with a 1000 ms subscription. After 20 quiet seconds it resubscribes and allows 10 seconds for a response. Peak fuel flow uses valid samples while Intake is active. The rail difference requires two fresh readings sampled within 750 ms of one another and expires 2.5 seconds after the older sample. The display accepts new rail samples immediately. Only the freshness calculation uses a minimum period of 1.5 seconds on MOST and 500 ms on ENET.
- G-meter lateral and longitudinal acceleration use a 50 ms CDS subscription. The G trace, directional peaks and turn oil-pressure summary are computed locally. A valid turn summary requires sufficient pressure coverage and an eligible RPM reading.
- Shift lights use fresh RPM. Boost peaks, pressure floor and margin, coolant-to-radiator and intake-to-outside temperature deltas, and drive peaks reuse their inputs. They require no extra diagnostic exchange.
- Individual ignition angles can update independently. Individual sweeps must finish within 125 ms and expire after 250 ms. A validated six-angle MOST reply uses a shared receipt timestamp and its visible comparison lasts for two estimated rotations, bounded to 250–2,000 ms. A successful cylinder update allows until the next scheduled group before marking it overdue. Failed reads still mark the value stale immediately. On MOST, **Now** marks held angles **STALE** after comparison expiry when stale labels are enabled. **NO DATA** indicates missing angles. The median row shows **AWAITING SWEEP** while raw angles are available and no usable comparison exists. Staggered angles during a rev can differ simply because they were sampled at different points in the rev.
- A failed scalar read marks the previous successful reading STALE. An overdue successful reading is also marked STALE. Before a channel has a measured cadence, Overview uses adjacent MOST replies to estimate how long its first polling round will take. Oil & Cooling, Intake temperatures and fuel flow also allow time for the first round. These display estimates never change polling. The minimum overdue threshold is 250 ms. When successful reads repeatedly arrive more slowly, the deadline uses 1.5 observed periods plus 250 ms. RPM retains a 1 s stale cap. For the Overview trio the display budgets two exchanges after a successful group. Separate boost and pressure reads allow nine exchanges. Boost and pressure have a stale cap of 1–2.25 s. For example, after repeated 600 ms grouped updates with 300 ms exchanges, a stopped stream marks boost and pressure STALE after 1.15 s. RPM, boost and pressure all expire to dashes at 2.5 s. The other scalars expire after three periods with a 2.5 s floor, using the longest of their base, requested and observed periods. A turbo pump feedback byte of FF explicitly clears current.
- Scalar age starts when a valid reply is received. A shared, unexpired value can carry across page changes on the same live link, retaining its timestamp, existing stale indication and expiry until another valid read. A shared request finishing during a page change can update the displayed value or mark it stale. A new source or link clears those readings. Measurements may initially go stale or expire while their real cadence is being learned. Increasing the hold time cannot recover missing samples.
