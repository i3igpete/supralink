# Trackday gauge readability: design guidance and concepts

This document turns the available human-factors evidence into design guidance
for SupraLink's five standard dashboard pages plus an experimental sixth
all-in-one Trackday page concept. It accompanies the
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

**Wickens and Carswell (1995)** formalize the **Proximity Compatibility
Principle (PCP)** (*Human Factors*, 37(3), 473–494): information sources that
must be combined or compared for a common mental task (*high task proximity*)
should be placed close together in perceptual space (*high display proximity*),
whereas independent sources (*low task proximity*) should remain perceptually
distinct to prevent crowding and interference. The paper identifies four
underlying mechanisms: *information access cost (IAC)* interacting with working
memory, *emergent features* from homogeneous analog codes, *object
integrality* (especially low-cost parallel reading of heterogeneous features
like bar length + color within one object), and *clutter/overlap confusion*
when elements compete or sit within ~1° of visual angle. It also reinforces
*visual momentum* (Woods, 1984) across related screens. Note that PCP is an
aviation/process-control framework—not an automotive glance-time standard—so
apply it as layout logic validated on the actual car display.

**SAE J1757-1 (AUG2021 PropDft, superseding MAY2015)** (*Standard Metrology
for Vehicular Displays*) specifies optical measurement methods and terminology
for automotive flat-panel displays under representative ambient light, with
emphasis on **High Ambient Contrast Ratio (HACR)**. It defines **methods, not
mandatory compliance pass/fail limits**, and explicitly **excludes polarized
sunglasses** in this revision (§1, p. 1). Its key lesson for UI design is
physical: ambient reflection adds luminance to both foreground and background
(`CR = (L_dark,w + L_amb,w) / (L_dark,k + L_amb,k)`), causing dark-room
contrast to collapse under diffuse skylight (`5 klx`, `10 klx` with white
cloth in the critical light source cone) and direct sunlight (`45 klx`;
worst-case desert convertible up to `108,000 lx`, Appendix A, p. 31).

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

### 7. Apply proximity compatibility and visual momentum (Wickens & Carswell, 1995)

- **Match display proximity to task proximity (pp. 473–476, 491).** Group
  channels that must be checked together for *Boolean* ("are all four Trackday
  vitals safe?") or *computational* integration (`Coolant − Radiator ΔT`,
  `Oil Pressure` vs modeled floor, `CYL 1–6` vs median). Keep independent
  coaching information (e.g., the G-meter vector plot) perceptually separate
  in shape, location, and non-alert color coding.
- **Cut Information Access Cost (IAC) & keep legends local (pp. 479–480, 487,
  489).** Grouping signals that must be *integrated* matters more than grouping
  signals that are merely viewed frequently (Andre & Wickens, 1991). Keep
  units, `Warn`/`Critical` ticks, modeled-floor provenance, and `STALE` /
  `NO DATA` badges **inside the card** they describe rather than in distant
  banners or separate screens (Milroy & Poulton, 1978).
- **Use emergent features only when mapped to task meaning (pp. 480–482,
  485–486).** Homogeneous aligned bars on a shared zero line (like `04 ·
  Ignition`) let outliers pop out perceptually. A 2D `x,y` dot on the G-meter
  (*dimensional integrality*) speeds reading combined magnitude/direction, so
  pair it with explicit signed `LAT`/`LONG` digits for single-axis checks
  (Goettl et al., 1991).
- **Prefer heterogeneous object integration without cue conflicts (pp. 482–483,
  490).** Combining *bar length + semantic color + numeric value + badge* in
  one card enables low-cost parallel reading. Keep every cue in the same card
  consistent — avoid Stroop-like conflicts (e.g., green wheel icons on an amber
  `86 °C` tire, or an `"OK"` banner over amber tiles). Do not ask drivers to
  perform arithmetic across heterogeneous codes.
- **Preserve visual momentum across sibling pages (p. 483, citing Woods,
  1984).** Keep identical axis orientations, left→right bar direction, units,
  and `Blue/Green/Amber/Red` meanings across `Overview`, `Oil & Cooling`,
  `G Meter`, and `Trackday` so drivers never mentally re-map a screen switch.
- **Reduce target-distractor similarity (pp. 484–485, 489).** Elements packed
  within ~1° of visual angle without clear segregation hurt both focused and
  integrated reading. Reserving unique colors (`Amber`/`Red`) strictly for
  `Warn`/`Critical` accelerates detection — which is why decorative amber,
  orange, or red themes severely degrade warning salience.

### 8. Design for cabin ambient optics and validate on-car (SAE J1757-1)

- **Design for daylight contrast collapse, not dark monitors (§3.7, §4.1, Table
  1A, Table E1, pp. 4, 11–12, 23–24, 35).** In Table E1's 455 mm diffuse
  "white shirt" reflection test, even a `788 cd/m²` display (`ζ = 0.065`)
  drops from `17.6:1` at `2.8 klx` to `10.3:1` at `5 klx`, `5.6:1` at `10 klx`,
  `2.0:1` at `45 klx`, and `1.5:1` at `85 klx`. Do not rely on hairline 1 px
  borders, faint gray ticks, or dim background tints to carry critical meaning.
- **Assume specular glare hits the panel (§3.9–3.12, §3.39, §4.1.2.2,
  pp. 5–6, 17–18).** Run the mirror test from the driver's eye ellipse (`±5°`
  margin for haze) to identify windows, sunroof, or sunlit white clothing
  inside the **Vehicle Critical Specular Surface (VCSS)**. Thick, bright
  glyphs and solid bar fills survive localized glare patches better than thin
  fonts or tiny embedded units.
- **Keep display-to-surround luminance balance within `10:1` to `1:10` (§5.4,
  Fig. 9, Eq. 30, p. 27).** Ratios near `100:1` or `1:100` impair performance.
  Use dark panels at night (avoid full-white backgrounds) and sufficiently
  bright foregrounds during bright midday driving.
- **Account for non-linear brightness & color separation (§3.22, §3.31, §6,
  pp. 7, 10, 27–28).** Perceived brightness scales roughly as the cube root of
  luminance (linear only in low light). Separate critical states with *both*
  luminance and chromaticity far beyond `1 JND` (target `≥10 JND` clearly
  observable, and more than `Δu'v' = 0.04` when cards do not touch) — do not
  depend on subtle dark-gray vs dark-red differences.
