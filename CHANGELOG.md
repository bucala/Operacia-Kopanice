# Changelog

## Unreleased

### Cabin surroundings

- Shape snowbanks around cabin walls using village terrain samples, with gaps for approaches and patrols.
- Add low snow-covered shrubs to village outskirts and campaign cabins without changing cover or navigation.

### Winter paths

- Blend cobble shoulders into the surrounding snow and vary exposed stone grain.
- Give planks directional grain and snow along their edges while keeping supply crates separate.

### Snow tracks

- Align boot soles with the direction of the feet and add a shaded tread and raised powder rim.

### Winter lighting

- Give the viaduct a lower sun angle and stronger snow bounce in the shade.
- Use slightly denser atmospheric fog in the forest missions, with stable tactical exposure.

## 1.0.0

- Samostatná 64-bitová zostava pre Windows s tromi operáciami.

### Mission briefings

- Open a dedicated briefing from the operations browser and keep the selected mission when returning.
- Show the full mission instructions before deployment and from the next-operation action.

### Tactical camera and inventory

- Add on-screen zoom and rotation while retaining the existing camera shortcuts.
- Show the recon shortcut on the action strip and allow Escape or a close button to dismiss inventory.
- Keep gameplay camera shortcuts inactive while menus are open.

### Menu shortcuts and return focus

- Open the controls guide through F1 or a dedicated menu entry.
- Use Shift+Tab to move backward and restore keyboard focus when returning from submenu screens.
- Let Escape close a menu opened over tactical planning while retaining the plan.

### Keyboard menu navigation

- Navigate the native menus with Tab and arrow keys, activate controls with Enter, and return with Escape.
- Highlight keyboard focus independently of hover and the selected option.

### Compact operations menu

- Stack mission thumbnails and briefing details in narrow windows, with separate Start and Back buttons.
- Fit interface settings above the footer and distinguish hover from the selected tab.

### Compact HUD and Slovak feedback

- Keep simulation state visible and dismiss routine notifications after four seconds.
- Scale the action strip for smaller windows and restore Slovak diacritics in order, stealth, and save feedback.

### Operations and tactical HUD redesign

- Add mission thumbnails, an objectives card and visible campaign completion to the operations screen.
- Move the minimap and roster to the left. Add a five-slot action strip, a collapsible inventory and compact order feedback.
- Use chamfered and hexagonal controls in black and brass, a clean Slovak wordmark and higher contrast patrol cones.

### Black and gold interface

- Add the repository's Operacia Kopanice logo to the native menu.
- Give menu controls, squad portraits, objectives and the tactical map a shared black and gold palette.
- Keep gameplay alert colors distinct and fit briefing details above the buttons in compact windows.

### Controls and targeting HUD

- Add a Slovak controls reference in the options menu with party selection, specialist abilities and synchronized orders.
- Show the active targeting tool above the action bar with a cancel button.
- Correct the vision cone tooltip and preserve failed order feedback while a tool is armed.

### Character interaction and equipment

- Fit a canvas field pack to the partisan's chest bone without adding collision.
- Animate throwing, close attacks and lifting a casualty, including a supported arm pose.
- Align prone movement with facing and clear old foot anchors on wake and reload.
- Share the shoulder attachment between pickup and saved games, with a rendered regression check.

### Windows DX12 startup

- Run Lumen on the graphics queue to mitigate intermittent first-frame GPU faults during shadow rendering. Keep Nanite and virtual shadow maps enabled.
- Add a repeatable DX12 launch check for all three missions with a separate log per process.

### Snow and riverbanks

- Shade wind-shaped drifts and fine crust across all three missions, fading small details with distance.
- Vary the shoreline away from the bridge and align the stationary ice with the bank profile.
- Keep water ripples continuous across adjacent noise cells and darken packed snow between stones.

### Winter village props

- Rebuild Winterwood at centimetre scale with extra detail on the house and a tighter Nanite fallback.
- Build the supply chest from bevelled boards with iron straps, fasteners and latches.
- Fit the two-box stack to bridge cover and align the village stores with the snow.
- Correct the command van scale and keep procedural foliage clear of vehicles.
- Space small props around all four cabin walls while reserving entrance approaches.

