# Trackday gauge readability: design guidance and concepts

This document turns the available human-factors evidence into design guidance
for SupraLink's five standard dashboard pages. It accompanies the
[interactive 1280 × 480 concept deck](previews/trackday-gauges.html). The
mockups are design studies, not production artwork, a safety certification, or
evidence of on-car validation.

## Design intent

Let a driver recognize the important state with a brief glance, without needing
to decode a decorative dial or hunt among competing values. Match each graphic
to its question:

- **Exact value:** show a large number and its unit.
- **Trend, range, or threshold:** pair it with one simple bar or semicircular
  scale. The graphic should add a quick sense of position or direction, not
  repeat the number with a second competing pointer.
- **Comparison:** align values on the same scale and baseline. Use a shared
  zero when showing signed deviation or direction.
- **Warning:** make the affected reading and its limit immediately apparent;
  do not make the driver infer urgency from color alone.

The proposed default is a restrained hybrid: a prominent number plus one
supporting progress bar or semicircle where range context matters. Prefer the
horizontal bar where it fits the page and task; use a semicircle when its
spatial footprint and visual hierarchy are useful. Avoid full circular dials
as a default for values that require quick estimation.

## Evidence and how far it applies

**Liu and Shen (2025)** compared horizontal bars, vertical bars, circles, and
semicircles, plus progress-bar and pointer indicators, in a timed numerical
reading task. Their 30 participants were postgraduate students aged 22–25;
they read static graphics on a laptop after 2- or 4-second presentations.
Semicircles and horizontal bars had the best overall performance; circles
were slowest and least accurate. Under the 2-second condition, semicircles
and horizontal bars were not significantly different. A progress bar reduced
reading error relative to a pointer alone; adding a pointer to the progress bar
did not improve accuracy further. Coarser tick spacing (10 rather than 5 or 2
units) improved response time without a reported accuracy benefit.

This supports choosing a semicircle or horizontal bar over a circular dial for
fast chart reading, but does not prove which will work best on a moving car's
head unit. The experiment did not involve actual driving, dynamic telemetry,
changing illumination, vehicle vibration, glance behavior, color coding, or a
separate digital-value-plus-gauge condition. Its progress bar is not evidence
that adding a second pointer or extra numeric label always helps. The article's
abstract and result tables also contain inconsistencies with some of its
discussion text; treat precise claims about accuracy and scale precision
cautiously.

The **NHTSA Human Factors Design Guidance for Driver-Vehicle Interfaces**
(DOT HS 812 360, 2016) recommends choosing a display form that fits the
information and use. It discusses analog/graded displays for continuous
information and trends, and digital readouts for specific values; its
examples do not establish a universal gauge shape. It recommends simple,
legible displays, careful glance demand, and treating color as supplementary
to other cues. Its guidance recommends no more than four color codes and
conventional meanings when color is used (red/danger, yellow/caution,
green/normal). It is guidance, not a compliance standard.

**Scope note:** The character and symbol sizing guidance in §6 below refers to
MIL-STD-1472H §§5.17.18.2 and 5.17.18.6. Other instrument-display provisions
have not been reviewed, and this is not a compliance assessment. Review the
applicable clauses in the controlling edition before claiming conformance.

## Recommendations for SupraLink

### 1. Keep a stable information hierarchy

- Reserve the strongest visual emphasis for the values most useful on that
  page. On Overview, keep RPM/shift state and boost prominent; show oil
  pressure, key temperatures, and tire state without giving every tile equal
  weight.
- Keep related values together: a value, unit, range graphic, and any relevant
  threshold should form one group. Put supporting values (such as fan request
  and pump current) below or beside the primary engine-health readings.
- Preserve familiar units, page names, controller/swipe navigation, and
  current warning settings. Do not silently change telemetry meaning or
  source freshness in a visual redesign.
- Avoid visual embellishment that does not carry information: repeated
  borders, unnecessary ticks, decorative gradients, and multiple competing
  indicators.

### 2. Make the numerical readout unambiguous

- Use a large, high-contrast value with its unit adjacent. Keep decimal
  precision proportional to the sensor's real resolution and the decision the
  driver needs to make.
- Use the bar or arc for approximate position and zone recognition; use the
  number for the exact value. These are complementary encodings, not a
  substitute for legible text.