- **Mind panel non-uniformity & burn-in (§3.27, §5.1–5.3, pp. 9–10, 24–26).**
  A gradual `10–20%` brightness variation across the panel is usually invisible,
  but a `2%` local spot stands out. Avoid holding full-brightness static white
  rectangles for long periods to reduce differential aging / crosstalk.
- **Terminology hygiene (§3.17, §3.30, §3.33, p. 10).** `1280 × 480` is
  *display addressability* (`P_h × P_v`), not resolution (PPI); keep glyph-size
  calculations anchored to physical pixel pitch (~`0.164 mm` on the 8.8″ panel)
  and eye-to-screen distance.

#### Parked-car optical validation checklist

1. **Night (`~10 lx`):** confirm zero harsh glare against the dark cockpit and
   clear distinction between `Blue`, `Green`, `Amber`, `Red`, and `Muted`.
2. **Twilight (`~250 lx`, night dimming on):** verify foregrounds stay crisp
   before ambient light drops completely.
3. **Diffuse daylight (`~5–10 klx`):** check every color-on-dark pair
   (`Blue`/`Green`/`Amber`/`Red`/`Muted` on panel background — not just
   white-on-black) and inspect for white-shirt reflections in the VCSS.
4. **Direct sunlight (`~45 klx`):** confirm hero digits, units, and bar fills
   remain readable even across a glare streak.
5. **Off-axis driver eye cone:** test from the real seat position (center
   screen sits right of the driver's eye line; SAE J1757-1 defaults to `20°`
   off-normal and recommends checking horizontal/vertical extremes).
6. **Polarized sunglasses:** check manually on-car — explicitly outside SAE
   J1757-1's scope (§1, p. 1).

## Concept-deck changes

The mockups retain the existing five pages and their data roles, add an
all-in-one **Trackday** concept page, and standardize terminology across all
pages on **Warn** (amber) and **Critical** (red) rather than mixing
“caution” / “hot”:

| Page | Concept direction |
| --- | --- |
| Overview | Keep the boost semicircle; make RPM and the shift range prominent; replace skinny pedal indicators with labeled horizontal bars; give oil pressure and key temperatures clear number-plus-range cards with `Warn`/`Crit` markers; retain a compact four-wheel summary. |
| Oil & Cooling | Separate oil and cooling into clear groups. Enlarge pressure and temperature values, use color-banded bars, and make `Warn`/`Critical` limits and the RPM/temp-modeled oil pressure floor explicit. Fix radiator outlet critical limit to `220°F` (`RADIATOR_HOT_C`). |
| Intake & Fuel | Use a consistent two-by-two grid for the primary air/fuel values. Pair each number with a sparse scale; show rail target distinctly from actual pressure. |
| Ignition | Arrange six cylinders as aligned comparison cards around a shared zero. Generate the angle set, median, and deviations together, use `°CA` rather than `° KW`, and preserve the note that reported crank angles are not knock-retard measurements. |
| G Meter | For track coaching, use one lateral/longitudinal vector plot with exact signed components, a derived combined magnitude, and a selectable tracer persistence control. Color stays **blue** up to `0.90 g` (underdriving), blends `0.90–1.00 g`, and turns **green** at `≥1.00 g` as a non-alert reference. |
| Trackday *(new)* | All-in-one 1280 × 480 layout pairing the variable-persistence G-meter on the left (`LAT`/`LONG`/`TOTAL` footer strip, no duplicate bars) with a 2×2 critical vitals grid on the right: **Oil Temp** (`DME 4402`), **Coolant Temp** (`DME 4300`), **Trans Temp** (`DME 4650`), and a switchable 4th tile for **Oil Pressure** (`DME 4436`, active) vs **Diff Temp** (`NO SOURCE`, since no differential temperature channel is in `docs/SIGNAL_SOURCE_CATALOG.md`). |

The deck includes **Warmup (cold)**, **On-track operating**, **Warn / Critical
examples**, **Stale sample**, and **No data** states. They are illustrative
states, not claims about live telemetry or validated final thresholds. On the
G Meter, the Warn / Critical selector instead shows a **high-load example**
(`≥1.0 g` green ref); it does not label G-load as a warning condition.

### Color semantics and trackday thresholds (`Warn` / `Critical`)

Use the same color meaning across every page so a glance transfers directly:

- **Blue:** cold / warmup phase (`<176°F / 80°C` for fluids) and G-load
  underdriving (`≤0.90 g`).
- **Green:** normal on-track operating range for fluids/pressure, and G-load at
  or above the illustrative `1.00 g` reference (non-alert).
- **Amber (`Warn`):** approaching a limit; monitor closely or prepare for a
  cool-down lap.
- **Red (`Critical`):** limit exceeded; take protective action (cool-down lap
  or park/inspect).
- **Muted gray + explicit badge (`STALE` / `NO DATA` / `NO SOURCE`):** signal
  age or unavailability; never styled green or zero.

| Signal | Cold (Blue) | Operating (Green) | Warn (Amber) | Critical (Red) | Basis / Notes |
| --- | --- | --- | --- | --- | --- |
| Oil Temp (`DME 4402`) | `<176°F` (`80°C`) | `176–257°F` | `257°F` (`125°C`) | `275°F` (`135°C`) | `257°F` matches `value_limits.h` `oilHotC`; `275°F` reflects common BMW turbo thermal-derate / paddock rule of thumb. Oil formulators (Mobil 1, Red Line, Motul) and High Performance Academy note synthetics tolerate brief spikes higher, but oil thinning lowers pressure. |
| Coolant Temp (`DME 4300`) | `<176°F` (`80°C`) | `176–239°F` | `239°F` (`115°C`) | `248°F` (`120°C`) | `239°F` matches `value_limits.h` `coolantHotC`; B58 component-protection / torque limits escalate at `115–120°C`. |
| Trans Temp (`DME 4650`, ZF 8HP51) | `<176°F` (`80°C`) | `176–230°F` | `230°F` (`110°C`) | `248°F` (`120°C`) | ZF 8HP51 normal band is `175–220°F`; elevated track use `230–245°F`; fluid oxidation accelerates past `240°F`; TCM soft limp mode above `~250°F (121°C)`. Matches `value_limits.h` `transHotC`. |
| Radiator Outlet (`DME 5890`) | `<140°F` | `140–220°F` | — | `220°F` | Matches `value_limits.h` `RADIATOR_HOT_C`. |
| Intake Air (`DME 580F`) | — | `<122°F` | `122°F` (`50°C`) | `150°F` | Matches `value_limits.h` `intakeCautionC` / `intakeHotC`. |
| Oil Pressure (`DME 4436*`) | — | `≥ floor + 5 PSI` | `< floor + 5 PSI` | `<21.8 PSI` or `< floor` | Uses `value_limits.h` `oilPressureFloor(rpm, oilC)` + `1.5 bar` static floor. *`docs/SIGNAL_SOURCE_CATALOG.md` flags an unverified absolute-vs-gauge mismatch on `4436`; treat as unvalidated until verified on-car.* |

