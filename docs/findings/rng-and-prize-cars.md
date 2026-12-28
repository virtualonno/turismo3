---
schema: monograph.findings.v1
slug: rng-and-prize-cars
title: RNG, prize-car roulette, and reward draws
kind: mechanics
status: evidenced
basis: [source, build-diff]
builds: [japan-v1.01, usa-v1.10, europe-v2.00]
order: 10
---

# RNG, prize-car roulette, and reward draws

> **Abstract.** Button timing has zero effect on Gran Turismo 3's prize-car roulette in any retail release (Japan v1.01, North America v1.10, or Europe v2.00). `CarsItem::CarsItem()` draws the winning slot once before frame 0, `CarGetControl::init()` registers zero controller handlers, and `PrizeSpinner` is pure presentation that always brakes onto the pre-selected `targetSlot`.
>
> The real regional split is seed persistence and hardware entropy, not interactivity. Japan v1.01 draws every prize car, random paint, and championship trophy from the unsaved global stream `pdistd::s_defaultSeed` (boot-initialized to `0x87654321` with no hardware entropy). North America v1.10 and Europe v2.00 persist a separate `garageRandom.seed` in the save file (`7.1`/`7.2`) and scramble it on entry to each award sequence using the Emotion Engine COP0 `$1` (`Random`) register (`1–12` steps), so reloading a championship save still re-rolls across the next 12 states of that saved seed.

Every equation, bit layout, worked trace, and build difference below is code-read from the matched C++ sources across all three retail releases: Japan v1.01 (`SCPS_150.09` / `CORE_JP`), North America v1.10 (`PBPX_955.03` / `CORE_US`), and Europe v2.00 (`SCES_502.94` / `CORE_EU`).

## Functional verdict

| Question | Verdict | Scope |
| --- | --- | --- |
| Does pressing buttons or timing the spotlight affect which prize car you win? | **No.** `CarsItem::CarsItem()` fixes `spinner.targetSlot` before frame 0; `CarGetControl::init()` binds zero event handlers (`setEventsInline(0, 0, this)`) and `CarsItem::onUpdate()` reads no pad input. | All three releases |
| Does Japan v1.01 allow live roulette manipulation while US and Europe predetermine it? | **No.** All three releases predetermine `targetSlot` before frame 0. Japan differs only in drawing from the unsaved global stream `pdistd::s_defaultSeed` rather than a saved garage stream. | Japan v1.01 vs US v1.10, EU v2.00 |
| Does reloading the same save right before winning a championship always grant the same car? | **No in US/EU; depends on prior gameplay RNG in Japan.** US/EU call `shuffleGarageRandom()` with live COP0 `$1` timing on entry to `playRaceEndingTrigger()`, stepping the saved seed 1–12 times (`2/13` for 1 step, `1/13` each for 2–12). Japan starts cold boots at `0x87654321`, so identical inputs from power-on repeat the draw while ordinary gameplay or menu RNG shifts it. | All three releases |
| Does waiting on the prize-car screen alter the car currently on screen? | **No for the current car; shifts subsequent draws in US/EU.** `CarGetControl::runPage()` advances `garageRandom.seed` by 1 step per frame (`stepGarageRandomIfSupported()`), which affects only later awards in the same trigger loop or future saves. | US v1.10, EU v2.00 (no-op in JP v1.01) |
| Do regional car swaps (Vauxhall, Dodge, S2000) alter prize-car odds or paint? | **No direct odds change, but they discard fixed paint and shift the RNG stream.** When `eventCarCode()` substitutes a car, `playRaceEndingTrigger()` leaves `color = ~0U`, causing `loadAwardCar()` to consume one uniform `1/N` paint draw *before* `CarsItem::CarsItem()` draws the winner. | US v1.10, EU v2.00 (`GT3_REGION_HIDDEN_CARS = 1`) |
| Can you win additional prize cars by replaying an event? | **Only for multi-car pools.** `playRaceEndingTrigger()` calls `savedGame()->courseFlags.mark(key)` strictly when `cars == 1`; multi-car events (`cars > 1`, championships and endurances) stay unmarked. | All three releases |
| What happens if you win a prize car with a full garage (200 cars)? | **Skipped without overwriting a car or consuming RNG.** `playRaceEndingTrigger()` checks `garageCarCount(tuningGarage()) >= GARAGE_CAPACITY` (`200`) per award, branches to `launchNotCarGet()`, skips paint and winner draws, and leaves `courseFlags` unmarked. | All three releases |
| Does garage completion affect random championship trophy odds? | **Yes, sharply for rare models.** `TrophySelection::selectRandom()` adds flat `165.333 * p^3` to every row of `trophyWeightTable`, raising the rarest trophy (`champ_06`) 96-fold from `0.044%` at 0% completion to `4.253%` at 100%. | All three releases |
| Is the prize credit counter capped at `142,345.13` credits/frame? | **No; up to `427,035.39` credits/frame at scale `3`.** `PrizeCounter::update()` clamps velocity to `TOP_SPEED = 142345.13f` *before* multiplying by `min(scale, 3)`. | All three releases |