- Label scale endpoints and only the intermediate references that affect
  interpretation (for example zero, a configured warning limit, or an
  operating target). Avoid dense, fine-grained tick marks.
- Keep a consistent mapping: greater values move in the same direction across
  pages, and signed quantities have a clearly marked zero.

### 3. Use warnings selectively and redundantly

- Use neutral text and a restrained accent in normal operation. Reserve amber
  for caution and red for critical conditions, following the configured
  limits and conventional meanings.
- Pair a warning color with a text label, symbol, position, or distinct shape;
  never rely on color alone. Keep the displayed threshold or comparison
  visible when it helps explain why a value is highlighted.
- Do not make all normal values bright or all bars multi-colored. A limited
  palette preserves warning salience and is more robust to color-vision
  differences and changing lighting.
- Keep flashing or animation for urgent, actionable conditions. Do not animate
  ordinary telemetry.

### 4. Treat stale and unavailable data as different states

- A stale sample may remain visible only if it is unmistakably tagged
  **STALE**; retain its last good value without implying it is live.
- An unavailable or invalid sample should show `--` with a **NO DATA** or
  equivalent label. Never turn missing data into zero, an empty-looking
  normal bar, or a healthy green state.
- Do not let a stale or unavailable value inherit the normal-value color.
  Keep alert state, sample age, and the value's validity visually distinct.
- Test a single failed channel as well as a whole-link failure. The rest of the
  page should remain readable without disguising which signals are missing.

### 5. Fit the real display and glance use

- Design and inspect at the actual 1280 × 480 content size, not only scaled
  desktop previews. Prefer fewer, larger labels to fine text and cramped
  legends.
- Check wide and narrow values, both unit systems, warning limits, stale and
  unavailable samples, day/night brightness, glare, and the native page
  transitions.
- A 2-second chart presentation in Liu and Shen is an experimental condition,
  not a recommended glance duration or a pass/fail threshold. Evaluate actual
  glance demand in a representative simulator or parked-car usability study;
  do not claim safe driving performance from these mockups.
- Gather feedback from drivers with varied ages and visual abilities. Measure
  correct recognition as well as response time and whether the gauge draws
  attention away from driving.

### 6. Check clutter at the driver's viewing distance

Clutter is not simply “too many gauges.” It is information or decoration that
competes with the task, obscures relationships, or forces extra visual search.
Keep a page's primary decisions obvious, group related values, and remove
duplicate encodings unless the second encoding answers a different question.
A digital value plus a scale can be useful; a number, arc, pointer, dense tick
marks, extra peak marker, and repeated limit labels for the same value may be
unnecessary.

MIL-STD-1472H §5.17.18.2 specifies that alphanumeric characters and pictorial
symbols, measured at the greatest anticipated viewing distance, **shall**
subtend at least 2.9 mrad (10 arcmin) and **should** subtend at least 4.5 mrad
(about 15.5 arcmin). Section 5.17.18.6 applies the 2.9 mrad minimum to text or
graphics embedded in a symbol. These are character/symbol height criteria;
they do **not** specify a minimum gauge diameter, card size, or number of
gauges. Treat the “should” dimension as a preferred design target, not the
mandatory minimum. Verify the applicable standard clauses against the edition
and amendment actually being used before claiming compliance.

For the Supra's commonly described 8.8-inch, 1280 × 480 widescreen, the
nominal pixel density is about **155.3 PPI** (pixel pitch about **0.164 mm**).
Assuming the full active area follows the 8:3 pixel aspect ratio, that is
approximately **8.24 × 3.09 inches** (209 × 78 mm) diagonally spanning 8.8
inches. This gives a first-pass estimate for *actual visible character or
symbol height*:

| Assumed eye-to-display distance | 2.9 mrad minimum | 4.5 mrad preferred |
| --- | ---: | ---: |
| 600 mm | 1.74 mm · 11 px | 2.70 mm · 17 px |
| 700 mm | 2.03 mm · 13 px | 3.15 mm · 20 px |
| 800 mm | 2.32 mm · 15 px | 3.60 mm · 23 px |