### Winter roads and river

- Sample the snow mesh to fit rounded cobbles and subdivided planks to the first mission.
- Limit road relief on the flat campaign maps and keep planks above the stone surface.
- Blend packed snow into irregular verges and add moving ripples beneath a fixed ice margin.

### Character movement and skinning

- Centre the two supplied meshes on the shared skeleton and adjust boot, coat and sleeve weights.
- Hold planted ankles through steering and blend back to the swing path at toe-off.
- Add a repeatable seven-second gait capture with per-ankle positions for the party and a guard.

### Winter palette, grounded cabins and boot prints · 2026-12-13

- Add cool daylight in shadows and wind-shaped snow detail across the campaign.
- Trim the imported wooden cabin's display base and place cabin foundations at
  the snow surface.
- Drive ankle motion by travel speed with separate planted and lifted phases.
  Footfalls leave fading boot impressions on snowy walkable ground.
- Smooth changes of travel direction and stopping for the party and guards.
- Ground campaign vehicles and supplies, vary timber grain and powder, and
  adjust vehicle roughness and metallic response beneath accumulated snow.

### Winter bridge collapse and guard vision · 2026-12-07

- Trigger a short snow burst and a slower rising dust plume during the live
  viaduct collapse. The material uses the mission clock and freezes during
  tactical pause. Loading the destroyed bridge skips the one-shot effect.
- Display a solid near field and diagonal hatching in peripheral vision. Both
  use one obstacle-clipped mesh per visible guard and share the AI's angle and
  range settings. Patrol, suspicion and combat have distinct tints.
- Add a posture hint to the eye button and a patrol close-up to the lighting
  review. The integration test checks prone detection in both zones.

### Winter viaduct surfaces · 2026-12-06

- Blend packed snow between cobbles into powder at the road shoulders. Keep the
  paving mask attached to the mesh when later missions move or scale the road.
- Give the river a quieter centre current, a shallow margin and a narrow ice
  fringe. Filter small reflected ripples by their projected size.

### Native Winter Readability and Tactical UI: 2026-10-20

- Fix derived rigs retaining WorldGridMaterial: explicitly bind the supplied
  textured material to player/guard render slots and verify every animated unit.
- Rebalance ambient light with a deterministic daylight probe, retain real sun
  shadows and reduce excessive local AO/near-camera fog.
- Rebuild four small PBR materials with albedo, roughness and normal controls,
  zero emission and a ground-snow fringe. Keep original textures/meshes/UVs/rigs;
  embed visual paving without changing navigation or object footprints.
- Add compact desktop status frames, unified action states and dock-gap input
  protection. Improve menu hierarchy, disabled rows and binary switches while
  preserving real-time commands, save state and narrow layout.

### Native Distraction Tactics: 2026-10-18

- Replace instant stone noise with a visible swept arc and delayed impact.
  Share arc prediction with hover/queued validation; reject unsupported ground,
  excessive range and walls while permitting throws over low cover.
- Add partisan whistle (Y), active-specialist HUD control, cooldown and free-hand
  validation. Integrate both lures into queues and synchronized team plans.
- Match UE hearing callbacks to original event ranges and apply wall attenuation;
  retain mobile investigation, fixed-sentry duty and combat priority. Show an
  investigation link only for actually visible guards, plus impact-range preview.
- Add save schema 3 airborne state with schema 1/2 reading and deterministic
  mid-flight reload without duplicate resource spending or impact.
- Add native rendered distraction/save/input regression and one small Lucide
  sound icon. No web runtime or packaged Windows/Android release is changed.

### Native Manual-Based Nonlethal Stealth: 2026-10-14

- Add explicit rear knockout (K) and binding (G), grounded unconscious/bound
  states and a 45-second real-time recovery interval for unbound guards.
  Retain lethal T; carrying requires a dead or bound unconscious enemy.
  Carrying disables running rather than retaining running footstep noise.
- Integrate typed knockout -> bind -> carry queues, contextual body clicks,
  HUD/queue/feedback icons, party-LoS casualty indicators and synchronized planning.