External track/engineering limits blend oil-formulator guidance, motorsport
technical articles, and BMW DME/ISTA descriptions rather than an official
Toyota GR Supra track manual. Treat them as configurable starting defaults.

### G-meter direction and performance reference

The concept uses the circle as the single directional plot: lateral load maps
left/right, longitudinal load maps vertically, and distance from the centre
shows combined magnitude. The separate horizontal component bars were removed
because they repeat that plot and turn fore/aft acceleration into an unnatural
left-to-right encoding. Exact signed lateral and longitudinal numbers remain
beside the plot (or in a compact bottom strip on the Trackday page); the
combined number is the exact magnitude represented by the point's radius.

The ball and its illustrative trail stay **blue** through **`0.90 g`**
(underdriving reference), blend smoothly from blue to green across
**`0.90–1.00 g`**, and remain **green** at **`1.00 g` and above**. Green is
not an alert, and the mockup has no G-load warn or critical zone. One g is
only a visual reference—not a universal traction limit, target, or indication
that the vehicle has grip available. Actual tire force capability varies with
tire, road surface, temperature, loading, direction, and vehicle state. A
higher measured G value alone does not prove that approaching or exceeding it
is safe or beneficial. The demo trail and persistence presets (`Short 0.5 s`,
`Medium 2 s`, `Long 5 s`, `Max 12 s`) are synthetic; do not present them as
recorded history unless the implementation backs them with a valid time series.

The vertical axis is labeled as a signed longitudinal axis rather than
asserting which sign means braking or acceleration; verify the source and sign
convention before adding those labels. The plot's outer 2 g ring is just its
display scale, not a vehicle limit.

## Trackday mockup behavior and signal-semantics review

Reviewed the interactive deck at its 1280 × 480 viewBox and exercised all five
pages with each sample-state selector option on 2026-12-26. This is a code and
mockup review only; it does not validate the displayed values against a car.

### Mockup consistency review and status

- **G vector and combined G disagreed in the reviewed version.** The updated
  concept derives the combined value from the same paired components displayed
  in the vector (0.90 g normal, 1.78 g in the illustrative high-load case) and
  shows `--` for all dependent values when the vector is unavailable. It has
  removed the peak caption and fixed oil-in-corners text from this coaching
  concept rather than implying those values update with the vector.
- **The ignition caution example changes only one side of a comparison.** It
  changes cylinder 1's deviation from −0.5° to +5.2° while leaving its reported
  angle at 10.2° and the other five angles unchanged. Those angles have a
  median of 10.7°, so cylinder 1 remains −0.5° from the median; the shown
  +5.2° cannot result from the displayed values. Generate the raw angle set,
  median, and deviations together for each sample state. For example, changing
  cylinder 1 to 15.9° while the other five remain unchanged gives a median of
  10.9° and a +5.0° deviation (or choose a coherent set for the intended
  threshold).
- **The G Meter was only partly state-driven in the reviewed version.** The
  updated concept uses one paired sample for both signed components, the
  plotted vector, and its derived combined magnitude; it suppresses all three
  numeric values as well as the dot when the vector is missing.
- **Longitudinal sign interpretation remains unverified.** The updated plot
  shows a signed vertical axis and does not label either sign as braking or
  acceleration. Verify both axes' sign conventions against known maneuvers and
  the target vehicle's source data before presenting the directional labels as
  vehicle behavior.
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

### G Meter: keep the vector legible and avoid implying a grip limit

The reviewed version used a two-axis circle plot, duplicate component bars,
numeric components, a combined-G number, and a peak caption. The updated
track-coaching concept keeps one lateral-versus-longitudinal vector plot,
signed numeric components, and a combined magnitude calculated from the same
sample. The bars were removed because they repeated the plotted components
and encoded fore/aft movement along a horizontal axis. Signed bars are a valid
alternative when their endpoints are clearly labeled; they should replace,
not duplicate, the vector plot.

Call this a **lateral/longitudinal G plot** or **acceleration vector**, not a
traction circle. The rings show a display scale only; the concept has no
measured tire-force envelope, slip, or calibrated friction boundary. The
blue-to-green progression is an illustrative magnitude reference. Green is
not a caution state, and 1.0 g is not a tire-grip limit, a safe target, or
proof that more grip remains. The sample trail is synthetic, not recorded
vehicle history.

