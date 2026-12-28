# Regional behavior

The Japanese v1.01 (`SCPS_150.09` / `CORE_JP`), North American v1.10 (`PBPX_955.03` / `CORE_US`)
and European v2.00 (`SCES_502.94` / `CORE_EU`) discs carry separate boot programs and separate
loaded CORE images. A revision number alone does not predict which release differs: the Japanese
and North American loaders share NTSC video timing while embedding different startup pictures, and
CORE separates Japan, North America and Europe across timing, language, physics, HUD, audio and
save rules.

## Display timing and image allocation

The [startup display](../src/loader/splash.cpp) selects the following constants.

| Setting | Japan and North America | Europe |
| --- | ---: | ---: |
| Video standard | NTSC | PAL |
| Window | 640 × 448 | 640 × 512 |
| Allocation for the inflated texture set | 256 KiB | 512 KiB |
| Fade steps per end | 15 | 12 |
| Hold steps | 120 | 100 |
| Last counter value (inclusive) | 150 | 124 |

Each step requests two vertical blanks. At nominal video rates, the hold spans `240 / 60` or
`200 / 50` seconds (4 s in either case), while each fade spans `30 / 60` (0.50 s) or `24 / 50`
(0.48 s), a 20 ms difference from integer step counts. These figures count requested waits in the
drawing loop rather than measured wall-clock transitions. The
[boundary example](systems/boot-and-display.md#brightness-at-the-boundaries) traces the inclusive
zero-brightness endpoint.

## Transition marks

The [transition class](../include/core/race/transition_object.h) gates its mode, timer and blink
counter behind `TRANSITION_HAS_MARK` and `TRANSITION_HAS_MODE` in North America and Europe; Japan
omits those fields. In [transition dispatch](../src/core/race/transition_object.cpp),
`startTransition()` accepts and stores the mode argument in North America and Europe while Japan
takes only the effect. Reset initializes the delay timer to 180 in North America and 150 in
Europe. `TransitionObject::drawMark()` decrements and returns early while the timer remains
positive, so 180 US or 150 European calls return before the next call draws for the first time
(3 s at one call per video tick). Subsequent color toggling tests bit 5 of the incremented blink
counter, running 31 calls (counts 1 through 31) before the first flip at count 32 in both
releases.

## Frame rate and picture height

CORE defines PAL at 50 Hz and 512 lines in Europe, and NTSC at 60 Hz and 448 lines in Japan and
North America ([video constants](../include/core/system/video_mode.h)). Its own
[startup fade](../src/core/race/game_object.cpp) (`showStartupFrame()`) shares the fade and hold
constants with the loader but terminates on strict `< 150` (NTSC) or `< 124` (PAL) rather than the
loader's inclusive endpoint, leaving the final drawn brightness at `1/15` or `1/12` before a
separate clear (see [boot display handoff](findings.md#boot-display-leaves-a-different-picture-on-the-page-core-reads)).

Text layout assumes a 448-line coordinate space. Europe scales vertical positions and line spacing
by `512 / 448` ([text layout](../src/core/graphics/text_layout.cpp),
[spacing](../src/core/graphics/text_dispatch.cpp)) and divides menu text height by 200 rather than
240 ([menu text](../src/core/menu/item.cpp)).

### Nominal counts and steps

Frame-counted intervals carry separate NTSC and PAL counts to approximate equal elapsed durations;
exact trigger ticks depend on each loop's pre- or post-increment test:

| Interval or step | Japan and North America | Europe | Nominal timing |
| --- | ---: | ---: | --- |
| [Arcade attract idle limit](../src/core/menu/arcade_attract.cpp) (`AttractFrames`, fires on `>`) | 3,600 (expires on 3,601) | 3,000 (expires on 3,001) | 60 s |
| [Prize counter starting delay](../src/core/rewards/prize_counter.cpp) (`START_FRAMES`) | 90 (enters `Running` after call 91) | 75 (enters `Running` after call 76) | 1.5 s |
| [Oil change cylinder pause](../src/core/menu/oil_change_cylinder_flag.cpp) (`--delay < 0`) | 60 (61 tests) | 50 (51 tests) | 1 s |
| [Garage button blink interval](../src/core/menu/button.cpp) | 30 | 25 | 0.5 s |
| [Post-movie fade to black](../src/core/menu/menu_movie_play.cpp) | 30 | 25 | 0.5 s |
| [Race message blink period](../src/core/hud/race_display_timing.h) | 24 | 20 | 0.4 s |
| [Dashboard lamp 8-bit accumulator step](../src/core/hud/instrument_draw.cpp) (mean wrap spacing) | +21 (~12.19 frames) | +25 (10.24 frames) | ~0.203 s / ~0.205 s |
| [Prize car spin per frame](../src/core/rewards/hud_geometry.cpp) | 0.35° | 0.42° | 21° per second |

Two oil-change wipes in `TwoChildItem::onUpdate()` step `level` by `0.01f` until strictly
`< 0.0f` or `> 1.0f`, without guaranteeing an exact 100-frame count under binary floating-point
accumulation. The dashboard lamp counter adds 21 or 25 modulo 256 per frame, so `256 / 21 ≈ 12.19`
and `256 / 25 = 10.24` are average wrap intervals rather than fractional frame events. In
`PrizeCounter::update()`, the per-frame speed ceiling `142345.13f` is clamped before multiplying
by the scale factor (1–3), so scaled increments reach up to `427,035.39` per frame at scale 3;
running at 50 Hz rather than 60 Hz still makes Europe five-sixths as fast per second at equal
scale (see [prize counter speed ceiling](findings/rng-and-prize-cars.md#the-prize-counters-speed-ceiling-is-applied-before-its-scale)).

For nonzero animation rates, `PrizeModel::fixup()` in
[prize context](../src/core/graphics/prize_context.cpp) converts the rate into a per-frame step by
computing `60 / rate` in Japan and `rate / VideoFrameRate` in North America and Europe. At rate
60, the resulting steps are 1 in Japan, 1 in North America and `60 / 50 = 1.2` in Europe; at rate
30, they are 2 in Japan, 0.5 in North America and 0.6 in Europe. Agreement at rate 60 therefore
holds between Japan and North America, not Europe.

## Languages, units and files

CORE defines seven language indices ([language info](../src/core/system/language_info.cpp)). The
selected index chooses text translations, physical units and, outside Japan, the course directory
([selection dispatch](../src/core/menu/race_units_dispatch.cpp),
[unit conversions](../src/core/race/race_units.cpp)).

| Number | Code | Language | Courses | Distance | Power | Torque |
| ---: | --- | --- | --- | --- | --- | --- |
| 0 | `JP` | Japanese | `courses/JP` | km | PS | kgf.m |
| 1 | `US` | American English | `courses/US` | miles | HP | ft.lb |
| 2 | `BR` | British English | `courses/UK` | km | BHP | kgf.m |
| 3 | `FR` | French | `courses/EU` | km | CV | kgf.m |
| 4 | `GR` | German | `courses/EU` | km | PS | kgf.m |
| 5 | `IT` | Italian | `courses/EU` | km | BHP | kgf.m |
| 6 | `SP` | Spanish | `courses/EU` | km | BHP | kgf.m |

HP, BHP and CV all multiply power in PS by `0.98619`. Region 0 (km, kW, NM) is selected only as a
fallback when the language index lies outside 0–6 (for example synthetic index 7, for which
`LanguageInfo::getCode()` returns null even though `isEuropean()` returns 1). Japan stays fixed at
index 0, reads courses from `courses/` ([course files](../src/core/race/course_files.cpp)) and
loads race menus from `menu/JP/`, whereas North America and Europe interpolate the language code
via `loadRaceMenuPmb()` ([race menus](../src/core/menu/race_menu_page.cpp)). North America starts
at index 1.

Europe starts at index 2 and runs its language branch in [CORE main](../src/core/main.cpp) after
`startRaceModules()` and before the opening path. It checks saved memory-card state first
([saved language read](../src/core/menu/memorycard/read_menu.cpp)) and
opens the [language menu](../src/core/menu/language_control.cpp) (offering indices 2 through 6)
when no saved language is found or after a failed load dialog. Only Europe selects its
[product configuration](../src/core/garage/car_database_open.cpp) by language: `product.gcf`
for Japanese, `product_us.gcf` for American English and `product_eu.gcf` for indices 2 through 6.

The car/part parameter databases and string tables use `database/paramdb.db`,
`database/paramstr.db` and `database/paramunistr.db` in Japan, with `_us` or `_eu` suffixes before
the extension in North America and Europe.

The file `text/realtime.dat` stores sorted keys and one translation block per language. The
[message catalog](../src/core/menu/message_catalog.cpp) replaces an active pointer only when a
key is present with nonzero length, keeping whatever text was previously loaded otherwise (see
[empty translation retention](findings/regional-revisions.md#an-empty-translation-can-preserve-the-previous-language)).
In [race display messages](../src/core/menu/race_display_messages.cpp), the 18 base keys
(`RACE_NOTICES`) are compiled in Japan as well as North America and Europe, while the 38
additional `RACE_LABELS` and `DISPLAY_MESSAGES` keys are added outside Japan and translation
lookup itself in `message_catalog.cpp` is guarded outside Japan. Texts for the
[memory card](../src/core/menu/memory_card_messages.cpp) (`MemoryCardKeys`) and
[race menu](../src/core/menu/race_menu_text_messages.cpp) (`RaceMenuTextKeys`) are translated only
outside Japan, and only Europe adds the sixth option key `SETTING_UNIT_LAPS`
([setting messages](../src/core/menu/setting_messages.cpp)). In
[prize rank creation](../src/core/rewards/gtmode_trophy_control.cpp) (`createRankItem()`), Europe
prints translated ranks and uses a single space `" "` (not an empty string) when no rank applies,
whereas Japan and North America print `1st`, `2nd`, `3rd`, `4th` and `Next, let's do your best.`

The single-byte text decoder in [text encoding](../src/core/graphics/text_encoding.cpp) reads
Japan as ISO 8859-1 (leaving `0x80–0x9f` empty) and adds a Windows-1252-style table in North
America and Europe (placing the euro sign at `0x80`); individual message catalogs also carry
encoded byte sequences outside plain ASCII. Dates follow the selected language: Japan formats
year-month-day everywhere, while North America and Europe use year-month-day only for Japanese and
day-month-year for all other languages including American English
([result text](../src/core/menu/result_text.cpp)). The
[data logger track list](../src/core/menu/logger_modes.cpp) places day first in every
language outside Japan.

### Showroom measured torque uses the power factor

`ShowRoomCar::peakTorque()` ([showroom car](../src/core/race/show_room_car.cpp)) treats measured
curve torque separately from rated database torque
([equipment labels](../include/core/garage/equipment_records.h)). Outside Japan, the measured peak
in kgf.m passes through `RaceUnits::power()` rather than `RaceUnits::torque()`, while displaying
with `RaceUnits::torqueLabel()`. Under American English (region 2), a measured peak of 30.0 kgf.m
computes integer output `int(30 * 10 * 0.98619) = 295` (formatted as 29.5 ft.lb), whereas a rated
input of 300 passes through `torque()` as `int(300 * 7.2329 + 0.1) = 2170` (217.0 ft.lb). In
British English (kgf.m), the same 30.0 peak produces 295 (29.5 kgf.m); in Japanese and German the
power factor is 1.0, so 300 displays as 30.0. See
[showroom measured torque](findings/regional-revisions.md#showroom-measured-torque-takes-the-power-conversion-path).

## Cars by language and random prizes

Eight substitution rows cover six original car codes in
[regional car codes](../src/core/garage/car_database_open.cpp): British English substitutes three
Vauxhall codes for their Opel counterparts, American English prepends `dodge_` to the Oreca Viper,
and `s2000_99` (plus its extended entry) maps to `s2000_a_99` in American English and `s2000_e_99`
in languages 2 through 6. Japan applies no substitutions. Outside Japan, when a prize car code is
replaced, `playRaceEndingTrigger()` and `loadAwardCar()` in
[award car control](../src/core/rewards/car_get_control.cpp) leave its paint index at `~0U` and
draw a random paint slot instead (see
[prize paint discard](findings/rng-and-prize-cars.md#replacing-a-prize-car-can-discard-its-specified-paint)).

North America and Europe also evaluate per-car regional visibility flags in
[regulation database](../src/core/garage/regulation_database.cpp) (`isCarHiddenByRegion()`): odd
codes restrict a car to one language group (British, American, European or Japanese) and the next
even code hides it there. Hidden cars are omitted from dealer lists, arcade car lists and grid
preset selection ([grid presets](../src/core/race/race_information.cpp)). If a requested grid size
exceeds the number of visible entries in a preset pool, the three releases diverge conditionally:

- Japan hides no entries and re-draws from the whole pool once exhausted.
- North America marks hidden entries used without decrementing its remaining-free counter, so a
  pool with no remaining visible entries has no free slot left to match
  ([US grid exhaustion](findings/regional-revisions.md#a-hidden-preset-can-exhaust-the-us-grid-search-before-its-counter-reaches-zero)).
- Europe decrements its remaining counter for hidden entries as well; once that counter reaches 0,
  the raw draw bypasses the used mask and can select hidden entries.

A [license test](../src/core/menu/license_test_launch.cpp) specifies a fallback car. North America
and Europe substitute the fallback car in British English when the primary car is hidden; the
[label page](../src/core/menu/gtmode_race_items.cpp) prints the fallback car's name only in
Europe across any language that hides the primary car. Model and trim strings add a third British
English column outside Japan ([entry options](../src/core/garage/equipment_construction.cpp)), and prices and
prize money multiply by 100 in Japanese.

Japan draws prize cars, trophies and paint colors from the general RNG. North America and Europe
use the dedicated [garage generator](../src/core/garage/garage_random.cpp) (`garageRandomAt()`),
which is seeded from R5900 `Random`, persisted in garage state and advanced across menu and award
updates (`playRaceEndingTrigger()` in [car_get_control.cpp](../src/core/rewards/car_get_control.cpp),
`TrophySelection::selectRandom()` in [trophy_item.cpp](../src/core/rewards/trophy_item.cpp) and
`TrophyGetControl::runPage()` in [trophy_get_control.cpp](../src/core/rewards/trophy_get_control.cpp)).

## Running and restarting a race

In [race_ps2_base.cpp](../src/core/race/race_ps2_base.cpp), the Japanese race loop repeats
whenever retry is requested, while the North American and European race loop takes an explicit
retry-permission argument. The menu launchers in [race_launch.h](../include/core/menu/race_launch.h)
all pass 1 for that argument.

Stability control and traction control apply to non-garage cars in arcade races, free runs and
two-player battles in every release; only Europe also applies them to the car of a
[time trial](../src/core/race/race_time_state.cpp). After a time-trial or
[license demo](../src/core/menu/license_test_launch.cpp), North America and Europe restore the
player's transmission choice immediately, whereas Japan leaves the demo's gearbox setting active
until the next race start resets it. During rolling starts under AI control, North America and
Europe hold the player car's gearbox for 0.2 s ([car status](../src/core/race/driver_target.cpp)),
while Japan does not. Leaving a top-speed machine test from the pause menu while moving finishes
the run with the highest speed reached so far ([machine test restart](../src/core/race/race_machine_test.cpp)),
after which the [result screen](../src/core/menu/result_machine_test.cpp) waits 5 s in Japan and
0.1 s in North America and Europe.

## Race notices

Race events posted to the HUD use the IDs in [race_event_ids.h](../include/core/race/race_event_ids.h).
North America and Europe insert event 14 to carry a lap or sector time inline, shifting every
subsequent event ID up by 1 relative to Japan. In Japan, the race stores the time on the car and
the display reads it from there ([timing notices](../src/core/hud/timing_time_diff.cpp),
[HUD notice reader](../src/core/hud/race_notice_events.cpp)).

Because Japan reads the time back from car state, replays also populate that field there while
North America and Europe suppress replay time storage and time-gap deltas. Inside
`sendLapNotice()`, the call to `improveTime()` runs before Europe's early return for suppressed
records; when `record` is true, a lap entry is still appended even if the lap is invalid, while
best-lap and finish processing remain gated on validity. `sendSectorNotice()` enforces its own
validity gate, and Japan omits only the later early return for suppressed lap records rather than
all suppression. Europe emits no lap, sector or speed notices for ghosts.

[Race intros](../src/core/hud/race_notice_events.cpp) display `QUALIFY` in free practice, `DEMONSTRATION` in time-trial or license demos and
`REPLAY` in other replays; Japan and Europe blink the title for 2 or 4 s while North America
clears it before drawing. Races whose name is a single dash have no title end time in Japan, while
Europe terminates them.

The [race display advance](../src/core/hud/race_notice_events.cpp) checks one finishing car per
frame in Japan and every car in North America and Europe. Japan draws the start sign only while
driven, whereas North America and Europe draw it in replays as well. At the end of a split-screen
battle, North America and Europe print the translated winner string on the winning viewport only.
Japan prints `PLAYER 1 WIN!` or `LOSE` on the first viewport, sharing one once-per-race display
guard across viewports that evaluates viewport 0 ahead of viewport 1; the second viewport shows
the ordinary finish sign when player 2 wins. Winner banners persist for 4 s.

## Equal times and speeds

In Japan and North America, a new time equal to an existing record inserts ahead of the older
entry (`<=`); in Europe it inserts strictly after (`<`). This holds across
[arcade event times](../src/core/garage/event_times.cpp),
[license records](../src/core/garage/license_record.cpp),
[machine test records](../src/core/garage/machine_test_record.cpp),
[free run records](../src/core/garage/time_attack_record.cpp),
[time trial records](../src/core/garage/trial_record.cpp) and best-lap ghost replacement in
[replay events](../src/core/race/replay_events.cpp). In a full six-slot table
`[1:00.000, 1:01.000, 1:02.000, ...]` where the last slot is tied, Japan and North America evict
the old final entry while Europe returns −1 and keeps the table unchanged (see
[Europe license tie rejection](findings/regional-revisions.md#a-full-license-table-can-reject-a-tie-in-europe-alone)).
Other record structures carry their own sentinels and bounds.

Machine-test top speeds are stored as integers in units of `0.00001` m/s. Europe compares those
integers directly, whereas Japan and North America convert stored entries back to `float`, where
single-precision rounding can collapse close values.

## Ghosts and replays

License tests, time trials, machine tests and free runs keep the session's best lap as a saveable
ghost. When writing a ghost file, Europe replaces the live car and driver options with the
snapshot captured alongside the lap ([race free run](../src/core/race/race_free_run.cpp),
[race solitaire](../src/core/race/race_solitaire.cpp),
[solitaire state](../include/core/race/solitaire_state.h)): parts, settings, car condition,
gearbox, steering assist, stability control and traction control. North America restores the
gearbox setting alone and Japan saves the current car state unchanged. Europe also places that
saved car onto the grid during data-logger playback
([solitaire replay settings](../src/core/race/race_solitaire.cpp)).

Europe zero-initializes [ghost storage](../src/core/race/ghost_storage.cpp) on allocation, while
Japan and North America leave allocated memory unzeroed. Outside Japan, loading a replay frame
resets wheel contact state; separately, `restoreCarReplay()` in
[replay events](../src/core/race/replay_events.cpp) explicitly preserves four live race-header
words across the image copy and rebinds all 36 parameter curve table pairs to local arrays.

## Boost and tire wear in two-player races

Battle boost stretches the trailing car's time step inside
[battle assist](../src/core/race/battle_assist.cpp) and
[gap compensation](../src/core/race/gap_compensation.cpp) when boost is enabled, the car has not
finished and pit bit `0x10` is clear:

| Preset | Maximum boost | Ramp start | Full boost |
| --- | ---: | ---: | ---: |
| 1 (low) | 15% | 20 m behind | 1,000 m |
| 2 (high) | 20% | 10 m behind | 200 m |

When active and not blocked by the finished or pit-bit guards, a car a full lap behind receives
the full preset boost. At a 510 m gap on the same lap, preset 1 gives half of 15% (factor 1.075)
and preset 2 saturates at 1.2. Japan maps every nonzero split-screen boost setting to preset 2 in
[battle 2P settings](../src/core/race/dynamics_conductor_battle_2p.cpp) (`battle2PSettings()`).
In races with more than two cars, chained gap factors multiply down the field
([step loop](../src/core/race/conductor.cpp)): Europe caps the
chained factor at 1.3 **before** applying the settings scale, North America caps link battles at
`1 + preset`, and Japan applies no cap.

When tire wear is active, signed wear coordinates run relative to zero
([tire state](../src/core/race/tire_state.cpp), [battle assist](../src/core/race/battle_assist.cpp),
[wheel grip](../src/core/race/wheel_grip.cpp)). Every preset starts at −20,000 (6% below peak
grip), reaches peak grip (1.0) at coordinate 0 after 20,000 accumulated units, and then degrades:

| Signed wear coordinate (relative to 0) | Preset 1 | Preset 2 | Multiplier before surface floor |
| --- | ---: | ---: | ---: |
| Fresh start | −20,000 | −20,000 | 0.94 |
| Peak grip reached | 0 | 0 | 1.00 |
| Plateau end (100,000 / 60,000 units from start) | 80,000 | 40,000 | 1.00 |
| 5% loss mark | 300,000 | 150,000 | 0.95 |
| Maximum wear (30% loss) | 420,000 | 210,000 | 0.70 |

`applyWearGrip()` validates that maximum wear is nonzero and pit bit `0x10` is clear, then floors
the resulting multiplier against surface grip index 11 rather than guaranteeing a 30% loss on every
surface (see [tire below fresh range](findings.md#a-tire-below-the-fresh-range-gets-a-different-grip-value-from-a-fresh-tire)).
Split-screen battles use preset 1 in Japan and preset 2 in North America and Europe; link battles
use preset 2 outside Japan. Dirt courses disable wear in both modes.

## Race display and dials

The embedded race display occupies `0x7468` bytes in Japan and `0xa47c` bytes in North America and
Europe ([display bank](../include/core/hud/display_bank.h)), a `0x3014`-byte delta driven largely
by the three analog meters whose two dial buffers expand from `0x1000` bytes each in Japan to
`0x1800` elsewhere ([race meter](../include/core/hud/race_meter.h)).

Japan draws each dial once with antialiased edges and draws the needle twice, offsetting the
second pass by a quarter line at half alpha ([round_meter_dial_tex.cpp](../src/core/hud/round_meter_dial_tex.cpp)).
North America and Europe render both in eight blended passes offset by up to half a pixel, and
step the [needle](../src/core/hud/round_meter_dial_tex.cpp) across eight equal angles from its current
heading by its last-frame delta (a needle that rotated from 90° to 98° draws at 99° through 106°).

| Dial parameter | Japan | North America and Europe |
| --- | --- | --- |
| Tick ring width (in dial radii) | 0.01 | 0.03 |
| Filled tick fraction on [tachometers](../src/core/hud/race_tachometer.cpp) | 75% | 85% |
| Filled tick fraction on [speedometers](../src/core/hud/race_onboard_speedmeter.cpp) | 60% | 85% |
| Tick spacing on mph dials | 10 mph | 5 mph |
| Tick spacing on km/h dials | 10 km/h | 10 km/h |
| Upper scale limits (mph) | 100, 150, 200 | 120, 160, 200 |
| Upper scale limits (km/h) | 180, 240, 320 | 180, 240, 320 |

The [HUD overlay](../src/core/hud/race_notice_events.cpp) spans the full surface in Japan and a
fixed 640 × 448 space elsewhere (extended by one-sixth on each side in wide mode). While driving,
Japan draws every indicator including pedals and steering; North America and Europe omit pedals
and steering while driving and respect the option setting in replays. Labels are fixed English in
Japan and catalog-translated elsewhere ([display visibility](../src/core/hud/race_notice_events.cpp)).
Japan caps [position labels](../src/core/hud/instrument_draw.cpp) at `1st`–`9th` (clamping
later places to `9th`) while North America and Europe support twelve places. Odometers and trip
meters follow the chosen distance unit outside Japan (`1 mile = 1.6 km` in
[car motion](../src/core/race/car_motion.cpp)) and stay in kilometres in Japan. Result pages
likewise fix km/h and English labels in Japan and localize both elsewhere
([result text](../src/core/menu/result_text.cpp), [result panel](../src/core/menu/result_panel.cpp),
[result readout](../src/core/race/race_link_battle.cpp)).

## Data logger

`LoggerRaceGraph::drawGrid()` and `drawDistanceScale()` in
[logger graph](../src/core/menu/logger_graph.cpp) select units by compiled region rather than
selected language, so Europe plots kilometres even in British English and North America plots
miles in any language.

| Graph element | North America | Japan and Europe |
| --- | --- | --- |
| Fine vertical grid spacing | `25.145937f` m (1/64 mile) | 25 m |
| Strong vertical grid spacing | `100.58375f` m (1/16 mile) | 100 m |
| Distance labels | `(tick & 15) == 0`, integer distance divided by 1,600 | every 100 m |
| Horizontal grid lines | 25 mph | 25 km/h |
| Speed labels | every 100 mph | every 100 km/h |
| [Cursor readout](../src/core/menu/logger_graph.cpp) | thousandths of a mile, tenths of an mph | tenths of a metre, tenths of a km/h |

The graph height is 268 lines in NTSC and 306 in PAL. When comparing two traces, channel 0 labels
appear on the left and channel 1 on the right; with only one trace loaded, Japan keeps its label
on the left while North America and Europe place it on the right.

`replayLapCount()` in [logger_graph.cpp](../src/core/menu/logger_graph.cpp) bounds both channel
scans at `secondChannelState + 1`. Japan returns channel 0's count directly. Outside Japan, the
minimum skips zero counts, so if both valid lap counts are 0, the initial bound survives (for
limit 4 and counts 0 / 0, Japan returns 0 while North America and Europe return 4). Logger
scissoring clamps to fixed 640 × 448 in Japan and to the active surface size elsewhere
([logger render](../src/core/menu/logger_render.cpp)).

## Controllers and screen position

Each car stores small-motor, large-motor and wheel-force targets
([car physics](../include/core/race/car_physics.h)). While AI drives or the car is in the pits,
Europe explicitly submits resting levels `(0, 0, 128)` ([lap status](../src/core/race/control_tuning.cpp)),
whereas Japan and North America skip the write. On the receiver side,
[pad_poll.cpp](../src/core/system/pad_poll.cpp) clears its local request record on poll
and transmits actuator updates only when the outgoing record changes; those two steps (submission
vs local poll reset) are separate mechanisms rather than an observed actuator capture.

The key-configuration screen carries 31 key icons in Japan and 41 in North America and Europe
(adding alternate face buttons and six wheel buttons,
[key tables](../src/core/menu/key_config_tables.cpp)) across ten pad rows and seven wheel rows
([row draw](../src/core/menu/key_config_tables.cpp)).
Japan infers wheel presence from device type, whereas North America and Europe track an explicit
wheel flag refreshed on page update ([key config input](../src/core/menu/key_config_tables.cpp)).
USB wheel mappings bind 10 buttons in Japan and 12 elsewhere with different button numbering
([steering input](../src/core/system/wheel_update.cpp)).

Only Europe exposes screen-position sliders on the options menu: `makeHorizontalSlider()` and
`makeVerticalSlider()` in [option sliders](../src/core/options/option_sliders.cpp) pass bounds
`−16` and `17` (inclusive range `−16` through `16`), and
[entry transfer](../src/core/garage/entry_transfer.cpp) doubles both saved offsets before calling
`pglDisplayPosition()` ([pgl_display.cpp](../src/core/graphics/pgl_display.cpp)). Both fields are
stored behind the saved [garage options](../include/core/garage/garage_records.h) and reset to 0
by [option defaults](../src/core/menu/option_port_selection.cpp).

## Memory card and passwords

| Field | Japan | North America | Europe |
| --- | --- | --- | --- |
| [CORE save directory](../src/core/system/race_iop_load_modules.cpp) | `BISCPS-15009` | `BASCUS-97102` | `BESCES-50294` |
| [Passcode region field](../include/core/system/passcode.h) | 0 | 0 | 1 |
| [Save timestamp source](../src/core/menu/memorycard/file.cpp) | CD/DVD clock (`sceCdReadClock`) | `readSystemClock()` | `readSystemClock()` |
| [Replay save titles](../src/core/menu/memorycard/file.cpp) and [labels](../include/core/menu/memorycard/labels.h) | fixed | translated | translated |

North America's boot loader uses `PBPX-95503` ([loader filename](../include/loader/filename.h)),
matching its boot ELF rather than CORE's `BASCUS-97102` save directory. Japan retries the drive
clock up to four times and zeroes both timestamps either after four failed reads or after a
successful read with a nonzero clock status byte (see
[Japan clock zeroing](findings/regional-revisions.md#japan-can-zero-both-save-timestamps-after-a-successful-clock-call)).
When no card is inserted in either slot, Japan displays
[`Please Insert Memory Card (8MB)`](../src/core/menu/memorycard/operation.cpp) while
North America and Europe leave the line blank.

Saved option records carry 112 trailing reserved bytes in Japan, 108 in North America and 100 in
Europe (which allocates 8 bytes for horizontal and vertical display offsets). The replay camera
setting sits 4 bytes later in Japan ([replay settings](../include/core/race/replay_settings.h)).

## Menus

`runArcadeSession()` ([arcade sessions](../src/core/menu/arcade_sessions.cpp)) allocates a
64-byte-aligned shortmenu heap of `0x300000` bytes in Japan and `0x380000` bytes in North America
and Europe, with Europe passing 16 fewer bytes (`0x37fff0`) to `allocShortmenuHeap()`. North
America and Europe decode course and class thumbnails from `stream/course.ipic`
([arcade flow](../src/core/menu/ipic_control.cpp), [ipic decoder](../src/core/menu/ipic.cpp)),
whereas Japan loads page items directly ([ipic control](../include/core/menu/ipic_control.h)).
`gtmodePageCallbacks` ([page callbacks](../src/core/menu/garage_panel_factories.cpp)) inserts
`menu_dealer` immediately after `menu_car_goods` outside Japan (10 entries vs 9 in Japan), and
[car goods button list](../src/core/menu/garage_panel_factories.cpp) omits Opel in British English
and Vauxhall in every other language. The Japanese [short menu](../src/core/menu/shortmenu_control.cpp) always offers replay
saving, whereas North America and Europe gate the item through
[shortmenu item checks](../src/core/menu/shortmenu_control.cpp).

European recorded demos carry a `_p` suffix for 50 Hz playback, and British English selects its
own opening demo `L0S0001_uk_p` ([demo thumbnail list](../src/core/menu/demo_thumbnail_list.cpp)).

## Movies

| Parameter | Japan | North America | Europe |
| --- | ---: | ---: | ---: |
| Input buffer (16 KiB blocks) | 64 | 32 (16 above 480 lines) | 64 |
| [Decoded frame queue capacity](../include/core/movie/frame_queue.h) | 3 | 3 | 2 |
| Audio frame step sent to IOP (µs) | not sent | `frame * 2000000000 / 59933` (integer) | `frame * 40000` |
| Audio window margin (µs) | not sent | 16,685 | 20,000 |

Japan and North America allocate [decoder buffers](../src/core/movie/decoder_buffers.cpp) for each
[movie player](../src/core/movie/mpegif.cpp) session, while Europe allocates seven persistent
buffers once and reuses them. North America and Europe synchronize audio over a second RPC channel
([pdi_mpeg_rpc.cpp](../src/core/system/pdi_mpeg_rpc.cpp)) on GS field 4 inside
`loadGtmodeRenderAssets()` ([mpeg_surface.cpp](../src/core/menu/mpeg_surface.cpp)), skipping
initial `m_frame == -1` and subtracting the left margin only when `start >= margin` (so zero-based
frame 0 sends `0–60,000` µs in Europe and `0–50,055` µs in North America, while zero-based frame 9
in Europe sends `340,000–420,000` µs; see
[asymmetric movie audio window](findings/regional-revisions.md#movie-audio-starts-with-an-asymmetric-time-window)).

## Music and audio scaling

During arcade demonstrations that show no results, Japan and North America select music track 34
while Europe advances to the next [race track](../src/core/race/race_ps2_base.cpp). Car
Doppler pitch normalizes the speed-of-sound model constant `331.45f` m/s by the compiled video
frame rate (60 or 50 Hz) ([car sound](systems/car-sound.md)).

## Link battle

Consoles on an i.LINK (`pdi1394`) session announce a four-byte identifier initialized from
`0x10001` (Japan), `0x20002` (North America) or `0x20003` (Europe) in
[port startup](../src/core/system/port_startup.cpp). Because the constructor shifts an already
shifted value, the four wire bytes are `01 00 00 00`, `02 00 00 00` and `03 00 00 00`, which
`checkIds()` compares on tag-64 packets ([link protocol](../src/core/system/pdi1394.cpp);
see [link ID upper byte loss](findings/regional-revisions.md#a-link-identifier-loses-the-upper-version-byte-before-transmission)).
In [arcade ports](../src/core/menu/arcade_ports.cpp), Japan sends a bare start packet while North
America and Europe append a status byte (0 indicating the partner exited the menu). Japan runs
[link battle](../src/core/race/race_link_battle.cpp) under split-screen rules with a lap-end
branch in [pit events](../src/core/race/pit_events.cpp), whereas North America and Europe provide
a dedicated link-battle rule path.

## Physics

Physics steps at 50 Hz in Europe and 60 Hz in Japan and North America
([car physics](../include/core/race/car_physics.h)), while replay playback advances cars only when
their fractional `timeOffset` crosses below zero in `updateReplayCars()` (see
[replay clock advance](findings.md#a-replay-can-advance-its-clock-without-stepping-any-car)). Three
gameplay thresholds differ across releases:

- In [license finish](../src/core/race/license_finish.cpp) and
  [low-speed contacts](../src/core/race/low_speed_contacts.cpp), mode-1 stopping tests pass when
  all four marked wheel contacts are active and speed is **at or below** `1.5 / 3.6` m/s (1.5 km/h)
  in Europe or `1.0 / 3.6` m/s (1 km/h) elsewhere (see
  [stopping test boundary](findings/regional-revisions.md#the-stopping-test-accepts-its-speed-limit-and-uses-it-to-time-the-finish)).
  A separate stopped check in [car status](../src/core/race/driver_target.cpp) tests angular speed as
  well.
- During AI control or pit driving, Europe disables the steering correction in
  [wheel contacts](../src/core/race/wheel_contacts.cpp) below 25 km/h.
- After a collision, North America and Europe clamp spin rate to 10 turns/s in
  [pit contacts](../src/core/race/contact_spin.cpp), whereas Japan applies no clamp.

North America and Europe also add numeric guards omitted in Japan: zero-length tangent protection
in `computePitFriction()` ([pit solver](../src/core/race/pit_solver.cpp), separate from wall
normals in [course walls](../include/core/race/course_wall.h)), single-step angle wrapping beyond
1.5 turns ([orientation](../src/core/race/orientation.cpp)), and wrapping rendered body heading
past 16 turns ([rigid body lists](../src/core/race/rigid_body_lists.cpp)).

## Drawing

- Replay entry cross-fade lasts 0.6 s in Japan and 0.5 s elsewhere
  ([race viewport](../src/core/race/race_ps2_base_draw.cpp)); Japan decrements by one frame per draw
  while North America and Europe subtract elapsed frame time
  ([race frame update](../src/core/race/race_base.cpp)).
- Clamped textures end at full texture width/height in Japan and at `size - 1` elsewhere
  ([pgl.h](../include/core/graphics/pgl.h)).
- Between animation keyframes, Japan blends matrix elements directly in `PrizeModel::sample()`
  ([prize context](../src/core/graphics/prize_context.cpp)), whereas North America and Europe
  invoke the caller-supplied blend function (such as the axis-angle interpolation in
  [prize blend](../src/core/graphics/prize_blend.cpp)).
- The [showroom car preview](../src/core/menu/scene_light_rig_wheel.cpp) uses aspect ratio `1.0446` in
  Europe and `1.098` elsewhere.
- Prize display lighting uses a fixed half-intensity level in Japan and showroom ambient lighting
  in North America and Europe ([prize show](../src/core/rewards/car_get_items.cpp)).

## Race mode allocation sizes

Every race mode embeds one to three displays behind `0xc8c0` bytes of shared base state
([race mode layout](../include/core/race/race_mode_layout.h),
[race modes](../src/core/race/race_modes.h)), with total allocations rounded to 64 bytes. The
`0x3014`-byte display-bank delta (`0xa47c - 0x7468`) produces `0x3000`, `0x6040`, `0x9000` or
`0x9040` bytes of aligned per-mode growth depending on display count and trailing padding, and
Europe adds `0x400` bytes to solo modes to retain the best-lap car snapshot.

| Race mode | Japan | North America | Europe |
| --- | ---: | ---: | ---: |
| Arcade race | `0x31580` | `0x34580` | `0x34580` |
| Arcade demonstration | `0x31d80` | `0x34d80` | `0x34d80` |
| Championship race | `0x31600` | `0x34600` | `0x34600` |
| Free practice | `0x30c40` | `0x33c40` | `0x33c40` |
| Split-screen battle | `0x38c40` | `0x3ec80` | `0x3ec80` |
| Link battle | `0x32000` | `0x35000` | `0x35000` |
| Free run | `0x31880` | `0x3a880` | `0x3ac80` |
| Time trial | `0x3fa80` | `0x48a80` | `0x48e80` |
| Machine test | `0x3fa40` | `0x48a80` | `0x48e80` |
| License test | `0x32400` | `0x3b440` | `0x3b840` |

## Runtime images, syscalls and keys

Three separate edition markers appear at the kernel and boot boundary:

- **IOP reboot image:** `RaceIOPLoadModules::initialize()`
  ([race_iop_load_modules.cpp](../src/core/system/race_iop_load_modules.cpp)) loads `ioprp222.img` in Japan and
  `ioprp224.img` in North America and Europe.
- **Alarm syscall selectors:** [klib_syscalls.h](../include/klib_syscalls.h) assigns alarm
  syscalls 24 and 25 (`−30` and `−31` from interrupts) in Japan versus 252 and 253 (`−254` and
  `−255` from interrupts) in North America and Europe.
- **CORE signature public exponent:** [loader/core.h](../include/loader/core.h) sets `0x10001` in
  Japan, `0x101d1` in North America and `0x105b9` in Europe.

## Observed loader execution

Two separate generations of loader execution records exist and must not be combined.

### Identical-loader 180-step record

All three boot ELFs match their retail SHA-256 digests (`00a9bec4...` for `PBPX_955.03`,
`1e062b6f...` for `SCPS_150.09`, `1d3a9010...` for `SCES_502.94`), and the declared 180-step
rebuilt-vs-retail emulator parity scenarios (`boot_usa_v1_10`, `boot_japan_v1_01`,
`boot_europe_v2_00`) record `equal` verdicts across 180 steps each on the 6/6 byte-exact head.
Neither those loader runs nor the earlier candidate runs verify CORE execution or gameplay.

### Historical 32-frame candidate comparison

An earlier comparison ran each regional disc against pre-final rebuilt ELF candidates (which still
had four differing ranges totaling 24 bytes per ELF) for 32 simulated frames with strict
instruction-cache checks enabled. Original and candidate executions agreed within each pair on
final PC, display hash, graphics counters (11 primitives), module loads (1), console log, dirty
memory and memory diagnostics.

| Build | Instructions | Final PC | Pixels written | Display SHA-256 prefix | Historical candidate SHA-256 |
| --- | ---: | --- | ---: | --- | --- |
| North America | 157,443,680 | `0102201c` | 573,440 | `02baba599d643d41` | `f0bbcceb31d6c49920aa5e410c3626811d573f96e800013b47b65a078a2e29ca` |
| Japan | 157,443,680 | `0102837c` | 463,994 | `cbc5318b4adc94e1` | `a851b626b7a2b5e7b1785cd0e0b7db2619aa1add8e10d30747d43f5e2b383484` |
| Europe | 188,743,680 | `010269a8` | 614,400 | `0746b4e309b97474` | `977d67014e3bc06378a6ed546b48f975addc8ad6889fdd843e38380452ff2780` |

Those 32-frame memory traces also logged two unaligned doubleword loads in the
[inflate table builder](../src/shared/gzip_inflate.cpp) at `01011d20` and `01011d24` (US and EU)
or `01011c60` and `01011c64` (Japan), reporting four byte addresses per instruction (eight entries
per run, with 596 hits per entry in North America, 525 in Japan and 602 in Europe). Identical
diagnostics across original and candidate runs confirm the reads exist in retail binaries; whether
those copied pointer bytes affect later decoding remains open.