- Disable sight/hearing/patrol/combat while unconscious. Mobile patrols can free
  observed allies after complete navigation and unobstructed physical reach;
  fixed sentries remain at their post. Hidden/carried casualties cannot be freed.
- Stop already-scheduled unit/guard logic on the pause activation frame. Add
  save schema 2 body/timer/assistance state with backward reading of schema 1.
- Initialize the imported rig pose and grounded visual before its first tick,
  including paused startup/menu views.
- Add controlled rendered regression, actual K/G/F9 input, snapshot validation
  and load/reassembly checks, plus two small Lucide icon packages.
- Document manual references, own timings and provisional animations. Work only
  on native development branch; no web runtime or packaged EXE/APK update.

### Native Winter Lighting and Rustbound Bridge: 2026-10-13

- Replace the main mission's blockout bridge with the supplied Meshy Rustbound
  model, separating permanent supports, intact deck/rails and a fractured span.
  Preserve crossing/sabotage navigation and full-party safety; align the deck
  and collision surface with both banks. Retain legacy/editor fallback.
- Preserve horizontal proportions/UVs, normalize a 459.87 x 260 cm footprint and
  90 cm handrail, and import three Nanite meshes with 1024px PBR textures. Add
  restrained upward-facing snow in Unreal. Seven runtime packages add 13.6 MiB;
  original Blender/FBX/PNG sources, logs and build output remain outside upload.
- Rebalance native winter lighting with one movable soft-shadow sun, live sky
  capture, nonblack snow-reflected lower hemisphere and local ambient occlusion.
  Remove the competing shadowless directional fill and contrast darkening.
- Fix tactical camera exposure so bright snow, dark walls, zoom/orbit and pause
  do not drive adaptation. Keep character/building textures unchanged.
- Add a rendered four-quality lighting/bridge fixture and extend native load
  regression to verify intact/fractured bridge visibility. Work only on Unreal;
  no web runtime, deployment or new packaged Windows/Android build is changed.

### Main Native Modern Tactics: 2026-10-12

- Add independent one-action-per-member Command Mode drafts (Z), all-or-nothing
  validation and approach/readiness barriers before synchronized execution (Enter).
  Cancellation preserves ordinary queues during drafting; lost targets cancel an
  unreleased batch. Completion never automatically pauses the real-time game.
- Give the officer two first-aid kits (H): heal a living wounded ally by 60 health
  with a five-second cooldown, without resurrection. Retain shared stealth skills.
- Add versioned native quicksave/load (F5/F9) for inventory, queues, drafts, active
  batches, guards, bodies, mission objectives, bridge topology and camera. Rebuild
  navigation before restoring a paused wreck. Reject invalid snapshots before mutation.
- Remove inherited editor F5/F9 debug bindings that conflict with these controls.
- Add a draft tray, cancellation/execution tools, save/load menu entries and a
  clickable desktop schematic minimap with party-line-of-sight enemy markers.
- Instance existing shrubs, limestone rocks and crates around cabin perimeters
  outside reserved routes; keep this additional dressing nonblocking. Filter fine
  snow normals, reduce exposure and finish editor render-data compilation before pause.
- Add a rendered modernization fixture with actual hotkeys, friendly-marker healing,
  batch cancellation, save/travel/restore and desktop/portrait HUD checks. Include
  seven small Lucide icon textures, their regeneration tool and ISC license.
- Only the main Unreal game changes. No new heavy meshes, web deployment, shipping
  EXE/APK, co-op, six-specialist roster or multi-step synchronized timeline is claimed.

### Main Native World and Commandos 2 Input: 2026-10-11

- Work only on the main Unreal game. Study the supplied Commandos 2/BEL manuals
  and indexed mission documentation; record original Kopanice rules and limits in
  GAME_WORLD.md without redistributing manuals or copying mission scripts/assets.
- Replace the mixed mouse model with LMB commands/double-LMB run, RMB selection/
  drag/enemy-cone inspection, Ctrl membership toggle and RMB tool-only cancellation.
  Preserve Shift order append, separate touch input and optional Space/P pause.