Calculation: `height = 2 × distance × tan(angle / 2)`; convert millimetres to
pixels using the nominal pixel pitch and round up. Use the **actual glyph
height** (for example, capital-letter height), not the CSS/font-size setting
or the full line box. The 600–800 mm distances are provisional assumptions,
not measurements from a Supra driver's eye point. Until measured, 700 mm is a
reasonable working case and 800 mm a useful conservative check. These
dimensions are estimates: the 8.8-inch diagonal and resolution are published
project specifications, not a measurement of every car's active panel, and
viewing distance varies with seat and posture. At 800 mm, use at least 15 px
glyph height as the calculated minimum and about 23 px as the preferred
target; measure the installed unit from the driver's normal eye point and
check the rendered output at native scale.

The result is not a universal “minimum gauge size.” The bar or arc must also
be long enough to distinguish meaningful positions and threshold regions;
the supplied visual-reading study does not give a vehicle-specific pixel
minimum for those. Use fewer, larger scale marks where possible, then test
recognition with real drivers under representative lighting and vibration.
The 2020 base model's 6.5-inch, 800 × 480 unit is a different display, about
**143.5 PPI** by the same nominal calculation. At 700 mm, the corresponding
minimum/preferred glyph heights are 12/18 px; at 800 mm they are 14/21 px.
Confirm the installed unit and do not apply the 8.8-inch PPI figure to it.

## Concept-deck changes

The mockups retain the existing five pages and their data roles, but shift
their visual hierarchy:

| Existing page | Concept direction |
| --- | --- |
| Overview | Keep the boost semicircle; make RPM and the shift range prominent; replace skinny pedal indicators with labeled horizontal bars; give oil pressure and key temperatures clear number-plus-range cards; retain a compact four-wheel summary. |
| Oil & Cooling | Separate oil and cooling into clear groups. Enlarge pressure and temperature values, simplify bars, and make minimum/target markers explicit. Keep pump and fan values secondary. |
| Intake & Fuel | Use a consistent two-by-two grid for the primary air/fuel values. Pair each number with a sparse scale; show rail target distinctly from actual pressure. |
| Ignition | Arrange six cylinders as aligned comparison cards around a shared zero. Show angle and deviation separately, and preserve the note that reported crank angles are not knock-retard measurements. |
| G Meter | Decide whether the page is for track coaching or engine-health monitoring. If retaining a live force plot, use it to show the paired lateral/longitudinal vector and remove the duplicate per-axis bars; otherwise use signed per-axis bars and omit the plot. Keep the turn oil-pressure minimum only if it remains the page's primary actionable engine-health measure. |

The deck includes **Normal**, **Caution**, **Stale**, and **No data** examples.
They are illustrative states, not claims about live telemetry or final warning
thresholds.

## Trackday mockup behavior and signal-semantics review

Reviewed the interactive deck at its 1280 × 480 viewBox and exercised all five
pages with each sample-state selector option on 2026-12-26. This is a code and
mockup review only; it does not validate the displayed values against a car.

### Fix internal consistency before using the mockup to choose behavior

- **G vector and combined G disagree in the caution sample.** The vector changes
  to −1.50 g lateral and −0.04 g longitudinal, but the combined value stays at
  0.90 g and the peak caption stays at 0.90 g. The resultant of those two
  components is `sqrt(1.50² + 0.04²) ≈ 1.50 g`, not 0.90 g. Derive the
  resultant and any live/peak captions from the same paired sample, or mark
  dependent values unavailable when an axis is missing. The normal 0.90 g
  resultant is consistent with −0.90 and −0.04 g after rounding.
- **The ignition caution example changes only one side of a comparison.** It
  changes cylinder 1's deviation from −0.5° to +5.2° while leaving its reported
  angle at 10.2° and the other five angles unchanged. Those angles have a
  median of 10.7°, so cylinder 1 remains −0.5° from the median; the shown
  +5.2° cannot result from the displayed values. Generate the raw angle set,
  median, and deviations together for each sample state. For example, changing
  cylinder 1 to 15.9° while the other five remain unchanged gives a median of
  10.9° and a +5.0° deviation (or choose a coherent set for the intended
  threshold).
- **The G Meter is only partly state-driven.** Its caution sample changes the
  lateral number and dot, but the longitudinal reading, oil-in-corners value,
  and peak caption remain fixed synthetic values. With the lateral input
  missing, the plot correctly removes the paired dot and the lateral number
  becomes `--`, but the combined number remains 0.90 g even though it depends
  on both axes. Keep the example's independent channels if that is intentional,
  but label which depend on both axes and calculate or invalidate those
  derived outputs accordingly.