The chosen concept is for track coaching. It omits the old fixed
oil-in-corners readout because that text was not derived from the vector; if
engine-health monitoring is also a goal, decide separately whether a
freshness-qualified, evidence-backed turn oil-pressure minimum belongs on this
page. A G trace alone is not an engine-safety warning.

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
capture with simulated telemetry, not a windshield photograph. **Good:** clear
primary speed and gear/shift cue; sparse bright elements on pure black keep
cockpit luminance balance gentle (SAE J1757-1 §5.4); mirrored `RPM` and `PSI`
bars converge on **`[3] GEAR`** for emergent symmetry (Wickens PCP).
**Bad:** `6500 RPM` and `14.5 PSI` sit tightly above `403 HP` / `320 TQ` in
the same white block font (high crowding / target-distractor similarity), and
orange brackets/tips mimic warning colors during normal operation. This is a
windshield HUD, not the centre iDrive screen, so its size and visibility
cannot be transferred directly to SupraLink's 1280 × 480 pages.
[Screenshot and project context](https://github.com/bryanmishkin/supra-native-hud/blob/main/docs/SCREENSHOTS-2.2.md).

### GR Deck — dense telemetry page

![GR Deck telemetry display](https://raw.githubusercontent.com/TBK-Labs/gr-deck/main/docs/previews/gr-telemetry.png)

**Good:** large primary numbers aligned across the top; functional grouping
links sensors to engine hardware, and `C1–C6` piston heights share one aligned
enclosure (emergent feature, Wickens PCP). **Bad:** the large central
schematic creates high **IAC** by scattering vitals (`OIL TEMP` / `OIL
PRESSURE` bottom, `BOOST` top-left, `RPM` top-right) while giant pistons,
turbo blades, and background gridlines add heavy clutter/target-distractor
similarity; dim dark-red `7–8k` RPM segments and faint gridlines collapse in
`5–45 klx` daylight (SAE J1757-1 §3.31); red rings highlight `24.6 PSI`,
`C2`, and `MHD+ VALVE OPEN` identically (cue conflict). This is a published
1280 × 480 preview; the repository describes GR Deck as designed for the
Supra's 8.8-inch widescreen. [Image source and project](https://github.com/TBK-Labs/gr-deck).

### FuelDeck — one decision, supporting context

![FuelDeck fuel-mix screen](https://raw.githubusercontent.com/Daemon125/FuelDeck/master/docs/screenshot.jpg)

**Good:** textbook **high task proximity** (Wickens PCP) pairing `E85 2.2 gal`
| `91 octane 0.8 gal` in one hero container with inputs directly underneath;
thick white digits survive a real diagonal panel reflection (SAE J1757-1 glare
resilience). **Bad:** medium-blue card background lowers contrast ratio (`CR`)
relative to dark charcoal/black panels; `Target E50` sits *outside* the hero
card; forecast `After fill E50` shares identical white styling with live
measurements (`In tank 10.8 gal`, `Ethanol now E46`), blurring live vs
predicted state. [Screenshot and project](https://github.com/Daemon125/FuelDeck).

### IDRIVE GAUGE APP — broad engine/driving dashboard

![IDRIVE GAUGE APP engine screen](https://raw.githubusercontent.com/MGD4096/Gauge-App-for-NBTEvo-and-EntryNav2/main/res/preview_en.png)

**Good:** strong **functional pairing** (Wickens PCP) — left column stacks
`Coolant` + `Engine oil` with identical geometry/limits for Boolean thermal
checks, right column pairs `Power` + `Torque`, and center cleanly separates
`G-force` (`1 g`/`2 g` rings + vector line + exact `lat.`/`long.` digits,
dimensional integrality). **Bad:** uses blue for *every* healthy metric
(`92°C`, `104°C`, `193 PS`, `0.62 g`, `D3`), erasing cold-vs-operating
meaning; dim gray scale labels (`50`, `130`, `1 g`, `2 g`, `P R N`) wash out
under `5–10 klx` diffuse daylight (SAE J1757-1); red arcs carry no numeric
`Warn`/`Critical` labels; duplicated max marker + text adds ink. The project
says these previews are rendered by its asset-generation script, not
photographs of a live display; the README says the NBT Evo version remains
unverified in a car. [Preview source and provenance](https://github.com/MGD4096/Gauge-App-for-NBTEvo-and-EntryNav2).

### Sport HUD — different vehicle and display

![Sport HUD rev-band and tire-pressure examples](https://raw.githubusercontent.com/ronpyvn/nbtevo-hud-sport/main/docs/hud-temps.png)

**Good:** `OIL` and `COOLANT` bars align horizontally at identical width and
left baseline for fast Boolean comparison, and unavailable channels show
`-- °C` rather than zero. **Bad:** severe **Stroop / target-distractor
conflict** — normal `OIL 111°C` and `COOLANT 94°C` fill the left side of the
bar solid **red**, so when `138°C` / `118°C` actually turn critical only the
digits change color; in the `-- °C` state, the bright yellow-to-orange full
scale stays lit underneath the dashes (SAE J1757-1 salience issue). The
project is for a **BMW F30** with NBT Evo and a factory windshield HUD, not
the Supra centre display. [Image source and vehicle context](https://github.com/ronpyvn/nbtevo-hud-sport).

### iDriveDeck — modular NBT Evo ID6 / EntryNav2 apps

Checked `inotbarnacle/iDriveDeck` (`v0.7.20` screenshots in the repository's
README, checked 2026-12-26). All captures below are **emulator screenshots**,
and the gauge pages explicitly carry a `"Simulated telemetry"` (or
`"Simulated timing run"`) watermark. The repository's `LICENSE.md` reserves
reuse rights for new original code, so images are linked rather than copied
into SupraLink. [Project README and screenshot provenance](https://github.com/inotbarnacle/iDriveDeck).

![iDriveDeck BoostDeck bar layout](https://raw.githubusercontent.com/inotbarnacle/iDriveDeck/main/images/v0.7.20/boostdeck.png)
![iDriveDeck BoostDeck circular gauges](https://raw.githubusercontent.com/inotbarnacle/iDriveDeck/main/images/v0.7.20/boostdeck-circular-gauges.png)

**BoostDeck (bar vs. circular gauges) — direct visual A/B comparison.**
**Good:** the bar layout pairs large, high-contrast white numbers and units
with thin horizontal progress bars across a 4 × 2 grid plus a tall vertical
`E%` bar, making numeric values fast to scan on a short 480 px screen.
**Bad:** switching the exact same layout to circular arcs visibly shrinks
every numeric value (`15.8 psi`, `10.5 deg`, `47.6 psi`, `2184 psi`) to fit
inside the ring—a concrete example of why Liu and Shen's horizontal-bar
preference matters on a 480 px widescreen. In both layouts, every card shares
the same size, weight, and single teal accent, and neither labels bar endpoints
or `Warn`/`Critical` thresholds, so critical vitals (`Oil press.`, `Coolant`,
`Trans temp`) do not stand out from tuning metrics (`Timing`, `AFR`,
`Rail press.`).

![iDriveDeck WarmDeck](https://raw.githubusercontent.com/inotbarnacle/iDriveDeck/main/images/v0.7.20/warmdeck.png)

**WarmDeck (focused warmup screen).** **Good:** three spacious cards
(`Engine oil`, `Coolant`, `Transmission`) with explicit target labels
underneath each bar, color shifting from cyan/teal (below target) to green (at
or above target), and a calm status banner (`Warming up`). **Bad:** there is no
scale maximum or upper `Warn`/`Critical` marker, so it answers “am I warm?”
cleanly but not “am I overheating?”, and the banner does not identify which
fluid is still cold (oil, at `79.4 C` vs `Target 85 C`).

![iDriveDeck SportDeck](https://raw.githubusercontent.com/inotbarnacle/iDriveDeck/main/images/v0.7.20/sportdeck.png)

**SportDeck (closest comparison to SupraLink's Trackday page).** **Good:**
groups `Power` / `Torque` / `Engine RPM` on the top row, vitals (`Oil temp`,
`Boost`, `Oil pressure`, `Coolant`) below, and reserves the right side for a
`G-force` plot with `Peak 0.59 g`. **Bad:** the G plot is relatively small
and unlabelled (three rings without g-values, axis labels, or a tracer trail),
and the four vital cards are bare numbers with no range bars or
`Warn`/`Critical` cues. Five bottom knob buttons consume substantial vertical
height on a 480 px display during driving; SupraLink keeps infrequent actions
in Options menus instead.

![iDriveDeck ShiftDeck](https://raw.githubusercontent.com/inotbarnacle/iDriveDeck/main/images/v0.7.20/shiftdeck.png)
![iDriveDeck LaunchDeck](https://raw.githubusercontent.com/inotbarnacle/iDriveDeck/main/images/v0.7.20/launchdeck.png)

**ShiftDeck & LaunchDeck (single-task pages).** **Good:** strong hero hierarchy
— massive centered `5260` RPM with top shift lights and flanking speed/gear on
ShiftDeck, and a bold centered `4.78` run result over compact history cards on
LaunchDeck. **Bad:** ShiftDeck's cyan → indigo → dark-red tachometer uses
blue/green hues differently from thermal pages and has low contrast in the
unlit redline band; LaunchDeck omits the `s` unit on its hero number (`4.78`)
even though `Previous 1–3` include `s`.

#### iDriveDeck real in-car photos (`source/entrynav/images/`)

The README only links the `v0.7.20` emulator captures above, but the repo also
contains real in-car photos under `source/entrynav/images/` (BMW EntryNav2
hardware, not a Supra NBT Evo — use as lighting/glare evidence rather than a
Supra-exact capture). [Photo folder](https://github.com/inotbarnacle/iDriveDeck/tree/main/source/entrynav/images).

![iDriveDeck real daylight glare](https://raw.githubusercontent.com/inotbarnacle/iDriveDeck/main/source/entrynav/images/01_boostdeck_daylight.jpg)
![iDriveDeck real closeup blue theme](https://raw.githubusercontent.com/inotbarnacle/iDriveDeck/main/source/entrynav/images/02_boostdeck_closeup.jpg)
![iDriveDeck real ShiftDeck night](https://raw.githubusercontent.com/inotbarnacle/iDriveDeck/main/source/entrynav/images/05_shiftdeck.jpg)
![iDriveDeck real BoostDeck night amber](https://raw.githubusercontent.com/inotbarnacle/iDriveDeck/main/source/entrynav/images/06_boostdeck_night.jpg)
![iDriveDeck real BoostDeck ambient](https://raw.githubusercontent.com/inotbarnacle/iDriveDeck/main/source/entrynav/images/07_boostdeck_ambient.jpg)

- **`01_boostdeck_daylight.jpg` (daylight glare).** **Good:** solid bar fills
  remain somewhat visible through reflections. **Bad:** a diagonal window
  reflection cuts across `Rail pressure` and `Oil pressure`, washing out the
  thin value labels much faster than the bars; flat cards give no priority to
  critical vitals.
- **`02_boostdeck_closeup.jpg` (angled, blue theme).** **Good:** unavailable
  `Transmission` uses a clean dash (`—`) rather than `0`. **Bad:** every bar
  shares the same pale blue, so `Intake air 144.1 °F` (near `150°F` critical)
  looks identical to healthy `183.6 °F` coolant.
- **`05_shiftdeck.jpg` (night).** **Good:** bold white digits are very legible
  in the dark; green → amber → red shift lights and clear red `7–8k` ticks beat
  the emulator's dim end zone. **Bad:** angled chrome lines add decoration
  without data, and `SPEED` / `SHIFT AT` sit far apart at opposite edges.
- **`06_boostdeck_night.jpg` & `07_boostdeck_ambient.jpg` (night, amber theme).**
  **Good:** warm amber on black is easy on night vision, dark UI stays readable
  above bright cabin ambient lighting, and missing `AFR` shows `—`. **Bad:**
  coloring **every healthy bar amber/orange** destroys amber's `Warn` meaning —
  `Oil pressure 1.0 bar` (`14.5 PSI`) and `Intake air 63.0 °C` (`145°F`) share
  the exact same color and weight as healthy coolant (`101.0 °C`).

### CalgonDD/Custom-ID6-Apps — 18-app NBT Evo ID6 suite

Checked `CalgonDD/Custom-ID6-Apps` (`docs/screenshots/`, checked 2026-12-26).
The README notes only two cars have been tested and marks several apps
partly tested or untested on a car. Its license is marked `Other`, so images
are linked rather than copied. [Project README and provenance](https://github.com/CalgonDD/Custom-ID6-Apps).

![CalgonDD Boost](https://raw.githubusercontent.com/CalgonDD/Custom-ID6-Apps/main/docs/screenshots/boost.jpg)
![CalgonDD Temps](https://raw.githubusercontent.com/CalgonDD/Custom-ID6-Apps/main/docs/screenshots/apps-temps.jpg)
![CalgonDD Shift](https://raw.githubusercontent.com/CalgonDD/Custom-ID6-Apps/main/docs/screenshots/apps-shift.jpg)

- **`Boost`.** **Good:** calm neutral white bars let the selective **amber**
  highlights on `TRANS TEMP` (`104.7 °C`) and `INTAKE AIR` (`59.3 °C`) pop
  immediately; large high-contrast white numbers read easily. **Bad:** no bar
  endpoints or numeric `Warn`/`Critical` ticks; `BOOST` duplicates itself as
  both a vertical bar and a curved arc; the bottom banner reads
  `OK - ALL SYSTEMS NORMAL` while two tiles are lit amber.
- **`Temps`.** **Good:** strong 3-gauge focus (`ENGINE OIL`, `COOLANT`,
  `GEARBOX`) with clear **blue → white → green** warmup-to-target segments and
  explicit target ticks (`85°`, `75°`, `40°`). **Bad:** ~260° segmented arcs
  with ~40+ ticks add ink; dim red segments carry no numeric `Warn`/`Critical`
  labels; left app-switcher sidebar takes horizontal space while driving.
- **`Shift`.** **Good:** strong hero hierarchy (`GEAR 3`, `SPEED 73 MPH`,
  `ENGINE 5260 RPM`), curved shift lights above, and a clean bottom bar with an
  amber lead-in segment. **Bad:** curved shift lights jump straight from green
  to red without amber, and duplicate the bottom RPM bar.

![CalgonDD Drive G-Force](https://raw.githubusercontent.com/CalgonDD/Custom-ID6-Apps/main/docs/screenshots/drive-gforce.jpg)
![CalgonDD Drive Health](https://raw.githubusercontent.com/CalgonDD/Custom-ID6-Apps/main/docs/screenshots/drive-health.jpg)
![CalgonDD Drive Tyres](https://raw.githubusercontent.com/CalgonDD/Custom-ID6-Apps/main/docs/screenshots/drive-tyres.jpg)

- **`Drive — G-Force`.** **Good:** honestly labels provenance (`not confirmed
  yet`), shows labeled `1` / `1.5` g rings with a fading trail, and separates
  live signed values from peaks. **Bad:** hard-codes `BRAKE` / `ACCEL` without
  verified sign convention; red dot/trail reads like a warning rather than a
  non-alert coaching reference; five extra peak cards with decorative underlines
  compete with the live plot.
- **`Drive — Health` (parked/paddock view).** **Good:** cylinder misfire row
  highlights `CYL 3: 2`, shows fetch timestamp/scope, and summarizes
  time-in-temperature-band histograms. **Bad:** too dense for driving; the
  misfire warning underline lacks a severity legend; all histogram bars stay
  blue even in upper temperature bands.
- **`Drive — Tyres`.** **Good:** clear spatial car diagram, explicit legend
  (`Cold below 25°C, hot above 80°C`), and matching **blue/green/amber** bar
  colors. **Bad:** the car graphic paints all four wheel outlines **green** even
  on the cold (`18°C`) and hot (`86°C`) tires, sending a mixed cue; `Units`
  button remains on-screen during driving.

### NBTFoundry/nf-gauges — calm LVGL gauge suite (MPL-2.0)

Checked `NBTFoundry/nf-gauges` (`docs/screens/`, checked 2026-12-26). The
README describes it as a **test build, not yet run in a car**, rendered with
LVGL for NBT Manager (`MPL-2.0` license; linked rather than copied).
[Project README and car-test notes](https://github.com/NBTFoundry/nf-gauges).

![NBTFoundry Engine](https://raw.githubusercontent.com/NBTFoundry/nf-gauges/main/docs/screens/engine.webp)
![NBTFoundry Temperatures](https://raw.githubusercontent.com/NBTFoundry/nf-gauges/main/docs/screens/temperatures.webp)
![NBTFoundry Fuel & Air](https://raw.githubusercontent.com/NBTFoundry/nf-gauges/main/docs/screens/fuel-air.webp)
![NBTFoundry Ignition](https://raw.githubusercontent.com/NBTFoundry/nf-gauges/main/docs/screens/ignition.webp)
![NBTFoundry Transmission](https://raw.githubusercontent.com/NBTFoundry/nf-gauges/main/docs/screens/transmission.webp)

- **`ENGINE`.** **Good:** ultra-clean monochrome contrast, subtle live link and
  cadence pill (`• DME 24 HZ`), page dots, and calm min/max peak text.
  **Bad:** three ~260° circular arcs (slower to estimate than horizontal bars per
  Liu & Shen), zero semantic color coding, and omitted unit labels on `1.01`
  (`λ`) and `38.3°` (`°CA`).
- **`TEMPERATURES` & `FUEL & AIR`.** **Good:** spacious 3×2 flat cards with
  large numbers, adjacent units, thin horizontal progress bars, and quiet `MAX`
  tags — very close to SupraLink's visual restraint. **Bad:** all bars are
  uniform white with no scale endpoints or `Warn`/`Critical` zones, so
  `OIL 104°C`, `COOLANT 99°C`, and `CATALYST 574°C` carry identical visual
  weight.
- **`IGNITION`.** **Good:** separates overall timing (`38.3°`) from six aligned
  vertical `CORRECTIONS` bars on a shared zero line for fast comparison.
  **Bad:** zero line sits near the top (little room for positive advance), no
  scale numbers, and no legend clarifying whether negative means knock retard.
- **`TRANSMISSION`.** **Good:** clear `GEAR S1` / `SPORT+`, front/rear split
  bar, and top-down wheel-speed/slip layout. **Bad:** very dense for driving
  (dyno curve + 4 speeds + 4 slips + 4 tire pressures + gear/mode/split/clutch/
  temp/steering simultaneously), and `xDrive` panels don't apply to a RWD Supra.

### pondntw/id6-deck-mods — motorsport carbon theme (`MIT`)

Checked `pondntw/id6-deck-mods` (`images/style-d-preview.png`, checked
2026-12-26). Developed on a BMW F30 330e (`NBTevo_Y22292I`, 1280×480); the
image is a **computer-rendered preview with sample values** (`MIT` license;
linked rather than copied). [Project README](https://github.com/pondntw/id6-deck-mods).

![pondntw id6-deck-mods Style D preview](https://raw.githubusercontent.com/pondntw/id6-deck-mods/main/images/style-d-preview.png)

- **`Style D` composite (`SportDeck`, `BoostDeck`, `WarmDeck`, `HybridDeck`).**
  **Good:** tightens base `iDriveDeck` nicely — `SportDeck` upgrades bare
  vital numbers into aligned horizontal segmented bars with signed
  `LATERAL`/`LONGITUDINAL` readouts beside the G plot, and `WarmDeck` adds an
  estimated warm-up timer (`3:40`) plus an RPM guide (`2500 RPM`). **Bad:**
  **severe color-semantics conflict** — painting every healthy bar, header, and
  accent stripe **bright orange-red** eliminates orange/red's ability to warn
  (`ENGINE OIL 48.0°C` cold and `COOLANT 91°C` warm share the exact same
  orange-red!). Subtle carbon-weave textures slightly soften quiet contrast,
  red card titles are dimmer than light-gray/white text on dark panels,
  slanted segments add ink without scale labels, and the G plot still lacks
  g-value ring labels and a trail.

### Real in-car GR Supra photos (SupraMKV `#71`, text-only notes)

Reviewed three real A90 GR Supra 8.8″ NBT Evo ID6 photos shared by the user
from [SupraMKV post #71 (`hsu jason`, 2026-12-25)](https://www.supramkv.com/threads/id6-custom-apps.40658/post-666562)
(checked 2026-12-26). Images are **not** copied into SupraLink. Note that the
displayed UI is a Traditional Chinese `GR Supra`–branded 3+6 gauge layout and
G-meter with selectable themes (`介面樣式`), distinct from stock
`inotbarnacle/iDriveDeck` repository screenshots.

- **3+6 Dashboard — daylight, running (`659 rpm`, red theme).**
  *Top: Intake `53.3 °C`, Oil `103.0 °C`, Coolant `92.2 °C`. Middle: Boost
  `-0.0 psi`, AFR `14.7`, RPM `659 rpm`, Oil Press `38.7 psi`, Rail Press
  `1886 psi`, Ign `4.8°`.*
  **Good:** clear 2-tier hierarchy (3 hero readings over 6 aligned secondary
  values), and bold white hero numbers stay readable under direct cabin
  daylight. **Bad:** red circular arcs are used decoratively on all three hero
  tiles — healthy oil (`103.0 °C`) and coolant (`92.2 °C`) wear the same red
  ring as warm intake air (`53.3 °C` / `128 °F`), erasing red's `Critical`
  meaning; tiny `°C` units inside the rings nearly vanish in glare; 5 permanent
  bottom buttons consume ~20% of the 480 px height while driving; 6 bare
  secondary numbers have no bars, limits, or `Warn`/`Critical` cues; arcs omit
  min/max endpoints and limit markers.
- **G-Meter (`G 值儀表`) — daylight, parked (`0.02 g`, `LIVE`).**
  *Live: Long `-0.00 g CDS`, Lat `-0.02 g CDS`, Combined `0.02 g`.*
  **Good:** strong match to our `05 · G Meter` design — labeled concentric
  rings (`0.5 / 1.0 / 1.5 g`), calm non-alert blue dot, `LIVE` badge, explicit
  `CDS` provenance labels on the readings, neutral signed labels (`正向`/`反向`)
  instead of guessing `BRAKE`/`ACCEL`, and `--` for unrecorded peaks. **Bad:**
  heavy chrome (4 left-sidebar buttons including `重新讀取` Refresh plus
  `重設峰值` Reset peaks) squeezes the G plot to roughly one column's width;
  thin 4-row peak list (`0.01 g`, `0.02 g`) is hard to scan at arm's length;
  missing `L` / `R` / `+g` / `−g` perimeter axis labels; thin ring numbers
  soften under glare; **signed-zero artifact** (`-0.00 g CDS` — clamp
  `|v| < 0.005` to `0.00`).
- **3+6 Dashboard — shaded/garage, key-on engine-off (`0 rpm`, blue theme).**
  *Top: Coolant `25.8 °C`, Oil `28.0 °C`, RPM `0 rpm`. Middle: Boost `0.0 bar`,
  AFR `--`, Intake `26.3 °C`, Oil Press `1.0 bar`, Rail Press `149 bar`, Ign
  `--`.*
  **Good:** cleanly displays `--` (not `0`) for unavailable `AFR` and ignition
  angle with the engine off. **Cross-check reminder for `DME 4436`:** at
  `0 rpm` (engine off), oil pressure reads **`1.0 bar` (~14.5 PSI)** —
  consistent with **absolute pressure (≈ 1 atm)** rather than `0 bar` gauge
  pressure. The exact DID polled by this app is unknown, so this is not proof
  on its own, but it reinforces verifying `DME 4436` for atmospheric offset
  on-car as noted in `docs/SIGNAL_SOURCE_CATALOG.md`. **Bad:** theme colors
  appear user-selectable (`介面樣式`) rather than state-driven, so red and blue
  do not reliably encode `Cold` vs `Critical`; a tiny unlabelled red arc tick
  sits on the cold `25.8 °C` / `28.0 °C` blue gauges; red diagonal header
  stripes and colored button borders add decorative chrome; same 5 permanent
  bottom buttons and small bare-number strip as the daylight photo.

### Consolidated Good / Bad comparison matrix (Pass 2 — all 11 sample sets)

Cross-checked against **Liu & Shen (2025)** (form), **NHTSA DOT HS 812 360**
(≤4 color codes, redundancy), **MIL-STD-1472H** (glyph height), **Wickens &
Carswell (1995)** (PCP: proximity, IAC, emergent features, cue conflicts,
visual momentum), and **SAE J1757-1 (2021)** (daylight `CR`, VCSS glare,
`10:1` balance, non-linear brightness / `Δu'v'`). Use this matrix as the gate
before revising `docs/previews/trackday-gauges.html`.

| Sample set (provenance) | Good (principles met) | Bad (principles violated) |
| --- | --- | --- |
| **Supra Performance HUD** (paired receiver sim, HUD) | Dark background `10:1` balance; emergent RPM/PSI symmetry on `[3]` | Tight `RPM`/`HP`/`PSI`/`TQ` crowding; decorative orange mimics alerts |
| **GR Deck** (1280×480 preview) | Functional grouping; aligned `C1–C6` pistons (emergent feature) | High IAC & schematic clutter; dark-red RPM collapses in sun; red cue conflict |
| **FuelDeck** (real garage photo) | High task proximity (`E85`/`91`); bold digits resist glare | Medium-blue card drops `CR`; `Target` detached; forecast styled like live |
| **IDRIVE GAUGE APP** (rendered preview) | Exemplary thermal pairing + separate G plot with labeled `1/2 g` rings | All-blue erases cold vs op; dim gray labels wash out; unlabelled red arcs |
| **Sport HUD** (BMW F30 HUD sim) | Aligned `OIL`/`COOLANT` bars; `-- °C` unavailable state | Normal bars filled red (Stroop conflict); bright scale remains on `-- °C` |
| **iDriveDeck emu** (`v0.7.20`, sim) | Bar vs circular A/B proves bars preserve digit size; `WarmDeck` target ticks | Uniform teal hides vitals; no limit ticks; 5 bottom buttons eat height |
| **iDriveDeck real photos** (BMW EntryNav2) | `—` unavailable dash; crisp night digits; clear night shift lights | Thin fonts wash out in glare (`01`); amber-everywhere kills `Warn` (`06`/`07`) |
| **CalgonDD/Custom-ID6-Apps** (2 cars + previews) | Selective amber on calm white `Boost`; clear `Tyres` bar colors; honest `G` note | `"OK"` banner over amber tiles; green wheel icons on hot/cold tires; red `G` plot |
| **NBTFoundry/nf-gauges** (test build, not on-car) | Calmest contrast; `• DME 24 HZ` link pill; aligned 6-cyl zero line | Zero chromaticity jump (`Δu'v' = 0`) on white bars; ~260° arcs; omitted units |
| **pondntw/id6-deck-mods** (rendered preview) | Upgrades vitals to bars; adds `LAT`/`LONG`, warmup timer, RPM guide | Bright orange-red on all healthy items destroys `Warn`/`Crit`; dim red headers |
| **SupraMKV `#71`** (real A90 GR Supra 8.8″ photos) | Bold hero digits survive sun; labeled G rings + `CDS` source; `--` key-off | Decorative red/blue skins break visual momentum; tiny `°C` units; `-0.00 g`; `1.0 bar @ 0 rpm` caveat |

### Locked design rules derived from Pass 2 (gate for next mockup edit)

1. **Bold, high-contrast digits & units (`≥16 px` nominal glyph check):** thin
   fonts and tiny embedded `°C`/`PSI`/`g` units disappear in real Supra sun glare.
2. **Strict state-driven palette (`≤4` semantic hues, zero decorative orange/red):**
   `Blue` cold/warmup (`<176°F`) & G `≤0.90 g` · `Green` operating & G `≥1.00 g`
   ref · `Amber` `Warn` · `Red` `Critical` · `Muted` + local badge for
   `STALE`/`NO DATA`/`NO SOURCE`. No user-selectable red/amber themes.
3. **Zero cue conflicts across the same object or screen:** wheel/icon colors,
   card borders, status banners, and bar fills must agree with the numeric state.
4. **High proximity for integration, clear separation for coaching:** keep the
   4 Trackday vitals in one homogeneous 2×2 grid; keep the G-meter vector plot
   spatially and visually distinct with labeled `0.5/1.0/1.5/2.0 g` rings,
   `L`/`R`/`+g`/`−g` labels, and signed `LAT`/`LONG`/`TOTAL` readouts.
5. **Local legends, explicit units, and clean unavailable states:** keep
   `Warn`/`Crit` numeric markers, modeled-floor RPM context, and `STALE`/`NO DATA`
   badges inside each card; clamp `-0.00` to `0.00`; blank/mute the fill track on
   `NO DATA`/`NO SOURCE` (never leave a bright scale under `--`).
6. **Survive daylight contrast collapse (SAE J1757-1):** avoid relying on faint
   gray ticks, hairline 1 px borders, dark-red accents, or ultra-dim background
   tints alone to convey limits or state.
7. **Calm chrome, zero permanent settings rows:** keep infrequent controls out
   of the 480 px driving viewport; preserve identical page semantics and axis
   orientation across sibling pages (*visual momentum*).

### Practical takeaways from the examples

- Start each page with the one or two values that answer the driver's most
  likely question; make supporting values visibly secondary.
- Avoid uniform grids where critical engine-health signals (`Oil press.`,
  `Coolant`, `Oil temp`, `Trans temp`) look identical to secondary tuning data,
  and avoid shrinking numbers just to fit inside circular arcs.
- **Never use amber, orange, or red as a decorative theme color** on healthy
  gauges (as seen in `iDriveDeck` night photos and `pondntw/id6-deck-mods`) —
  it destroys warning salience when a real `Warn` or `Critical` limit hits.
- Use **thick, high-contrast digits** (not thin labels) so readouts survive
  direct cabin daylight glare as seen in `01_boostdeck_daylight.jpg`.
- Keep status banners consistent with tile states — never display `"OK - ALL
  SYSTEMS NORMAL"` while individual gauges are amber/red, and keep wheel/icon
  colors aligned with their paired bar colors (see `CalgonDD` `Boost` & `Tyres`).
- A live transport/cadence indicator (like `NBTFoundry`'s subtle `• DME 24 HZ`)
  is a helpful provenance cue alongside explicit `STALE` / `NO DATA` states.
- Keep repeated scales, background grids, decorative geometry, and labels
  only when they help identify a range, limit, direction, or comparison.
- A focused one-task page can be intentionally sparse; do not fill its space
  just because a competitor shows more data. Keep rare settings buttons out of
  the driving viewport when a 480 px screen height is tight.
- For G-load, use the acceleration-vector plot once with labeled rings, axes,
  and optional tracer persistence. Keep color as a non-alert performance
  reference (`blue ≤0.9 g`, `green ≥1.0 g`), not a red/warning ladder.
- Always pair every hero number with its unit and use consistent color meaning
  across sibling pages (`blue` cold/warmup, `green` operating, `amber` Warn,
  `red` Critical).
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
- Wickens, C. D. and Carswell, C. M. (1995). “The Proximity Compatibility
  Principle: Its Psychological Foundation and Relevance to Display Design.”
  *Human Factors*, 37(3), 473–494. Key mechanisms: IAC/working memory
  (pp. 479–480), emergent features (pp. 480–482), heterogeneous object
  integration (pp. 482–483), visual momentum (p. 483), clutter/overlap
  (pp. 484–485), and lower- vs. higher-order variables (p. 491).
- SAE International (2021). *SAE J1757-1 (AUG2021 PropDft, superseding
  MAY2015): Standard Metrology for Vehicular Displays*. Scope and polarized-
  sunglasses exclusion (§1, p. 1), contrast & ambient formulas (§3.7, §4.1,
  Table 1A, Eq. 25/28), VCSS mirror test (§4.1.2.2, pp. 17–18), luminance
  non-uniformity & burn-in (§3.27, §5.1–5.3), `10:1` luminance balance
  (§5.4, p. 27), perceived brightness & JND (§3.22, §3.31, §6), and Table E1
  white-shirt reflection measurements (p. 35). Metrology standard, not a
  compliance threshold specification.
- Toyota GR Supra display size/resolution context: [GR Deck project README](https://github.com/TBK-Labs/gr-deck#readme)
  describes the 8.8-inch 1280 × 480 screen and the 2020 base-model 6.5-inch
  800 × 480 exception. Confirm the installed vehicle's actual unit.
- SupraLink project context: [factory telemetry and UI evidence](SUPRALINK_FACTORY_TELEMETRY_AND_UI.md),
  [current five-page description](../native/supralink/README.md), and the
  [existing 1280 × 480 screenshots](screenshots/overview.png).
