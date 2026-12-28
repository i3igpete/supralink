# Trackday gauge readability: design guidance and concepts

This document turns the available human-factors evidence into design guidance
for SupraLink's five standard dashboard pages plus an experimental sixth
all-in-one Trackday page concept. It accompanies the
[interactive 1280 × 480 concept deck](previews/trackday-gauges.html). The
mockups are design studies, not production artwork, a safety certification, or
evidence of on-car validation.

## Design principles (quick reference for agents)

Read this list first before editing mockups or production dashboard code. Detailed
evidence, citations, signal caveats, and screenshot reviews follow below.

1. **Design Principle 1 — Match gauge form to the driver's question (bars/semicircles over full circles).**
   - **Source reasoning:** Liu & Shen (2025) found horizontal bars and semicircles outperformed full circular dials in timed reading; adding a pointer on top of a progress bar did not improve accuracy further. NHTSA DOT HS 812 360 matches analog/graded forms to range/trend and digits to exact values.
   - **iDrive implementation:** Default to a **prominent numeric readout + one simple horizontal bar** (or semicircle where footprint favors it, e.g., Overview boost). Avoid ~260–270° circular dials for quick-check engine vitals. Use sparse ticks (endpoints + key limits only) and do not layer a redundant needle on top of a filled bar.

   ![Principle 1 — Bad vs Good gauge form](previews/principles/p01-form.svg)

2. **Design Principle 2 — Size glyphs and units for real driver viewing distance, not desktop previews.**
   - **Source reasoning:** MIL-STD-1472H §§5.17.18.2 / 5.17.18.6 require ≥2.9 mrad (10 arcmin) minimum and 4.5 mrad (15.5 arcmin) preferred visible character/symbol height. SAE J1757-1 (§3.17, §3.33) notes `1280 × 480` is *addressability*, not PPI.
   - **iDrive implementation:** On the 8.8″ `1280 × 480` panel (~155.3 PPI, ~0.164 mm pitch), target **15 px min / 23 px preferred actual capital-glyph height** at 800 mm (see table below). Keep thick, high-contrast digits **and** adjacent units (`°F`, `°C`, `PSI`, `°CA`, `g`, `λ`, `s`) — never tuck tiny units inside rings where daylight glare erases them.

   ![Principle 2 — Bad vs Good glyph and unit sizing](previews/principles/p02-glyph-units.svg)

3. **Design Principle 3 — Group integrated signals tightly; separate independent tasks.**
   - **Source reasoning:** Wickens & Carswell (1995) Proximity Compatibility Principle (PCP, pp. 473–476, 491): high display proximity helps *Boolean* ("are all vitals safe?") and *computational* (`Coolant − Radiator ΔT`, `Oil Pressure` vs floor) integration; low display proximity protects independent reading.
   - **iDrive implementation:** On `06 · Trackday`, group the 4 critical vitals (`Oil Temp`, `Coolant Temp`, `Trans Temp`, `Oil Pressure` / `Diff Temp`) in one uniform 2×2 grid. Keep the **G-meter coaching plot** clearly separated on the left with a distinct shape and non-alert color scale.

   ![Principle 3 — Bad vs Good task proximity](previews/principles/p03-proximity.svg)

4. **Design Principle 4 — Minimize Information Access Cost (IAC) by keeping legends and status local.**
   - **Source reasoning:** Wickens & Carswell (1995, pp. 479–480, 487, 489; citing Milroy & Poulton, 1978 & Andre & Wickens, 1991): scanning distant panels/banners competes with working memory, especially during integration.
   - **iDrive implementation:** Place units, `Warn`/`Crit` ticks, modeled-floor RPM context, and **`STALE` / `NO DATA` / `NO SOURCE`** badges **inside the affected card**. When a global alert banner appears (like `supra-live`), **also highlight the triggering tile directly** so the eye never hunts for it.

   ![Principle 4 — Bad vs Good local alert status](previews/principles/p04-local-status.svg)

5. **Design Principle 5 — Use emergent features and dimensional integrality only when mapped to task meaning.**
   - **Source reasoning:** Wickens & Carswell (1995, pp. 480–482, 485–486): homogeneous aligned codes produce perceptual *alignment/symmetry* outliers automatically; a 2D `x,y` point speeds combined reading while exact axis numbers protect focused checks (Goettl et al., 1991).
   - **iDrive implementation:** On `04 · Ignition`, align all 6 cylinder bars on identical scales around one shared zero (`°CA`, never `°KW`). On `05 · G Meter` & `06 · Trackday`, keep the single 2D acceleration-vector plot (`0.5 / 1.0 / 1.5 / 2.0 g` rings + `L`/`R`/`+g`/`−g` labels + optional tracer persistence) paired with signed `LAT`, `LONG`, and derived `TOTAL` readouts (clamp `-0.00` → `0.00`).

   ![Principle 5 — Bad vs Good emergent alignment](previews/principles/p05-emergent-alignment.svg)

