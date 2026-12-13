# How often each dashboard reading updates

The collector schedules work for the selected page. A target interval determines when a request is eligible to run. MOST sends one DME request at a time, so the number of other signals on the page and the duration of each exchange determine how often a value actually arrives.

## What gets the next turn

On MOST the collector measures completed exchanges, excluding idle time. Each new duration gets one quarter of the weight. The collector starts with individual reads and tries validated groups for Overview boost/RPM/oil pressure, Oil and G-meter RPM/pressure, and Intake rail pressures. Ignition streams cylinders in order. Expensive, malformed or unavailable groups can fall back to individual reads. See [group validation and transport recovery](../native/supralink/README.md).

- A due Overview group gets a turn after at most one intervening read. Oil and G-meter use the same rule for their RPM/pressure pair.
- With separate Overview reads, due RPM gets a turn after two intervening reads. When nine exchanges fit within 1.5 seconds, boost gets the same priority. That leaves room for pressure, AFR and a slower reading in nine exchanges. On slower links the budget shifts to two RPM turns and one each for boost, pressure, AFR and slower readings in six exchanges.
- Intake keeps the normal targets for manifold pressure, boost, RPM, lambda, flow and both rails at every speed. When two exchanges fit in 33 ms, a due manifold read can claim alternate turns. Under load, manifold, boost, RPM, lambda and rail requests gain priority after seven exchanges with paired rails or eight with separate rails. This leaves two turns for fuel flow, temperatures and background checks.
- Above a 33 ms average, Oil stretches cooling targets from 2 to 8 seconds and Intake triples temperature intervals. Oil temperature keeps its 1 second target. The first coolant read on entering Oil is due immediately so the previous page's shorter expiry does not cause a gap.
- Hidden oil, coolant, radiator, transmission and intake temperatures and the oil pressure/RPM pair use spare turns. A busy MOST connection offers a background turn every four seconds when foreground reservations and ignition sweeps permit. Several hidden readings can share that budget.

## Measured MOST reply gaps

Host simulations used a new connection per page, with all requests succeeding and a fixed cost per exchange. The grouped run charges one exchange for the whole group. The single run disables groups. Each page ran for one simulated hour. Median and maximum gaps exclude the first minute. These are collector measurements. Sensor sampling, variable tunnel latency and rendering add uncertainty in the car.

**Worst steady-state Overview gap in milliseconds**

| Exchange | Grouped boost, RPM and pressure | Grouped mode AFR | Single RPM | Single boost | Single pressure | Single AFR |
|---:|---:|---:|---:|---:|---:|---:|
| 20 | 40 | 280 | 60 | 60 | 280 | 300 |
| 50 | 100 | 350 | 150 | 150 | 450 | 450 |
| 100 | 200 | 600 | 300 | 300 | 900 | 900 |
| 150 | 300 | 900 | 450 | 450 | 1350 | 1350 |
| 200 | 400 | 1200 | 600 | 1200 | 1200 | 1200 |
| 300 | 600 | 1800 | 900 | 1800 | 1800 | 1800 |

At 300 ms per exchange, the previous scheduler at `3acb99b` had a worst grouped Overview gap of 1.8 s for boost, RPM and pressure. Its single reads reached 6.3 s for pressure and AFR. The single-read tradeoff is slower boost (0.9 to 1.8 s) and longer waits for temperatures. At 20 ms per exchange the worst grouped gap fell from 80 to 40 ms. The typical grouped gap stayed at 20 ms.

**All pages at 300 ms per exchange** (median / maximum in seconds)