- Require an explicitly armed silent attack for living guards. E/hand now targets
  typed objective approaches rather than executing an unrelated nearby action.
- Move guard spawn, facing, duty and timed routes into immutable mission data.
  Add fixed sentries to larger operations; they investigate/watch without chasing.
- Share live-world progress predicates across objective text/focus, objective
  interaction gates and extraction, including the full-team bridge safety rule.
- Make far crawling visually undetectable while retaining near-zone detection and
  independent hearing. Add native input/world regression fixtures and update guides.
- Normalize UE's synthesized pressed event on double-click so real mouse dispatch
  cannot duplicate a paused move or replay a targeted interaction. Planning tests
  wait for complete scene navigation, not just the first usable bridge path.
- No web runtime/deployment, asset packages, external dependencies or texture sizes changed.

### Web Tactical Readability: 2026-10-11

- Bring the web interface closer to native RTT controls: numbered friendly markers
  remain above scenery, use camera-correct 40 px hit regions, avoid HUD/each other
  and retain armed abilities and existing plans on selection. Add a saved toggle.
- Add a five-slot paged order tray with typed icons, ordinals, live execution/pause
  state and read-only camera inspection. Tail undo remains pause-only; each member
  retains an independent plan. Keep the enlarged dock clear of mobile messages.
- Reset stone-outline stroke width instead of inheriting wide road strokes, so
  cobbled paths no longer disappear into large flat bands.
- Add marker/layout/drawing/input/order regressions and browser checks for full
  queues, touch selection, settings reload, camera rotation and actual wheel zoom.
- No native runtime, mesh packages, texture resolution or dependencies changed.

### Real-Time Defaults: Native and Web

- Replace the default web GO entry point with a separate continuous-time RTT
  simulation: two-member selection, full destination paths via PathFinding.js,
  independent timed patrols, two-zone LoS detection, suspicion/investigation/combat,
  noise, stances, cooldown/ammo skills, takedowns, body carrying/hiding and extraction.
- Add three web operations, a continuous snow surface, animated river/bridge,
  existing sprite assets, clipped view cones, routes and contextual command feedback.
- Add main/operation/options/pause/result menus and persisted interface settings;
  remove turn/undo-turn controls from the default runtime. Tactical pause queues
  bounded orders; running commands replace plans only after successful validation.
- Add responsive mouse/touch controls, box/group selection, pinch zoom and pan;
  rejected targets, cancelled pointers and pinch release cannot issue stray orders.
- Start native missions running immediately after NavMesh readiness. Keep true
  tactical pause optional and preserve its state across menus. Keep explicit legacy
  grid mode and isolated planning fixtures separate from production startup.
- Add a rendered native real-time startup fixture, web simulation/input tests and
  desktop/mobile Playwright verification. Preserve historical GO tests as legacy
  coverage, not evidence for the new real-time runtime.
- Make the pnpm-only preinstall guard work on Windows without a POSIX shell.

### Unreal Demo

- Unify hover previews and order navigation checks, including endpoint projection
  tolerance, queued origins and the active unit's group formation offset. Do not
  draw misleading routes into water, elevated goals or inaccessible interiors.
- Add short noninteractive world command acknowledgements: green accepted,
  red rejected and amber partially accepted, with group acceptance counts and
  named failure messages. Preserve rejected units' plans and fade on real time
  during tactical pause; suppress indicators behind HUD panels and in menus/results.
- Let recent rejection messages briefly take priority over armed-target prompts,
  retaining the armed ability for retry; preview the explicitly armed approach type.
- Add native preview, queue-capacity, acknowledgement and rendered responsive-HUD
  regressions without changing AI perception or skill-resource consumption.
- Add a paged tactical order tray for the active specialist, with typed action/
  stance icons, ordinal numbers, execution state and order inspection on tap.
- Add pause-only tail undo via Backspace or the undo icon, preserving an already
  started path and the other specialist's plan. Disabled controls consume clicks
  without passing orders through to terrain; full selected-unit stop remains S/X.
- Add small numbered party markers rendered over scenery, with distinct active/
  selected colours, hover names, desktop/Shift selection and touch selection.
  Marker clicks never issue terrain orders or consume armed abilities.