- **The plotted longitudinal direction is inverted from the deck's documented
  convention.** The mockup places BRAKE above center and ACCEL below, but uses
  `doty = cy - longitudinal * scale`: positive longitudinal values move the
  dot upward into BRAKE and negative values downward into ACCEL. The existing
  G-meter preview and design notes define forward acceleration as positive and
  below center, with braking negative and above center. After verifying the
  target vehicle's CDS sign, either use `cy + longitudinal * scale` or
  deliberately reverse and relabel the values and both visual encodings
  together. The near-zero normal sample hides this error.
- **Stale and unavailable ignition states need more precise wording.** In the
  stale example the top badge identifies cylinder 1 as last-good, but its
  deviation still renders in the normal blue style. In the no-data example the
  reported angle remains visible while its deviation becomes `--`; the badge
  says `NO DATA · CYL 1`, which can imply the angle itself is missing. Use a
  local stale treatment and distinguish “angle unavailable” from “comparison
  not currently valid” (for example, `AWAITING COMPARISON`). The other pages
  make their selected stale value less prominent, but a page-level badge is
  still separated from the actual value; test whether drivers can unambiguously
  associate them at native size.
- **The pressure reference is drawn as a fixed minimum.** Both oil pages say
  “Min 22 PSI,” while the documented warning logic calculates its minimum from
  RPM and oil temperature. More importantly, the source catalog says DME
  `4436` is decoded from hPa as PSI without removing atmospheric pressure,
  whereas the current 22 PSI floor is described as 1.5 bar and appears to be
  gauge pressure. Until this absolute-versus-gauge mismatch is resolved, do not
  present 22 PSI as a validated actionable limit. If the intent is a dynamic
  minimum, pair the sample with fresh RPM and oil temperature, show the actual
  applicable minimum, and make its provenance clear.
- **“Caution example” includes critical-looking values.** The selector labels
  the state Caution, but it raises oil pressure to 17 PSI against the 22 PSI
  marker, oil temperature to 260°F against 257°F, and coolant to 240°F against
  239°F; these are all rendered red. Rename the state to “Warning examples,”
  or use values and colors that truly represent a caution band and include a
  separate critical example. Treat limits as illustrative until supported by
  vehicle-specific evidence.

### Ignition: signed deviation is not a knock-retard measurement

The deck correctly says the reported angles are not knock-retard measurements,
but the number sign and unit need to reinforce that distinction. In the local
decoder, the six cylinder angle DIDs are signed words scaled by 0.1, while the
output, actual, and target angle DIDs are signed bytes scaled by 0.75. The
diagnostic catalog describes these as degrees of crank angle (`° KW`, German
*Kurbelwinkel*); that label is not intuitive English and can be mistaken for
kilowatts. Prefer `° crank` or `°CA`, with a one-time explanation if needed.
Keep these source families distinct and document each label's meaning rather
than implying one universal “ignition timing” channel.

For the cylinder comparison, a negative deviation means that cylinder's
reported angle is below the six-cylinder median; a positive deviation means it
is above. Neither sign by itself establishes knock, harmful retard, or a
driver action. SupraLink's existing comparison warning uses the **absolute**
deviation from the median (3° caution, 6° critical), while drive history stores
the most negative qualifying deviation as a retard-like outlier. Preserve that
distinction in labels and logic. Do not color every negative number as bad or
call the relative cylinder deviation a knock correction. The sample should
show the median/reference clearly and only claim a warning under the
implemented qualification rules; its current positive +5.2° caution case is
also a reminder that the current color rule is magnitude-based.

### G Meter: avoid three encodings of the same observation

The mockup presents the same acceleration in a two-axis circle plot, two
signed horizontal bars, two signed numbers, a combined-G number, and a peak
caption. The circle does convey something the bars do not—the simultaneous
direction and relative size of both axes—but most of the rest repeats the
components. The bars are not inherently wrong for longitudinal acceleration
when their endpoints are explicitly labeled BRAKE and ACCEL; they are a
magnitude/sign scale, not a vehicle-orientation drawing. They become
counterintuitive if the layout expects their horizontal direction to mean
forward/backward in the car.

Choose one primary representation:

- **For driver coaching:** retain a compact, explicitly labeled
  lateral-versus-longitudinal vector plot and the two signed numeric values.
  Drop the duplicate axis bars and peak caption unless they answer a separate
  question. A resultant may remain if it is calculated from the same fresh
  pair and is useful at a glance.