## Random number generation and IEEE-754 float synthesis

### The pdistd generator advances by 17s + 17 and mirrors 16 bits across the 23-bit mantissa

**Effect.** Every random prize car, random paint color, and random championship trophy draws a float in `[0, 1 - 2^-23]` from one shared 32-bit LCG core. Because the output mix XORs each state with its own 16-bit rotation, both 16-bit halves of the mixed word are identical, restricting `pdistd::randFloat01()` to at most 65,536 distinct float values (with mantissa bits `16..22` mirroring bits `0..6`) rather than the full 8,388,608-point 23-bit grid.

**Mechanism.** `pdistd::nextRandom()` multiplies the unsigned 32-bit seed by `17`, adds `17` modulo `2^32`, stores the updated seed, and returns that state XORed with its own 16-bit halfword rotation. `pdistd::randFloat12()` masks the low 23 bits of that mixed output directly into the mantissa of IEEE-754 `1.0f` (`0x3f800000`), and `pdistd::randFloat01()` subtracts `1.0f`.

```math
v1
state: s_next = (17 * s_k + 17) % 2^32
mix: y_k = xor(s_next, (s_next << 16) | (s_next >> 16))
float: r_k = float((y_k & 0x007fffff) | 0x3f800000) - 1.0
```

```bitfield
v1
word bits=32 endian=little title="pdistd::randFloat12() IEEE-754 single-precision splice"
field name="mantissa = y & 0x007fffff" bits=0..22 role=count
field name="exp = 0x7f (2^0)" bits=23..30 role=const fill=light
field name="sign = 0" bits=31..31 role=flag fill=hatch
```

**Boundary cases.** The shared global generator `s_defaultSeed` initializes statically to `0x87654321`. `pdistd::randInt()` scales `randFloat01(&s_defaultSeed.value)` by `2147483648.0f` (`2^31`), yielding integers in `[0, 2^31 - 256]` that are always multiples of `256` because only 23 mantissa bits exist.