- Keep adjacent markers separate and outside HUD panels; recompute their geometry
  from the current camera and suppress offscreen, dead, hidden and enemy units.
  Add a persisted interface toggle and native occluded-selection regressions.
- Make the new missions' forest functional: instanced firs have narrow physical
  trunk/nav proxies, rocks block movement and sight, and shrubs provide
  height-bounded crouch/prone concealment without blocking paths.
- Preserve patrol, objective and service clearings; show a live KRYT portrait badge.
  Standing immediately removes concealment; new maps no longer inherit Mission 1's
  virtual cover point. Add native forest collision, sight and cover regressions,
  plus a real queued approach into shrub cover during each campaign playthrough.
- Add two authored 86.4 m real-time missions: retrieve the forest courier documents
  and sabotage a command post, each with three live patrols and two-member extraction.
- Integrate budgeted Nanite Winterwood cabin and Olive Command Caravan derivatives
  from supplied Blender files; reuse instanced forest, rocks, cars, paths and cover.
- Replace the small pause panel with main/pause, mission selection, briefing,
  results/next-operation, graphics/camera/interface settings and restart/quit confirmations.
- Persist completed missions, objective-marker visibility and camera sensitivity;
  retain active pause and queued commands when leaving menu. Add objective camera focus.
- Wait for complete navigation construction before planning pause on larger maps;
  block early pause/menu input from freezing construction. Add rendered campaign/menu
  fixtures including real level travel with live patrols.
- Keep forest instances on visible actors and save Nanite/instancing material usage
  flags; fail rendered smoke runs when the engine substitutes the default material.
- Validate complete agent-specific navigation routes before accepting movement,
  guard/body approaches or contextual interactions. Reject inaccessible water,
  interiors, elevated targets and disconnected banks without cancelling prior orders.
- Check appended routes from the last queued destination and recheck navigation
  once when execution starts; retain later orders if a target becomes unreachable.
- Require vertical reach and line of sight for body pickup as well as takedown,
  preventing attachments through walls; add rendered navigation/reach regressions.
- Make desktop controls Commandos-like stealth RTT: left-click/drag selects units,
  right-click issues contextual movement/takedown/body orders and approaches TNT,
  detonator or body cover before interacting. Retain separate touch-tap behavior.
- Add double-right-click running with paused/Shift queue promotion, Ctrl+A living
  party selection, Tab specialist cycling, S stop and Escape/right-click target cancel.
  Preserve crouch/prone during ordinary movement and isolate skills to the active unit.
- Add arrow-key camera pan and suppress stale pointer deltas on camera drag start;
  provide contextual cursor/path previews and rendered RTT input regression checks.
- Block bridge sabotage until both living party members have completely cleared
  the span onto the east bank. Rejected detonations preserve the bridge, NavMesh
  route and noise state; the objective now reports the party's crossing progress.
- Replan Mission 1 patrols with authored watch directions and dwell times. The west
  guard faces away from the party for 12 seconds, watches the bridge for 2 seconds,
  then turns north before returning. The east guard patrols the southern bank.
- Add a live-AI mission fixture covering a 40-second safe start, TNT collection,
  timed bridge crossing, sabotage and extraction without disabling guards.
- Add lightweight 14-bone derivatives of the supplied Partisan and Officer models
  for all party members and guards, normalized to 180 cm with shared textures.
- Drive limb animation from real-time movement and smooth stance changes. Apply
  pelvis offsets in component centimetres to prevent FBX scale/axis amplification;
  cap cadence and test lateral stability and vertical bob over a complete cycle.
- Blend snow into road edges, add shallow-water shoreline colour and wood snow dust.
- Make menu labels clickable, add mission restart, hover feedback, inventory/order
  icons, real-time status and armed-ability feedback.

- Persist real-time view-cone, path-preview, stepped-camera and graphics-quality
  preferences between launches in local GameUserSettings.ini.
- Display named graphics presets instead of numeric quality levels; turning off
  path preview immediately clears the hover route.
- Keep integration smoke fixtures isolated from player preference files.

### Added