- **For a simpler live display:** remove the plot and show two signed values
  with centered, endpoint-labeled bars. Use a separate, compact record for
  sustained cornering/braking if it demonstrably changes the driver's
  technique.

Do not call the concentric rings a **traction circle** or imply a tire-grip
limit: the mockup has no measured tire-force envelope, slip, or calibrated
friction boundary. “Lateral / longitudinal G” or “acceleration vector” is more
accurate. The plotted sign convention (negative lateral = left and negative
longitudinal = braking in this mockup) is an assumption, not established by
the visual or a synthetic replay. In particular, the deck's plotted
longitudinal sign currently contradicts its own BRAKE/ACCEL labels and the
existing G-meter preview convention. Confirm left/right and
acceleration/braking orientation against known maneuvers and the signed CDS
values on the target vehicle before labeling it as vehicle behavior. A G trace
may help with post-corner coaching, but it is not by itself an engine-safety
warning; the last-turn oil-pressure minimum is the more directly actionable
value on this page.

### Size and scope of the state examples

The deck's text helper enforces a minimum SVG `font-size` of 16 viewBox units,
but that is not the same as 16-pixel capital glyph height. Several labels ask
for 11–15 units and are silently raised to 16; measure actual glyph height at
native display size and the assumed viewing distance using §6, rather than
counting the font-size value as proof of legibility. The browser screenshot is
rendered larger than the head unit in a desktop viewport.

The selector demonstrates a representative state for one primary signal on
the selected page; it does not simulate full-page signal loss or a consistent
vehicle snapshot. Values such as pedal position, tires, fan/pump status, rail
pressure, fuel flow, and turn pressure are fixed synthetic text. That is fine
for a static composition study, but not evidence that a warning propagates
through dependent values, that the sample channels share a timestamp, or that
the states are realistic. Add coherent per-page fixtures before treating the
deck as a functional telemetry demo.

## Related app screenshots: visual review

These are concrete examples to discuss, not usability-study results. The
comments below describe visible layout choices; they do not establish
glance-time, legibility-on-road, safety, or signal validity. The examples were
checked on 2026-12-26. Screenshots are linked from the projects' public
repositories rather than copied into SupraLink; check each repository's
license before redistributing its artwork.

### Supra Performance HUD — Supra, factory windshield HUD