| Page | Signal | DME DID | Target ms (Hz) | Grouped | Single |
|---|---|---|---|---|---|
| Overview | Boost | 4205 | 20 (50) grouped, 40 (25) single | 0.6 / 0.6 | 1.8 / 1.8 |
| Overview | RPM and shift lights | 4807 | 20 (50) grouped, 40 (25) single | 0.6 / 0.6 | 0.9 / 0.9 |
| Overview | Oil pressure | 4436 | 20 (50) grouped, 40 (25) single | 0.6 / 0.6 | 1.8 / 1.8 |
| Overview | Measured AFR | 5889 | 250 (4) | 1.8 / 1.8 | 1.8 / 1.8 |
| Overview | Intake, oil, coolant, transmission | 580F, 4402, 4300, 4650 | 1000 (1) each | 4.8 / 5.4 | 10.8 / 12.6 |
| Overview | Outside air | 5512 | 2000 (0.5) | 5.4 / 6.0 | 10.8 / 12.6 |
| Oil & Cooling | RPM | 4807 | 20 (50) | 0.6 / 0.6 | 0.9 / 0.9 |
| Oil & Cooling | Oil pressure | 4436 | Shares RPM or 50 (20) | 0.6 / 0.6 | 0.9 / 1.8 |
| Oil & Cooling | Oil temperature | 4402 | 1000 (1) | 1.5 / 2.4 | 2.1 / 2.7 |
| Oil & Cooling | Coolant, radiator, fan request, pump target, pump speed and current | 4300, 5890, 5593, 5910, 40E6 (shared feedback) | 8000 (0.125) | 8.7 / 8.7 | 9.0 / 9.6 |
| Intake & Fuel | Manifold pressure | 4A2D | 33 (30.3) | 2.1 / 2.1 | 2.4 / 2.4 |
| Intake & Fuel | Boost and RPM | 4205, 4807 | 100 (10) each | 2.1 / 2.1 | 2.4 / 2.4 |
| Intake & Fuel | Lambda, actual and target rail pressure | 5889, 5658, 56C1 | 250 (4) each | 2.1 / 2.1 | 2.4 / 2.4 |
| Intake & Fuel | Fuel mass flow | 4521 | 1000 (1) | 4.2 / 6.0 | 4.8 / 7.2 |
| Intake & Fuel | Intake air | 580F | 3000 (0.33) | 5.4 / 7.8 | 6.6 / 7.8 |
| Intake & Fuel | Outside and pre-throttle air | 5512, 59D4 | 6000 (0.17) each | 8.4 / 10.5 | 10.2 / 12.0 |
| Intake & Fuel | Fuel temperature | 4AD5 | 7500 (0.13) | 12.6 / 12.6 | 10.2 / 12.3 |
| Ignition | Cylinders 1–6 | 4A49, 4A4A, 4A4C, 4A4D, 4A4E, 4A4F | 20 (50) each | 3.0 / 3.3 | 3.0 / 3.3 |
| Ignition | Output, actual and target angles | 5624, 59FA, 59FD | 100 (10) each | 3.0 / 3.3 | 3.0 / 3.3 |
| G-meter | RPM and pressure | 4807, 4436 | 20 (50), pressure shares RPM or 50 (20) | 0.3 / 0.6 | 0.6 / 0.9 |

Run on Linux with Python 3 and C/C++ compilers. The CSV includes time to first reply, median, maximum and mean frequency for each signal. The host suite also replays page changes against a 33 ms display timer at all six costs above.

```sh
python3 native/supralink/test_most_cadence.py --reply-ms 300
python3 native/supralink/test_most_cadence.py --reply-ms 300 --single-only
```

ENET and responsive MOST use the [normal page targets](../native/supralink/dashboard.h). See the [ENET comparison](../native/supralink/README.md) for measured HSFZ latency.

## Other sources and display freshness

- Overview accelerator and brake use local CDS change subscriptions with a requested 50 ms interval. On MOST the local Vehicle reader requests tire pressure and temperature for all four corners once a second. Cached factory readings expire after 3.5 s. On ENET, eligible DSC wheel readings take precedence.
- Fuel remaining uses local CDS `sensors.fuel` with a 1000 ms subscription. After 20 quiet seconds it resubscribes and allows 10 seconds for a response. Peak fuel flow uses valid samples while Intake is active. The rail difference requires two fresh readings sampled within 750 ms of one another and expires 2.5 seconds after the older sample. The rail display uses a minimum period of 1.5 seconds on MOST and 500 ms on ENET. Fuel flow keeps a minimum display period of 3 seconds on slow MOST.
- G-meter lateral and longitudinal acceleration use a 50 ms CDS subscription. The G trace, directional peaks and turn oil-pressure summary are computed locally. A valid turn summary requires sufficient pressure coverage and an eligible RPM reading.
- Shift lights use fresh RPM. Boost peaks, pressure floor and margin, coolant-to-radiator and intake-to-outside temperature deltas, and drive peaks reuse their inputs. They require no extra diagnostic exchange.
- Individual ignition angles can update independently. The deviation bars compare six readings from a sweep completed within 125 ms. A comparison expires after 250 ms. The median row shows **AWAITING SWEEP** while raw angles are available and no usable comparison exists. Staggered angles during a rev can differ simply because they were sampled at different points in the rev.
- A failed scalar read marks the previous successful reading STALE. An overdue successful reading is also marked STALE. Before a channel has a measured cadence, Overview uses adjacent MOST replies to estimate how long its first polling round will take. Oil temperature on Oil & Cooling also allows time for the first round of cooling probes. The minimum overdue threshold is 250 ms. When successful reads repeatedly arrive more slowly, the deadline uses 1.5 observed periods plus 250 ms. RPM retains a 1 s stale cap. Boost and pressure allow the estimated six or nine MOST exchanges plus 250 ms, with a cap between 1 and 2.25 s. RPM, boost and pressure all expire to dashes at 2.5 s. The other scalars expire after three periods with a 2.5 s floor, using the longest of their base, requested and observed periods. A turbo pump feedback byte of FF explicitly clears current.
- Scalar age starts when a valid reply is received. A shared, unexpired value can carry across page changes on the same live link, retaining its timestamp, existing stale indication and expiry until another valid read. A shared request finishing during a page change can update the displayed value or mark it stale. A new source or link clears those readings. Measurements may initially go stale or expire while their real cadence is being learned. Increasing the hold time cannot recover missing samples.