- Added mouse-wheel/trackpad-pinch zoom for the game board, plus discoverable −/+ buttons in the top bar; zoom is clamped to a min/max range around each level's fit-to-screen view and survives window resize.
- Restored CI (`.github/workflows/ci.yml`): typecheck, unit tests, and a production build now run on every push/PR for `@workspace/operacia-kopanice`. There was no CI at all after the pnpm workspace migration.
- Restored `test/progress.test.ts` (level unlocking, best-turn persistence), which was dropped during the same migration even though `progress.ts` stayed in production.
- Restored and rewrote `docs/GO-DESIGN.md` and `docs/ASSETS.md` for the current game: 8 levels, village decorations, officer alerts, and the generator/stone/bell distraction mechanics (the old copies only described the original 3-level version and a JSON-manifest sprite pipeline that no longer exists).
- Documented the workspace layout and the real-time engine's removal in `replit.md` ("Where things live", "Architecture decisions", "Gotchas" — previously placeholders).

### Removed

- Removed the original real-time isometric stealth engine (`src/systems`, `src/game`, `src/ai`, `src/skills`, `src/integrations`, `src/map`, the ECS `src/components` and `src/core/ecs`) — ~9,000 lines, unreachable from the GO game's entry point since the July turn-based transformation and never wired back in. Still available in git history if a real-time mode is revisited.
- Removed the unused shadcn/ui component library, hooks, and scaffold page (55 files) and ~30 unused npm dependencies (Radix, Tailwind, React Query, react-hook-form, wouter, and others) — none were imported by the shipped game; only `react`/`react-dom` (mounting the vanilla-DOM `GoApp`) were ever used.
- Removed the sprite/tile/audio/map JSON manifests under `public/assets/` that only the removed engine read; the GO renderer has always loaded its sprite PNGs directly.
- Removed the menu subtitle ("Ťahová taktická hádanka · v štýle Lara Croft GO") under the logo.

### Changed

- Removed the main menu logo's baked-in dark background (luminance-keyed to transparent) so it sits directly on the menu panel instead of inside its own boxed rectangle; dropped the now-redundant `.brand` background/border and gave the mark an alpha-aware drop-shadow instead of a box-shadow. Also cropped and downscaled the source PNG (4.1 MB → 328 KB) to its actual display size.
- Reworked red text in the HUD: locked level names in the menu no longer clash with the gold "zamknuté" badge on the same row (now share the same muted tone); the win/lose outcome icons gained a soft colour-matched glow instead of sitting flat.
- Rebuilt the menu and in-mission interface around the dark tactical, brass-framed Operácia Kopanice visual system.
- Added a reusable geometric game logo and a matching browser icon.
- Connected enemy portrait cards to temporary map highlights for live guards and added each type's maximum sight range to the card.
- Reworked the enemy panel as an interactive, brass-accented responsive strip that remains usable on narrow screens.
- Hardened the mission recovery controls: turn-boundary snapshots restore player, guards, gates, and phase; Reset starts the current mission cleanly without touching saved progress.
- Added accessible labels and keyboard-repeat protection for Undo, Reset, Menu, and recovery shortcuts.
- Added deterministic officer-to-infantry alerts: reaching an officer's sight edge reverses nearby patrol routes and surfaces an amber warning on the board and enemy panel.
- Added one-use generator distractions: `E` or standing-cell click consumes one turn and deterministically redirects nearby guards, with clear available/spent board states.
- Replaced the generated menu mark with the supplied Operácia Kopanice logo and derived a matching square PNG application icon.
- Reworked the Operácia Kopanice GO board toward a snowy village composition with larger isometric cells and compact single-cell character sprites.
- Added visual terrain distinctions for snow, roads, planks, and mud.
- Added declarative village decorations for houses, trees, crates, and fences across the existing missions.
- Added tree and rock cover as movement and sight blockers while preserving the existing deterministic guard and undo rules.
- Added explicit collision flags for village decorations, with solid houses and trees defaulting to movement and sight blockers.
- Switched house and village decoration sprites to standard alpha compositing so transparent pixels remain transparent.
- Repositioned the desktop HUD around the active board and introduced a compact mobile arrangement.