Basis: source
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/system/pdistd_random.cpp`, `nextRandom()`, `randFloat12()`, `randFloat01()`, `randFloat()`, `randInt()`, `s_defaultSeed`.

### Japan shares the global random stream while North America and Europe persist a hardware-seeded garage stream

**Effect.** In Japan v1.01, prize-car, paint, and trophy draws share the single unsaved global generator (`s_defaultSeed = 0x87654321` at boot), so identical actions from power-on produce the same reward while unrelated menu or gameplay RNG shifts it. In North America v1.10 and Europe v2.00, rewards use a dedicated saved seed (`garageRandom.seed`) that is decoupled from ordinary gameplay RNG yet re-scrambled by live hardware timing on entry to every award sequence, so reloading the same save before winning a championship still produces different cars across runs.

**Mechanism.** The three retail builds split on `GT3_GARAGE_RANDOM_STREAM` in `include/gt3/edition.h`:

| Mechanism | Japan v1.01 (`CORE_JP`) | North America v1.10 (`CORE_US`) | Europe v2.00 (`CORE_EU`) |
| --- | --- | --- | --- |
| `GT3_GARAGE_RANDOM_STREAM` | `0` (absent) | `1` (enabled) | `1` (enabled) |
| Save format version (`major.minor`) | `7.0` | `7.1` | `7.2` |
| Prize car, paint, and trophy RNG | Global `pdistd::s_defaultSeed` | Dedicated `GarageRandomSet` | Dedicated `GarageRandomSet` |
| Initial boot seed source | Static constant `0x87654321` | MIPS COP0 `$1` (`Random`) stepped once | MIPS COP0 `$1` (`Random`) stepped once |
| Persisted in memory card save | No | Yes (`saveGarageRandom()` / `restoreGarageRandom()`) | Yes (`saveGarageRandom()` / `restoreGarageRandom()`) |
| Entry shuffle before award sequence | None | `shuffleGarageRandom()` (`1–12` steps) | `shuffleGarageRandom()` (`1–12` steps) |
| Per-frame advance on `car_get` page | None | `advanceGarageRandom(1)` per frame | `advanceGarageRandom(1)` per frame |

In North America and Europe, `GarageRandomSet::reseed()` initializes `garageRandom.seed` from `processorRandom()` (`mfc0 %0, $1`, the Emotion Engine COP0 `Random` register that decrements every instruction) and steps it once via `pdistd::nextRandom()`. At the start of both `playRaceEndingTrigger()` and `TrophyGetControl::loadPage()`, North America and Europe call `shuffleGarageRandom()`:

```math
v1
shuffle: steps = (COP0_Random + randInt) % 13
clamped: n = max(steps, 1)
```

**Boundary cases.** Because `steps == 0` is clamped to `1` (`steps > 0 ? steps : 1`), `shuffleGarageRandom()` advances `garageRandom.seed` by 1 step with probability `2/13` (15.38%) and by each of `2–12` with probability `1/13` (7.69%) under uniform residues. `restoreGarageRandom()` restores the saved seed only when the loaded header is newer than `7.0` (ignoring Japan's `7.0` format). Inside `CarGetControl::runPage()`, every frame executes `stepGarageRandomIfSupported()` (`advanceGarageRandom(1)`): because `CarsItem::CarsItem()` already fixed the current award before `runPage()` entered its loop, waiting on the reveal screen cannot alter the car currently on screen, but it advances `garageRandom.seed` by one step per frame for any subsequent award in the same `playRaceEndingTrigger()` loop or any later save.

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `include/gt3/edition.h`, `GT3_GARAGE_RANDOM_STREAM`; `include/core/garage/garage_random.h`, `processorRandom()`, `stepGarageRandomIfSupported()`, `shuffleGarageRandomIfSupported()`; `src/core/garage/garage_random.cpp`, `GarageRandomSet::reseed()`, `shuffleGarageRandom()`, `advanceGarageRandom()`, `garageRandomAt()`, `garageRandomSeed()`, `setGarageRandomSeed()`; `src/core/garage/game_status_obj.cpp`, `saveGarageRandom()`, `restoreGarageRandom()`.

## Prize-car roulette predetermination and kinematics

### The prize-car roulette selects the winner before frame 0 and ignores controller input

**Effect.** Neither pressing a button on a specific silhouette nor holding inputs during the spin affects which car is awarded in any region. The entire roulette sequence (`CarsReveal` -> `CarsSpin` -> `CarsStop` -> `CarsDim` -> `CarsLeave`) is a deterministic braking animation aimed at a slot chosen before the screen renders its first frame.

**Mechanism.** When a finished race or milestone triggers `playRaceEndingTrigger()`:

1. `playRaceEndingTrigger()` calls `shuffleGarageRandomIfSupported()` once, collects pending awards, sizes one shared 64-byte-aligned model staging allocation from the maximum candidate count `most` (`1–4`) across all pending awards, reads `menu/prize_get.img`, and allocates a 512 KiB `shortmenu` page heap.
2. For each candidate car `0..cars-1`, it resolves the regional car code and paint index (`~0U` on regional substitution), clamps `odds[car]` to at least `1.0f`, and calls `loadAwardCar()`. Any candidate requiring a random paint consumes one draw from `awardRandomFloat()` during this preloading loop, *before* the winning car is drawn.
3. `CarGetControl::init()` binds four page item factories (`blink`, `car_get_message`, `eventname`, `render_model`) and passes zero event handlers to `m_pageManager.setEventsInline(0, 0, this)`.
4. During `navigation()->open("car_get", 0)`, `CarsItem::CarsItem()` sums `odds[0..count-1]`, multiplies `total` by one draw (`pdistd::randFloat()` in Japan; `garageRandomAt(1)` in North America and Europe), scans cumulatively with `total <= sum`, and writes the winning index directly into `spinner.targetSlot` via `aimSpinner()`.
5. `CarsItem::onUpdate()` advances a strictly frame-timed state machine (`CarsWait` -> `CarsReveal` -> `CarsSpin` -> `CarsStop` -> `CarsDim` -> `CarsLeave` -> `CarsGone`) with no pad reads. For `count > 1`, `CarsReveal` holds for `2 * VideoFrameRate` frames (120 NTSC / 100 PAL), `CarsSpin` spins at `6.0 / VideoFrameRate` slots/frame for `VideoFrameRate` frames (60 NTSC / 50 PAL), and `PrizeSpinner::startStop()` brakes smoothly onto `targetSlot + 0.5` after `slotCount * (12 / slotCount)` full-ring slots, creeping at `1.0 / VideoFrameRate` slots/frame until `remaining <= 0` and `slot() == targetSlot`.

```math
v1
distance: d = N * floor(12 / N) + ((target + 0.5 - pos) % N)
decel: a = -v^2 / (2 * (d + 1))
```

```timing
v1
unit="frames (60 Hz NTSC)"
lane playRaceEndingTrigger
lane CarsItem
lane PrizeSpinner
span playRaceEndingTrigger range=0..25 label="shuffle + loadAwardCar (paint RNG)"
span CarsItem range=25..40 label="CarsItem ctor (winner drawn)"
span CarsItem range=40..160 label="CarsReveal (120f / 100f PAL)"
span PrizeSpinner range=160..220 label="CarsSpin (6 slots/s)"
span PrizeSpinner range=220..360 label="CarsStop (brake onto targetSlot)"
span CarsItem range=360..420 label="CarsDim + CarsLeave -> awardGarageCar"
edge from="shuffle + loadAwardCar (paint RNG)" to="CarsItem ctor (winner drawn)" label="preload"
edge from="CarsItem ctor (winner drawn)" to="CarsStop (brake onto targetSlot)" label="targetSlot fixed"
```

```memory-map
v1
title="playRaceEndingTrigger() 64-byte aligned prize staging buffers (4-car peak, 3,903,488 B)"
region 0x00000000..0x000C8000 label="Model block 0 (CAR_BLOCK_SIZE = 819,200 B)" fill=light
region 0x000C8000..0x00190000 label="Model block 1 (819,200 B)" fill=light
region 0x00190000..0x00258000 label="Model block 2 (819,200 B)" fill=light
region 0x00258000..0x00320000 label="Model block 3 (819,200 B)" fill=light
region 0x00320000..0x00339000 label="menu/prize_get.img (PRIZE_IMAGE_SIZE = 102,400 B)" fill=solid
region 0x00339000..0x003B9000 label="Separate shortmenu page heap (PAGE_HEAP_SIZE = 524,288 B)" fill=hatch
```

**Boundary cases.** Even a single-car award (`cars == 1`) consumes the `CarsItem::CarsItem()` winner draw (holding `CarsReveal` for `VideoFrameRate * 7 / 2` frames — 210 NTSC / 175 PAL — and skipping `CarsSpin`). Per-award capacity checking (`garageCarCount(tuningGarage()) >= GARAGE_CAPACITY`, `200`) runs *after* the model and page-heap allocations complete, branching to `launchNotCarGet()` before any paint draw or `CarsItem` construction. After `ctrl.execute()` returns, `playRaceEndingTrigger()` grants `ctrl.awards[ctrl.selection]` via `awardGarageCar()` and marks `savedGame()->courseFlags.mark(key)` **only when `cars == 1`**, leaving multi-car pools (`cars > 1`) repeatable indefinitely.

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/rewards/car_get_control.cpp`, `playRaceEndingTrigger()`, `CarGetControl::init()`, `CarGetControl::runPage()`, `CarGetControl::execute()`, `GARAGE_CAPACITY`, `CAR_BLOCK_SIZE`, `PRIZE_IMAGE_SIZE`, `PAGE_HEAP_SIZE`; `src/core/rewards/car_get_items.cpp`, `CarsItem::CarsItem()`, `CarsItem::onUpdate()`; `src/core/rewards/hud_geometry.cpp`, `PrizeSpinner::startSpin()`, `PrizeSpinner::startStop()`, `PrizeSpinner::step()`; `include/core/garage/course_flags.h`, `mark()`.