6. **Design Principle 6 — Combine heterogeneous cues inside one card with zero cue conflicts.**
   - **Source reasoning:** Wickens & Carswell (1995, pp. 482–483, 490; Stroop effect, MacLeod, 1991): combining *length + semantic color + number + badge* inside one object allows low-cost parallel reading — provided cues agree.
   - **iDrive implementation:** Card border, numeric color, bar fill, icon color, and status banners must **always** match the reading's actual state. Never show `"OK - ALL SYSTEMS NORMAL"` over amber tiles (`CalgonDD Boost`), green wheel outlines on hot/cold tires (`CalgonDD Tyres`), or normal bars filled solid red (`Sport HUD`).

   ![Principle 6 — Bad vs Good cue consistency](previews/principles/p06-cue-consistency.svg)

7. **Design Principle 7 — Enforce strict, state-driven color semantics (≤4 hues, zero decorative orange/red).**
   - **Source reasoning:** NHTSA DOT HS 812 360 caps codes at ≤4 with conventional warning meanings and redundant non-color cues. Wickens & Carswell (1995, pp. 484–485) show unique colors speed search (*low target-distractor similarity*). Real photos (`iDriveDeck` night amber, `pondntw` carbon red, `SupraMKV #71` red skin, `supra-live` red boost channel) prove decorative amber/red destroys alert pop.
   - **iDrive implementation:** Reserve colors strictly for state across every page — no decorative red/amber themes:
     - **Blue:** cold/warmup (`<176°F / 80°C`) & G-load underdriving (`≤0.90 g`).
     - **Green:** normal operating range & G-load `≥1.00 g` ref (explicitly non-alert).
     - **Amber (`Warn`):** approaching limit (pair with `Warn` label/threshold).
     - **Red (`Critical`):** limit exceeded (pair with `Crit`/`Critical` label/threshold).
     - **Muted gray + badge:** `STALE` / `NO DATA` / `NO SOURCE`.
     Standardize terminology on **`Warn`** and **`Critical`** (not `Caut` / `Hot`).

   ![Principle 7 — Bad vs Good color semantics](previews/principles/p07-color-semantics.svg)

8. **Design Principle 8 — Preserve visual momentum across sibling pages and units.**
   - **Source reasoning:** Wickens & Carswell (1995, p. 483; citing Woods, 1984 & Aretz, 1991): consistent spatial mapping eliminates mental transformations when switching views.
   - **iDrive implementation:** Keep identical units, left→right bar direction, `Blue/Green/Amber/Red` meaning, and G-meter ring scale/axis orientation across `Overview`, `Oil & Cooling`, `G Meter`, and `Trackday`. Preserve existing controller/swipe navigation and familiar page names.

   ![Principle 8 — Bad vs Good visual momentum](previews/principles/p08-visual-momentum.svg)

9. **Design Principle 9 — Eliminate clutter, decorative textures, and permanent settings rows.**
   - **Source reasoning:** Wickens & Carswell (1995, pp. 484–485, 489): elements within ~1° of visual angle without clear segregation degrade *both* focused and integrated reading. Every extra bezel/button competes on a short 480 px screen.
   - **iDrive implementation:** Use flat dark panels with calm spacing. Skip skeuomorphic bezels, gears, piston animations, carbon weaves, and background grids on driving screens (reserve rich schematics for parked/paddock views like `SYSTEM`). Keep infrequent controls (units, reset peaks, settings) in **Options menus**, not permanent bottom/side button rows.

   ![Principle 9 — Bad vs Good chrome and clutter](previews/principles/p09-clutter-chrome.svg)

10. **Design Principle 10 — Separate live, interpolated, stale, estimated, and unavailable data.**
    - **Source reasoning:** Human-factors honesty & SupraLink polling rules (`docs/DASHBOARD_POLLING.md`): a held or interpolated value must never masquerade as a fresh ECU sample, and missing data must never look like zero.
    - **iDrive implementation:** Tag held values **`STALE`** in muted gray; show **`--`** with **`NO DATA`** / **`NO SOURCE`** and blank/mute the fill track (never leave a bright scale under `--`, as in `Sport HUD`). Label forecasts/estimates clearly. Keep a compact transport/cadence indicator where helpful (e.g., `• MOST` / `• DME 24 HZ`). If animating a needle/bar between samples (`supra-live`), never interpolate numeric readouts, warning checks, peaks, or logs.

    ![Principle 10 — Bad vs Good data states](previews/principles/p10-data-states.svg)

