# Edition, language and physical units

Compile-time video standards and runtime language selection are orthogonal mechanisms. The
compiled edition macro (`VERSION_JP`, `VERSION_US`, `VERSION_EU`) fixes the frame rate and screen
height in [video_mode.h](../../include/core/system/video_mode.h): PAL builds fix `VideoFrameRate = 50`
and `VideoHeight = 512`, whereas NTSC builds fix `VideoFrameRate = 60` and `VideoHeight = 448`.
Switching the runtime language index updates text catalogs, course asset directories and
`RaceUnits` conversions without changing the compiled frame budget.

## Default language indices and startup flow

`LanguageInfo::LanguageInfo()` ([language_info.cpp](../../src/core/system/language_info.cpp))
initializes default language index `0` in Japan (`JP`), `1` in North America (`US`) and `2` in
Europe (`BR`). Japan never invokes the language selection dispatch; North America runs with
language `1`; Europe evaluates saved memory-card language in [main.cpp](../../src/core/main.cpp)
after `startRaceModules()` and before the opening path, opening the five-language menu (indices
2 through 6) when no saved language exists or a card load dialog fails.

```mermaid
flowchart TD
  A["applyLanguageSelection: outside Japan"] --> B["setLanguage: store lang"]
  B --> C["updateLanguagePaths: languageStride times lang"]
  C --> D["findRealTimeTextEntry: binary search catalogue key"]
  D -->|found and nonempty| E["Replace translations entry"]
  A --> F["selectCourseDirectoryForIndex: indices 3 through 6 select 4"]
  A --> G["setRaceUnitsRegionForIndex: indices 0 through 6 map to 1 through 7"]
  G --> H["RaceUnits::setRegion: distance, power and torque"]
```

## Catalog lookup and retention semantics

`updateLanguagePaths()` ([message_catalog.cpp](../../src/core/menu/message_catalog.cpp)) indexes
`text/realtime.dat` using `languageStride * lang` and resolves every registered key with binary
search in `findRealTimeTextEntry()`. An active translation pointer is replaced **only** when the
key is found and its entry length is nonzero; built-in English strings are not restored between
switches. Consequently, switching from a language with a nonempty translation to a block whose
entry has length 0 preserves the previous language's string (see
[empty translation retention](../findings/regional-revisions.md#an-empty-translation-can-preserve-the-previous-language)).

## Directory and unit mapping

`applyLanguageSelection()` ([race_units_dispatch.cpp](../../src/core/menu/race_units_dispatch.cpp))
routes the language index to both `selectCourseDirectoryForIndex()` and
`setRaceUnitsRegionForIndex()`, which configures `RaceUnits::setRegion()`
([race_units.cpp](../../src/core/race/race_units.cpp)):

| Language index | Code | Course directory ID | `RaceUnits` region | Speed / distance | Power (`power()`) | Torque (`torque()`) |
| ---: | --- | ---: | ---: | --- | --- | --- |
| 0 | `JP` | 1 (`courses/JP`) | 1 | km/h, km | PS (`× 1.0`) | kgf.m |
| 1 | `US` | 2 (`courses/US`) | 2 | mph, miles | HP (`× 0.98619`) | ft.lb |
| 2 | `BR` | 3 (`courses/UK`) | 3 | km/h, km | BHP (`× 0.98619`) | kgf.m |
| 3 | `FR` | 4 (`courses/EU`) | 4 | km/h, km | CV (`× 0.98619`) | kgf.m |
| 4 | `GR` | 4 (`courses/EU`) | 5 | km/h, km | PS (`× 1.0`) | kgf.m |
| 5 | `IT` | 4 (`courses/EU`) | 6 | km/h, km | BHP (`× 0.98619`) | kgf.m |
| 6 | `SP` | 4 (`courses/EU`) | 7 | km/h, km | BHP (`× 0.98619`) | kgf.m |
| Default / out of range | null | unchanged | 0 | km/h, km | kW | NM |

## Worked boundary traces

### Offered languages versus synthetic index 7

- **Index 1 (American English):** selects course directory 2 and `RaceUnits` region 2 (`mph`,
  `HP`, `ft.lb`). Converting 100 PS through `RaceUnits::power()` yields `100 * 0.98619 = 98.619`
  HP.
- **Index 2 (British English):** selects course directory 3 and `RaceUnits` region 3 (`km/h`,
  `BHP`, `kgf.m`). Converting 100 PS yields the identical numeric value `98.619` BHP while keeping
  metric distance and torque.
- **Synthetic index 7 (boundary input, not an offered menu choice):** `selectCourseDirectoryForIndex()`
  leaves the course directory untouched, `setRaceUnitsRegionForIndex()` falls back to region 0
  (`km/h`, `kW`, `NM`), `LanguageInfo::getCode()` returns null, and `isEuropean()` still returns
  1. Do not pass index 7 through unverified `text/realtime.dat` translation blocks.

For the separate showroom defect where measured torque calls `RaceUnits::power()` while printing
`RaceUnits::torqueLabel()`, see
[showroom measured torque](../findings/regional-revisions.md#showroom-measured-torque-takes-the-power-conversion-path);
for release-by-release text and catalog differences, see [regional behavior](../history.md#languages-units-and-files).

Proof: `include/core/system/video_mode.h`, `VideoFrameRate`, `VideoHeight`; `src/core/system/language_info.cpp`, `LanguageInfo::LanguageInfo()`, `LanguageInfo::getCode()`, `setLanguage()`; `src/core/menu/message_catalog.cpp`, `updateLanguagePaths()`, `findRealTimeTextEntry()`; `src/core/menu/race_units_dispatch.cpp`, `applyLanguageSelection()`, `selectCourseDirectoryForIndex()`, `setRaceUnitsRegionForIndex()`; `src/core/race/race_units.cpp`, `RaceUnits::setRegion()`, `RaceUnits::power()`, `RaceUnits::speedLabel()`, `RaceUnits::powerLabel()`, `RaceUnits::torqueLabel()`.