## Regional car substitution and paint-index wrapping

### Replacing a prize car can discard its specified paint

**Effect.** When a North American or European language setting substitutes a prize car's regional code (for example, Opel to Vauxhall in UK English or `viper_gtsr_oreca_00` to `dodge_viper_gtsr_oreca_00` in US English), the game discards the event's fixed paint color and draws a random color uniformly across the car's available paint slots. Because that draw runs inside `loadAwardCar()` before `CarsItem::CarsItem()`, each substituted candidate also advances the reward RNG by one extra step before the winning car is selected.

**Mechanism.** Outside Japan (`GT3_LOCALIZED_TEXT = 1`), `regionalCarCode()` tests every event car code against an eight-entry table in `src/core/garage/car_database_open.cpp`, matching bit `(languages >> languageInfo.lang) & 1`:

| Base car code | Regional replacement | Language mask | Matched language indices |
| --- | --- | ---: | --- |
| `opel_astra_race_00` | `vauxhall_astra_race_00` | `4` (`1 << 2`) | `2` (UK English) |
| `opel_speedster_00` | `vauxhall_vx220_00` | `4` (`1 << 2`) | `2` (UK English) |
| `opel_calibra_race_95` | `vauxhall_calibra_race_95` | `4` (`1 << 2`) | `2` (UK English) |
| `viper_gtsr_oreca_00` | `dodge_viper_gtsr_oreca_00` | `2` (`1 << 1`) | `1` (US English) |
| `s2000_99` | `s2000_a_99` | `2` (`1 << 1`) | `1` (US English) |
| `s2000_99_ext` | `s2000_a_99_ext` | `2` (`1 << 1`) | `1` (US English) |
| `s2000_99` | `s2000_e_99` | `124` (`0x7C`) | `2–6` (UK, FR, DE, IT, ES) |
| `s2000_99_ext` | `s2000_e_99_ext` | `124` (`0x7C`) | `2–6` (UK, FR, DE, IT, ES) |

