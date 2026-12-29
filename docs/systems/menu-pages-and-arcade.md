# Scripted pages, GT Mode and Arcade

Menu sessions separate three owners: the session heap (`runArcadeSession()` in
[arcade_sessions.cpp](../../src/core/menu/arcade_sessions.cpp)), the page resource loader and
callback registration tables (`gt2k_menu::loadControlPage()` in
[page_manager.cpp](../../src/core/menu/page_manager.cpp), `gtmodePageCallbacks`
in [garage_panel_factories.cpp](../../src/core/menu/garage_panel_factories.cpp)), and the input/update
controller hierarchy (`ControlBase` in [control_base.cpp](../../src/core/menu/control_base.cpp),
`GtmodeControl` in [gtmode_event_conditions.cpp](../../src/core/menu/gtmode_event_conditions.cpp),
`ArcadeControl` in [ipic_control.cpp](../../src/core/menu/ipic_control.cpp) and
[arcade_attract.cpp](../../src/core/menu/arcade_attract.cpp)).

## Arcade shortmenu heap budgets

`runArcadeSession()` allocates a 64-byte-aligned backing buffer (`memalign(64, ...)`) and hands it
to `allocShortmenuHeap()`:

| Edition | Backing allocation | Bytes passed to `allocShortmenuHeap()` | Difference |
| --- | ---: | ---: | ---: |
| Japan | `0x300000` (3,145,728) | `0x300000` (3,145,728) | `0` |
| North America | `0x380000` (3,670,016) | `0x380000` (3,670,016) | `0` |
| Europe | `0x380000` (3,670,016) | `0x37fff0` (3,670,000) | `−16` bytes |

North America and Europe also instantiate `IpicControl` to unpack course and class previews from
`stream/course.ipic`, whereas Japan loads each preview as an individual page item.

## Session startup, callback dispatch and update flow

```mermaid
flowchart TD
  A["runArcadeSession: memalign 64"] --> B["allocShortmenuHeap: EU size minus 16"]
  B --> C["startAsyncLoader then setPageMode 2"]
  C --> D["IpicControl then runArcadeMenu"]
  D --> E["ArcadeControl::run"]
  F["gtmodePageCallbacks"] -->|menu_garage| G["createGaragePanel"]
  F -->|menu_garage_trade| H["createGarageTradePanel"]
  F -->|menu_dealer outside Japan| I["createDealerButtonList"]
  J["GtmodeControl::onUpdate"] --> K["handlePauseCombo then ControlBase::onUpdate"]
```

## Cross-edition callback tables

`gtmodePageCallbacks` registers GT Mode custom page builders by key name (`gtmodePageCallbackCount`
entries). Japan registers 9 entries; North America and Europe insert `menu_dealer`
(`createDealerButtonList()`) immediately after `menu_car_goods`, producing 10 entries and shifting
`menu_garage` from index `1` in Japan to index `2` elsewhere. Numeric table indices are therefore
edition-dependent rather than portable page IDs. Registering a callback key establishes its
compiled builder without asserting which retail scripts invoke every key.

## Pause triggers, missing page resources, and attract expiry

### Second-controller renderer pause trigger

Both `GtmodeControl::onUpdate()` and `ArcadeUpdate::updatePage()` call
`ControlBase::handlePauseCombo()` before `ControlBase::onUpdate()`:

- Port 1 must hold mask `0x20000 | 0x4000 | 0x4 = 0x24004` (`held()`) while simultaneously
  presenting a newly pressed `0x200` (`pushed()`).
- Holding `0x24204` with `pushed() == 0` does **not** trigger.
- On a matching press, `handlePauseCombo()` calls `setPaused(1)`, advances the page mode, and
  stays paused until the same held-plus-pressed conjunction fires again to call `setPaused(0)`
  (see [second-pad renderer pause](../findings.md#the-second-menu-controller-can-pause-the-renderer-without-a-menu-item)).

### Missing page resource and attract idle expiry

1. **Page loader error return (`gt2k_menu::loadControlPage()`):** tests `dir.load()` and
   `res0.load()` independently and always returns `1`. When the directory succeeds and `res0.load()`
   fails, it invokes `setDebugText()` once — formatting into a 1,040-byte stack buffer, storing
   that stack address in `g_debugText` and setting page mode 10 for `endMenuOrthoSetup()` to draw
   at `(32, 96)` — and still reports success `1` to its caller (see
   [missing resource return](../findings.md#the-page-loader-can-report-a-missing-resource-and-still-return-success)).
2. **Arcade attract timer (`AttractControl`):** `begin()` initializes `AttractFrames` to `3,600`
   (60 Hz) or `3,000` (50 Hz EU) and resets the counter to `0`. Each idle update increments the
   counter before testing strict `>`, so expiry sets on update `3,001` in Europe and `3,601` in
   Japan and North America; any button press resets the counter to `0` before that same update
   increments it to `1` (see
   [arcade idle expiry](../findings/regional-revisions.md#arcade-idle-expiry-is-one-update-later-than-the-nominal-minute)).

Proof: `src/core/menu/arcade_sessions.cpp`, `runArcadeSession()`, `IpicControl`; `src/core/menu/ipic_control.cpp`, `runArcadeMenu()`, `ArcadeUpdate::updatePage()`; `src/core/menu/arcade_attract.cpp`, `AttractFrames`, `AttractControl::begin()`, `ArcadeControl::pushStart()`, `ArcadeControl::runAttract()`; `src/core/menu/garage_panel_factories.cpp`, `gtmodePageCallbacks`, `gtmodePageCallbackCount`; `src/core/menu/gtmode_event_conditions.cpp`, `GtmodeControl::onUpdate()`; `src/core/menu/control_base.cpp`, `ControlBase::handlePauseCombo()`, `ControlBase::onUpdate()`; `src/core/menu/page_manager.cpp`, `gt2k_menu::loadControlPage()`; `src/core/menu/logger_render.cpp`, `setDebugText()`, `endMenuOrthoSetup()`, `g_debugText`.