11. **Design Principle 11 — Design for daylight contrast collapse and specular glare, not dark monitors.**
    - **Source reasoning:** SAE J1757-1 (§3.7, §4.1, Table 1A, Table E1, pp. 4, 11–12, 23–24, 35): ambient reflections collapse contrast ratio (`CR`) from `17.6:1` (`2.8 klx`) down to `5.6:1` (`10 klx`) and `2.0:1` (`45 klx` direct sun) under a 455 mm diffuse white-shirt reflection; windows/clothing form the VCSS (§4.1.2.2).
    - **iDrive implementation:** Never rely on hairline 1 px borders, faint gray ticks, or subtle dim zone fills alone to carry limits or state. Use thick, bright glyphs and solid active bar fills that survive glare streaks across the panel. Verify *every* color-on-dark pair (`Blue`/`Green`/`Amber`/`Red`/`Muted`), not only white-on-black.

    ![Principle 11 — Bad vs Good daylight glare resilience](previews/principles/p11-daylight-glare.svg)

12. **Design Principle 12 — Manage luminance balance, non-linear brightness, and off-axis / sunglass viewing.**
    - **Source reasoning:** SAE J1757-1 (§3.22, §3.31, §5.1–5.4, §6, pp. 7, 9–10, 24–28): keep display-to-surround luminance balance within **`10:1` to `1:10`**; perceived brightness scales ~cube root of luminance (dark RGB steps collapse); target clearly observable separation (`≥10 JND`, `> Δu'v' = 0.04` when cards don't touch); check `20°+` off-axis viewing cone extremes and static burn-in.
    - **iDrive implementation:** Keep dark backgrounds at night (no blinding full-white screens), avoid dim dark-red accents on black, separate states with *both* brightness and hue shifts, and validate with the 6-step parked-car checklist below (including polarized sunglasses, which SAE J1757-1 excludes).

    ![Principle 12 — Bad vs Good luminance balance](previews/principles/p12-luminance-balance.svg)

### Character-height reference (MIL-STD-1472H §§5.17.18.2, 5.17.18.6)

For the Supra's commonly described 8.8″ `1280 × 480` panel (~155.3 PPI, pixel
pitch ~0.164 mm; active area ~209 × 78 mm). Use **actual visible capital-letter
height**, not CSS `font-size`.

| Assumed eye-to-display distance | 2.9 mrad minimum | 4.5 mrad preferred |
| --- | ---: | ---: |
| 600 mm | 1.74 mm · 11 px | 2.70 mm · 17 px |
| 700 mm | 2.03 mm · 13 px | 3.15 mm · 20 px |
| 800 mm | 2.32 mm · 15 px | 3.60 mm · 23 px |

*(2020 base model 6.5″ `800 × 480` unit is ~143.5 PPI: 12/18 px at 700 mm,
14/21 px at 800 mm. Confirm installed unit before applying the 8.8″ figure.)*

### Parked-car optical validation checklist (SAE J1757-1)

1. **Night (`~10 lx`):** zero harsh cockpit glare; `Blue`/`Green`/`Amber`/`Red`/`Muted` distinct.
2. **Twilight (`~250 lx`, night dimming on):** foregrounds stay crisp during transition.
3. **Diffuse daylight (`~5–10 klx`):** check every color-on-dark pair and white-shirt VCSS reflections.
4. **Direct sunlight (`~45 klx`):** confirm hero digits, units, and bar fills survive a glare streak.
5. **Off-axis driver eye cone:** test from real seat position (center screen sits right of driver; default `20°` off-normal + extremes).
6. **Polarized sunglasses:** test manually on-car (excluded from SAE J1757-1 §1).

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
information and use, keeping glance demand low, treating color as supplementary
to other cues, and using ≤4 color codes with conventional meanings. It is
guidance, not a compliance standard.

**MIL-STD-1472H §§5.17.18.2 / 5.17.18.6** provide character/symbol visual-angle
sizing criteria (not minimum gauge diameters or card counts). Other provisions
have not been reviewed; this is not a compliance assessment.