Whenever `eventCarCode()` reports `changed == 1`, `playRaceEndingTrigger()` skips reading the event's declared paint ID and leaves `color = ~0U`. `loadAwardCar()` then draws a random paint slot using rounded indexing with overflow wrap to `0`:

```math
v1
paint: idx = int(N * r + 0.5)
wrap: slot = idx % N
```

**Boundary cases.** For `N = 4` paint slots, the top eighth of draws `[0.875, 1.0)` evaluates `int(4 * r + 0.5) = 4`, wrapping onto slot `0` instead of landing on slot `3` (`r = 0.875` maps to slot `0`). Because slot `0` also collects the bottom eighth `[0, 0.125)`, while slots `1`, `2`, and `3` each collect intervals of width `0.25` (`[0.125, 0.375)`, `[0.375, 0.625)`, `[0.625, 0.875)`), the overflow wrap restores uniform `1/N` probability across all `N` slots rather than halving slot `0`, while inverting high-end monotonicity at `(N - 0.5) / N`. A full garage (`>= 200` cars) branches to `launchNotCarGet()` before `loadAwardCar()` runs, consuming zero paint draws.

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/garage/car_database_open.cpp`, `RegionalCarName::match()`, `regionalCarCode()`, `eventCarCode()`; `src/core/rewards/car_get_control.cpp`, `playRaceEndingTrigger()`, `loadAwardCar()`, `GARAGE_CAPACITY`; `src/core/garage/garage_random.cpp`, `garageRandomAt()`.

## Championship trophy weights and credit counter scaling

### Championship completion adds the same cubic weight to every random trophy

**Effect.** Advancing overall game completion sharply compresses the rarity spread of random championship trophy models: the rarest model (`champ_06`) is 96 times more likely to appear at 100% completion (`4.253%`) than at 0% completion (`0.044%`), while the most common model (`champ_07`) drops from `22.143%` to `17.010%`.

**Mechanism.** In `TrophySelection::selectRandom()`, unsigned trophy arguments below `10` select `trophyWeightTable[trophy]` directly without consulting the RNG. Otherwise, `selectRandom()` reads `p = getGarageCompletionRatio()`, computes `rating = 165.333 * p^3`, and adds that identical positive term to all ten rows of `trophyWeightTable` (base sum `2,258`):

```math
v1
weight: w_i = base_i + 165.333 * p^3
prob: P_i = w_i / (2258 + 1653.33 * p^3)
```

| Index | Model (`menu/<name>.prm`) | Base weight `w_i(0)` | `p = 0.0` (0%) | `p = 0.5` (50%) | `p = 1.0` (100%) |
| ---: | --- | ---: | ---: | ---: | ---: |
| 0 | `champ_00` | 400 | 17.715% | 17.068% | 14.454% |
| 1 | `champ_01` | 350 | 15.500% | 15.039% | 13.175% |
| 2 | `champ_02` | 250 | 11.072% | 10.982% | 10.619% |
| 3 | `champ_03` | 450 | 19.929% | 19.097% | 15.732% |
| 4 | `champ_04` | 2 | 0.089% | 0.920% | 4.278% |
| 5 | `champ_05` | 160 | 7.086% | 7.330% | 8.318% |
| 6 | `champ_06` | 1 | 0.044% | 0.879% | 4.253% |
| 7 | `champ_07` | 500 | 22.143% | 21.125% | 17.010% |
| 8 | `champ_08` | 25 | 1.107% | 1.853% | 4.866% |
| 9 | `champ_09` | 120 | 5.314% | 5.707% | 7.295% |

**Boundary cases.** Cumulative scan comparisons use `>=`, awarding the earlier row on an exact boundary. Japan draws from the shared `pdistd::randFloat()` stream, whereas North America and Europe shuffle and draw from `garageRandomAt(1)` inside `TrophyGetControl::loadPage()`.

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/rewards/trophy_item.cpp`, `TrophySelection::selectRandom()`, `sumTrophyWeights()`, `TrophyWeight::weightAt()`, `trophyWeightTable`; `src/core/rewards/trophy_get_control.cpp`, `TrophyGetControl::loadPage()`.