![Supra Performance HUD Converge layout](https://raw.githubusercontent.com/bryanmishkin/supra-native-hud/main/docs/design/v21/converge.png)

The screenshot is described by the project as an actual paired-receiver
capture with simulated telemetry, not a windshield photograph. **Good:** a
clear primary speed value and gear/shift cue, with little surrounding chrome.
**Tradeoff:** RPM and boost are much smaller secondary readouts; on this
rendered layout, those are the first elements to scrutinize for viewing
distance and clutter. This is a windshield HUD, not the centre iDrive screen,
so its size and visibility cannot be transferred directly to SupraLink's
1280 × 480 pages. [Screenshot and project context](https://github.com/bryanmishkin/supra-native-hud/blob/main/docs/SCREENSHOTS-2.2.md).

### GR Deck — dense telemetry page

![GR Deck telemetry display](https://raw.githubusercontent.com/TBK-Labs/gr-deck/main/docs/previews/gr-telemetry.png)

**Good:** large primary numbers are aligned across the top, with related
cylinder values grouped in one panel and an obvious engine-speed readout.
**Tradeoff:** many simultaneous signals, fine labels, background grid lines,
small markers, and decorative geometry compete for attention. In particular,
the centre's cylinders and boost graphic create several visually strong
regions. Consider a calmer background and a deliberate primary/secondary
hierarchy rather than copying the full telemetry density. This is a published
1280 × 480 preview; the repository describes GR Deck as designed for the
Supra's 8.8-inch widescreen. [Image source and project](https://github.com/TBK-Labs/gr-deck).

### FuelDeck — one decision, supporting context

![FuelDeck fuel-mix screen](https://raw.githubusercontent.com/Daemon125/FuelDeck/master/docs/screenshot.jpg)

**Good:** two large quantities answer the immediate “what should I add?”
question; E85 and 91-octane columns are clearly separated, and a compact
secondary row gives tank, current ethanol, fuel level, and after-fill context.
**Tradeoff:** the target is stated above the quantities while settings live in
the Options menu, so a user must know where to find configuration; “after
fill” is a forecast, not a current measurement. The hierarchy is a useful
example of prioritizing one task, but this refuelling calculator is not a
track telemetry layout. [Screenshot and project](https://github.com/Daemon125/FuelDeck).

### IDRIVE GAUGE APP — broad engine/driving dashboard

![IDRIVE GAUGE APP engine screen](https://raw.githubusercontent.com/MGD4096/Gauge-App-for-NBTEvo-and-EntryNav2/main/res/preview_en.png)

**Good:** the six-card composition uses large numeric values, adjacent units,
and simple arcs for the four engine quantities; the G-meter keeps direction
spatial. **Tradeoff:** six topics compete at once, and the central G-meter
combines a plot, total value, and lateral/longitudinal numbers. The “max”
marker plus a printed maximum is a deliberate duplicate that may help
peak-reading but adds ink. Decide whether those readings answer separate
questions before retaining all of them. The project says these previews are
rendered by its asset-generation script, not photographs of a live display;
it supports NBT Evo and EntryNav2, and the README says the NBT Evo version
remains unverified in a car. [Preview source and provenance](https://github.com/MGD4096/Gauge-App-for-NBTEvo-and-EntryNav2).

### Sport HUD — different vehicle and display

![Sport HUD rev-band and tire-pressure examples](https://raw.githubusercontent.com/ronpyvn/nbtevo-hud-sport/main/docs/hud-temps.png)

**Good:** the focused oil/coolant panels put the reading beside a long,
simple range bar, and the unavailable sample uses dashes rather than a
healthy-looking zero. **Tradeoff:** tick/endpoint labels and the warning
gradient consume substantial area, and the unavailable-state bar retains a
full background scale; check that the missing value cannot be mistaken for a
valid reading. The project is for a **BMW F30** with NBT Evo and a factory
windshield HUD, not the Supra centre display. The README identifies a separate
M-style HUD picture as a simulator image and documents which behaviors were
verified in-car. Use this example to discuss focused thermal displays, not as
a direct Supra layout reference.
[Image source and vehicle context](https://github.com/ronpyvn/nbtevo-hud-sport).

### Practical takeaways from the examples

- Start each page with the one or two values that answer the driver's most
  likely question; make supporting values visibly secondary.
- Keep repeated scales, background grids, decorative geometry, and labels
  only when they help identify a range, limit, direction, or comparison.
- A focused one-task page can be intentionally sparse; do not fill its space
  just because a competitor shows more data.
- Review every layout at the measured viewing distance and actual display
  scale. Small numbers in a desktop preview may be unreadable at the seat even
  when the mockup looks balanced on a laptop.
- Keep a human-readable unavailable state and label estimated/after-fill
  values as estimates; visual polish cannot make stale or inferred data live.

## Sources

- Liu, Y. and Shen, Z. (2025). “The effects of dashboard design form on
  driving information reading performance under different time pressures.”
  *Frontiers in Psychology*, 16:1635951.
  [doi:10.3389/fpsyg.2025.1635951](https://doi.org/10.3389/fpsyg.2025.1635951).
  See especially the timed experiment and limitations (pp. 3–6, 9–12).
- National Highway Traffic Safety Administration (2016). *Human Factors
  Design Guidance for Driver-Vehicle Interfaces*, DOT HS 812 360. See
  display-form guidance, color, legibility, and visual demand (including
  pp. 5-4, 6-2, 6-6–6-8). This is guidance, not a standard.
- U.S. Department of Defense. *MIL-STD-1472H, Human Engineering*, §§5.17.18.2
  and 5.17.18.6 (character and embedded-symbol visual angle).
  [Supplied standard](https://everyspec.com/MIL-STD/MIL-STD-1400-1499/MIL-STD-1472H_57041/).
  Use the standard edition as the authority; no compliance assessment is made here.
- Toyota GR Supra display size/resolution context: [GR Deck project README](https://github.com/TBK-Labs/gr-deck#readme)
  describes the 8.8-inch 1280 × 480 screen and the 2020 base-model 6.5-inch
  800 × 480 exception. Confirm the installed vehicle's actual unit.
- SupraLink project context: [factory telemetry and UI evidence](SUPRALINK_FACTORY_TELEMETRY_AND_UI.md),
  [current five-page description](../native/supralink/README.md), and the
  [existing 1280 × 480 screenshots](screenshots/overview.png).