**Wickens and Carswell (1995)** (*Human Factors*, 37(3), 473–494) formalize the
**Proximity Compatibility Principle (PCP)** from aviation/process-control
research—applied here as layout logic to be validated on-car.

**SAE J1757-1 (AUG2021 PropDft, superseding MAY2015)** defines optical
measurement methods and terminology for automotive displays (**methods, not
mandatory pass/fail thresholds**; excludes polarized sunglasses).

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
  vertical `CORRECTIONS` bars on a shared **top** zero line — which is
  **domain-correct for the B58 platform**, where per-cylinder timing
  corrections are always negative (ignition retard) and all `0.0°` is the
  ideal state. *(Note: do not confuse this with SupraLink's `04 · Ignition`
  page, which plots crank-angle deviation from the 6-cylinder median and can
  therefore be positive or negative.)* **Bad:** omits numeric scale endpoints
  (e.g., `−6°` / `−12°`) and omits `Warn`/`Critical` ticks or color coding
  (e.g., amber/red as retard grows).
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

### jza80aaa/supra-live — GR Supra 1280 × 480 suite (`v0.8.6`)

Checked `jza80aaa/supra-live` (`images/`, checked 2026-12-27). The README
explicitly states all screenshots and videos are **PC-rendered simulated data**
and that on-car operation and recovery of `v0.8.6` remain unverified. No
repository-wide open-source license is declared (see `THIRD-PARTY-NOTICES.md`),
so images are linked rather than copied. Notably, its needle animation
interpolates *only* visual motion between samples—numeric readouts, warning
checks, peaks, and USB logs stay uninterpolated (aligned with Principle 10).
[Project README and provenance](https://github.com/jza80aaa/supra-live).

![Supra Live DRIVE A center](https://raw.githubusercontent.com/jza80aaa/supra-live/main/images/center.png)
![Supra Live DRIVE B graph](https://raw.githubusercontent.com/jza80aaa/supra-live/main/images/graph.png)
![Supra Live DRIVE C twin](https://raw.githubusercontent.com/jza80aaa/supra-live/main/images/twin.png)
![Supra Live DRIVE D chrono](https://raw.githubusercontent.com/jza80aaa/supra-live/main/images/chrono.png)
![Supra Live caution alert](https://raw.githubusercontent.com/jza80aaa/supra-live/main/images/caution.png)
![Supra Live critical alert](https://raw.githubusercontent.com/jza80aaa/supra-live/main/images/critical.png)
![Supra Live SYSTEM engine schematic](https://raw.githubusercontent.com/jza80aaa/supra-live/main/images/engine.png)

- **`DRIVE A` (`center.png`).** **Good:** crisp transport/source indicator
  (`HSFZ · MOST · CDS · DoIP`), high-proximity pairing of `LAMBDA`/`FUEL RAIL`
  with target (`目標`), delta (`差`), `PEAK`, and dashed target line inside
  10 s sparklines (Principle 4), plus dark cockpit balance (Principle 12).
  **Bad:** **severe overall density and clutter (Principle 9)** — packs ~18
  live numbers, 2 trend sparklines, 3 thermal bars, 1 giant analog tach, a
  5-item top nav bar + 4 transport dots + version stamp (`v0.8.6 R10`), and a
  bottom control-hint strip (`回す 上部メニュー | PUSH DRIVE MENU`) into one
  `1280 × 480` frame; ~270° metallic-bezel tach wastes screen area and repeats
  RPM 3 ways (needle + `4420` + `PEAK 4420`) while shrinking digits
  (Principle 1); oscillating sparklines add moving ink with no `Warn`/`Crit`
  threshold bands; thermal strips (`油温`/`水温`/`吸気温`) show `MIN`/`MAX`
  but no `Warn`/`Crit` markers or green operating range; dim transport dots,
  version string, hairline gridlines, and tiny `−10`/`−6.7` axis ticks fade in
  daylight glare (Principle 11); decorative red on the `DRIVE` tab and tach
  needle collides with `CRITICAL` red (Principle 7).
- **`DRIVE B` (`graph.png`).** **Good:** textbook PCP alignment — 3 synced
  `−10 s .. 0 s` sparklines share time axes, target lines, and right-aligned
  `目標`/`差`/`PEAK` columns. **Bad:** **extreme data-table overload
  (Principle 9)** — 3 multi-line charts + 6 right-column values + 3
  `目標`/`差`/`PEAK` columns + 5 bottom cards + 2 full-width chrome bars put
  25+ elements on screen simultaneously (strictly paddock/passenger log
  density, not mid-corner glanceable); repeated tiny axis ticks and dashed
  gridlines add visual noise; uses **red** for normal `BOOST` (`1.03 bar(g)`
  below `1.08` target), colliding directly with `CRITICAL` red (Principle 7).
- **`DRIVE C` (`twin.png`).** **Good:** symmetrical `BOOST` + `RPM` dials with
  a cyan target bug on the boost ring. **Bad:** two giant brushed-metal bezels
  **waste ~60% of the 1280 × 480 width** while burying `OIL TEMP`/`COOLANT`/
  `INTAKE` in tiny bare text with **no range bars or limits**; redundant analog
  + digital + `PEAK` duplication across both dials; the `BOOST` needle
  directly covers its own `1.0` scale label (overlap confusion, Principle 9);
  red needles + red `DRIVE` tab mimic warning color (Principle 7).
- **`DRIVE D` (`chrono.png`).** **Good:** explicitly labels **`OIL PRESS 3.20
  bar abs`** (corroborating our `DME 4436` abs-vs-gauge caveat!). **Bad:**
  **worst-in-set clutter & target-distractor similarity (Principles 1, 2, 7, 9,
  11)** — faux leather stitching, thick brushed-metal frames, fake hex bolts,
  exposed **animated gears**, **planetary cogs**, and **miniature reciprocating
  pistons** compete directly behind moving needles; microscopic triple sub-dial
  crams `OIL`/`WTR`/`SOC`/`FUEL` into one circle with unreadable `130` red
  limits (fails MIL-STD-1472H); `IAT`/`PRE`/`TGT` squeezed into cramped
  corners; 6+ simultaneous hues (cyan, yellow, blue, red, gold, white) violate
  NHTSA's ≤4-color limit.
- **Alerts (`caution.png` & `critical.png`).** **Good:** strong redundant
  color + text + threshold + full-screen frame (`BOOST WARNING · 注意 1.15
  bar(g) 以上` amber; `BOOST CRITICAL · 警告 1.65 bar(g) 以上` red). **Bad:**
  **classic IAC miss (Principle 4)** — the actual **`ブースト` (`1.30` /
  `1.77 bar(g)`) tile stays plain white** with no local amber/red highlight,
  forcing the driver to read the bottom banner and hunt back to the card; all
  18+ surrounding values, sparklines, and the red `DRIVE` tab stay at full
  visual loudness instead of receding behind the alert (Principle 9).
- **`SYSTEM` (`engine.png`, parked view).** **Good:** strong educational
  paddock schematic linking highlighted `04` cylinder across diagram and data
  table, honestly labeled `模式表示`. **Bad:** heavy 3D cutaway pistons/crank
  + 4×6 numeric table + 8-item bottom part strip + top chrome bar remain dense
  even for parked diagnostics; uses `°KW` instead of `°CA` (Principle 5).

### Consolidated Good / Bad comparison matrix (Pass 2 — all 12 sample sets)

Cross-checked against **Liu & Shen (2025)**, **NHTSA DOT HS 812 360**,
**MIL-STD-1472H**, **Wickens & Carswell (1995)**, and **SAE J1757-1 (2021)**.
Use this matrix alongside the **12 Design principles** at the top before
revising `docs/previews/trackday-gauges.html`.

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
| **NBTFoundry/nf-gauges** (test build, not on-car) | Calmest contrast; `• DME 24 HZ` pill; B58-correct top-zero negative retard bars | Zero chromaticity jump (`Δu'v' = 0`) on white bars; ~260° arcs; omitted units/endpoints |
| **pondntw/id6-deck-mods** (rendered preview) | Upgrades vitals to bars; adds `LAT`/`LONG`, warmup timer, RPM guide | Bright orange-red on all healthy items destroys `Warn`/`Crit`; dim red headers |
| **SupraMKV `#71`** (real A90 GR Supra 8.8″ photos) | Bold hero digits survive sun; labeled G rings + `CDS` source; `--` key-off | Decorative red/blue skins break visual momentum; tiny `°C` units; `-0.00 g`; `1.0 bar @ 0 rpm` caveat |
| **jza80aaa/supra-live** (`v0.8.6`, PC sim) | Source pill (`MOST`); target+delta sparklines; raw-only alerts/logs; `bar abs` label | Severe clutter across `DRIVE A–D` (bezels, spinning gears/pistons, 18–25+ elements); alert leaves tile white; red normal boost collides with `CRITICAL`; 6+ hues; `1.0` overlapped |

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