### The prize counter's speed ceiling is applied before its scale

**Effect.** Large prize-credit payouts roll up at up to three times the nominal `TOP_SPEED` ceiling (`427,035.39` credits/frame at scale `3` instead of `142,345.13`), and start rolling 15 frames earlier in 50 Hz PAL (`START_FRAMES = 75`) than in 60 Hz NTSC (`START_FRAMES = 90`).

**Mechanism.** `PrizeCounter::setScale()` clamps its argument to at most `3` (so `setScale(4)` stores `3`). In the `Running` state, once incoming speed reaches `TOP_SPEED`, `PrizeCounter::update()` clamps speed to `142345.13f`, zeros acceleration, and *then* multiplies by the stored scale factor:

```math
v1
step: delta_max = min(scale, 3) * 142345.13
```

**Boundary cases.** Starting from zero, the `Starting` phase assigns the initial speed on call 91 at 60 Hz (`START_FRAMES = 90` in Japan and North America) or call 76 at 50 Hz (`START_FRAMES = 75` in Europe); `Running` executes for the first time on the following call if the target has not already been reached.

Basis: source, build-diff
Builds: japan-v1.01; usa-v1.10; europe-v2.00
Proof: `src/core/rewards/prize_counter.cpp`, `PrizeCounter::PrizeCounter()`, `start()`, `update()`, `setScale()`, `START_FRAMES`, `TOP_SPEED`; `include/core/system/video_mode.h`, `VideoFrameRate`.

## Worked trace

To make the interaction between save persistence, COP0 `$1` entry shuffling, regional paint draws, and frame-0 predetermination concrete, trace two reloads of the **same** North America v1.10 save holding `garageRandom.seed = 0x87654321` before winning a four-car equal-odds championship (`odds = [1.0, 1.0, 1.0, 1.0]`) in which candidate 0 is regionally substituted (`color = ~0U`, 4 paint slots) and candidates 1–3 keep fixed paints:

| Reload | Entry `(COP0 + randInt) % 13` | Post-shuffle seed | Paint draw (`loadAwardCar()`, candidate 0) | Winner draw (`CarsItem::CarsItem()`) | Outcome |
| --- | ---: | --- | --- | --- | --- |
| Reload A | `0` (clamped to `1` step) | `0xFDB97542` | `s = 0xD950C973`, `r = 0.2739300` -> `int(4r + 0.5) = 1` | `s = 0x6E5D60B4`, `r = 0.8207675` -> `4r = 3.283070` | `targetSlot = 3` (candidate 3, fixed paint) |
| Reload B | `3` (`3` steps) | `0x6E5D60B4` | `s = 0x54336C05`, `r = 0.4235904` -> `int(4r + 0.5) = 2` | `s = 0x976A2C66`, `r = 0.0994582` -> `4r = 0.397833` | `targetSlot = 0` (candidate 0, random paint 2) |

In both reloads, `spinner.targetSlot` is written before frame 0 of `CarGetControl::runPage()`. Throughout `CarsReveal` (120 frames at 60 Hz NTSC), `CarsSpin` (60 frames), `CarsStop`, `CarsDim`, and `CarsLeave`, `CarsItem::onUpdate()` reads no controller buttons and brakes unconditionally onto `targetSlot`, while `CarGetControl::runPage()` steps `garageRandom.seed` once per displayed frame for any subsequent award or save. After `ctrl.execute()` returns, `awardGarageCar()` writes the chosen car into the garage and skips `savedGame()->courseFlags.mark(key)` because `cars == 4`.
