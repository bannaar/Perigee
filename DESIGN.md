# PERIGEE — Design Document

**Codename:** PERIGEE (internal only; release title to be chosen later)
**Genre:** First-person cockpit space sim — Elite Dangerous feel/HUD/controls, HELION art asset sheets as visual basis
**Target hardware:** HP EliteBook 8460p — i5-2410M, 8 GB RAM, Intel HD 3000 (Mesa OpenGL 3.3), Linux Mint, 1366×768
**Art basis:** mike's HELION asset sheets (`~/workspace/ship-reference/`, 49 sheets) — manufacturers, ship families, station kit, asteroids/mining, Khepri aliens, faction guides, VFX/damage/material atlases, UI palette, tri budgets
**Research basis:** `~/workspace/perigee-research/elite-dangerous-research.md`
**Clean-room rule:** Elite mechanics, HUD layout principles, and control feel are reimplemented from research. No Frontier assets, names, text, ship designs, or audio. Art/names/lore come from mike's HELION sheets, adapted into PERIGEE-original canon (distinct from both Elite and HELION unless mike directs otherwise).

---

## 1. Vision

You are a pilot in a cockpit, not a commander clicking orders. Three travel regimes — normal space (dogfight/dock), supercruise (in-system FTL), hyperspace (system-to-system) — inside a galaxy that is genuinely Elite-sized: **billions of stars in data, a handcrafted human bubble to live in, and an effectively endless procedural deep to explore.** Careers emerge from outfitting: trade, mine, bounty hunt, explore, run missions, pledge to powers — and, beyond Elite, **own and pilot capital ships, carriers as mobile stations, and a capital mining platform.**

### Pillars
1. **Cockpit first.** Flight feel, HUD identity, docking ritual before content breadth. If flying doesn't feel right, nothing else matters.
2. **HELION sheets are the art bible.** Aster / Titan Forge / Horizon manufacturers, Khepri organic menace, faction liveries, station kit, asteroid/mineral language, VFX atlas, damage states, UI palette. Cel/lofted procedural geometry within sheet tri budgets.
3. **Galaxy scale, bubble home.** Procedural galaxy of billions (seeded, generated on demand, never stored); authored human bubble of ~200–400 systems where civilization, economy, and politics live; exploration/exobiology/alien arcs push outward.
4. **Big ships are real ships.** Capital warships, pilotable carriers (player-owned mobile stations), and capital mining ship — flown from a bridge, not menu-jumped.
5. **Reuse the proven stack.** C++17/SDL2/OpenGL cel renderer, sim/client split, procedural audio, screenshot harness + EliteBook verification loop (Hearthbound/VOIDWRIGHT lessons). Fresh architecture for 6DOF flight and galaxy scale; borrow modules, don't fork.

---

## 2. Galaxy architecture (the scale problem, solved on paper first)

Elite's trick is not storing 400 billion systems — it's **deterministic generation**: every star is a function of a seed and its coordinates, computed when needed, identical every visit, for every player. PERIGEE uses the same architecture, sized for an EliteBook.

### 2.1 Three tiers of space

| Tier | What | Count | Source |
|---|---|---|---|
| **The Bubble** | Human-inhabited space: stations, factions, economy, missions, politics | ~200–400 systems at launch, growable | Handcrafted/authored data (names, economies, factions, station placement) over procedural system bodies |
| **The Fringe** | Colonization frontier: sparse outposts, mining colonies, faction expansion, first alien traces | Thousands of systems | Procedural with inhabited-flag probability falling off with distance from bubble; authored anchor sites |
| **The Deep** | Uninhabited galaxy: exploration, exobiology, Khepri arcs, generation-ship derelicts, nebulae | Billions of stars in data | Pure seeded procedural; generated on demand, never persisted except player discoveries |

The bubble gives the game a home with authored quality; the fringe gives expansion and alien-arc staging; the deep gives Elite's "go anywhere, first footfall" promise. Ship sizes (capital/carrier jump ranges, fuel logistics) are designed against this geography: bubble hops are short, fringe expeditions need tankers/carriers, deep voyages are carrier-supported campaigns.

### 2.2 Procedural galaxy generation

- **Galaxy model:** spiral galaxy ~100,000 ly across, ~1,000 ly thick disc + central bulge + halo, defined by density functions (arms, bulge, core, voids). Star existence is decided per spatial cell: divide space into sectors (e.g. 10 ly cubes, octree-addressed); each sector's RNG (seeded by galaxy seed + sector coordinates) decides how many stars, where, and of what class, weighted by local density. Any sector can be generated independently, in any order, identically — this is what makes billions of stars free.
- **Star identity:** a star is `(sector, index)`; its properties (class O–M + exotic: neutron, white dwarf, black hole, carbon, Wolf-Rayet), mass, radius, luminosity, age, metallicity, and system seed all derive from hashing its identity. Names: authored in the bubble; procedural catalogue names in the deep (sector-code + index, Elite-style), with player first-discovery naming credit recorded.
- **Determinism contract:** same seed + same coordinates ⇒ same star, same system, forever, across saves and (later) LAN peers. The save file stores only *deltas*: discoveries, first-mapped credits, bookmarks, faction state, player assets. Galaxy seed is fixed per universe; changing it is a new universe.
- **Performance:** galaxy map renders sector aggregates (density sprites) zoomed out, individual stars zoomed in; route plotting runs A* over generated neighbor stars within jump range, generated lazily along the corridor. Memory: kilobytes per visited sector, discarded when unvisited.

### 2.3 System generation

From the system seed: star(s) (binary/trinary with barycenters), planets by orbital zones (hot/warm/cold, snow line), planet classes (rocky, metal-rich, high-metal-content, gas giant I–V, ice, water world, earth-like rare, ammonia rare), rings, belts, moons, surface gravity/temperature/pressure, atmosphere type, volcanism, **biosignature potential** (exobiology, §7), resource composition (mining), signal sources. Inhabited systems overlay authored data: stations (orbiting specific bodies), factions, economy, population, security, state. System bodies are generated once per visit and cached; orbital positions are a function of game time (deterministic ephemeris, no integration drift).

### 2.4 Scale, coordinates, floating origin

Three nested frames, each honest at its own scale:
- **Galaxy frame:** light-years, double precision, star positions only. Never rendered directly except galaxy map.
- **System frame:** light-seconds / AU, double precision, body ephemeris + supercruise positions. Supercruise speeds (30 km/s → ~2000c) and gravity-well speed caps live here.
- **Local frame:** meters, float, normal-space flight/docking/combat around a **floating origin** anchored to the player's current point of interest (station, belt, ship). Origin rebases when the player crosses thresholds; physics and rendering always work near zero. Capital ships/carriers (hundreds of meters) and station interiors are local-frame citizens; their supercruise/hyperspace presence is a system/galaxy-frame point with mass-lock radius.

Directional sky (planet/sun/nebula at fixed world directions — Hearthbound lesson), log-distance brackets, and regime-specific HUD scales keep each frame readable.

### 2.5 Travel regimes

- **Normal space:** m/s, 6DOF flight (§3), docking, combat, mining.
- **Supercruise:** in-system FTL; speed capped by nearest gravity well; blue-zone approach discipline, safe disengage vs emergency drop, exclusion zones, **interdiction** tug-of-war (escape vector / submit / high-wake). Capital ships supercruise slowly and mass-lock hard; carriers supercruise like stations with engines — ponderous, conspicuous, interdictable only by capital-grade interdictors.
- **Hyperspace:** jump to target star, arrive facing it, scoop or burn. Range from FSD class vs mass; fuel logistics matter. **Capital/carrier jump drives** are separate: longer range, charge time, fuel (special isotope), arrival signature everyone in system sees — moving a carrier is an event. Neutron/white-dwarf supercharge later.

---

## 3. Flight model & controls (Elite standard, mike's muscle memory)

- **6DOF, strong pitch/roll, weak yaw — sacred.** Mouse pitch+roll, A/D yaw, Q/E lateral, R/F vertical, W/S throttle (persistent, presets, reverse, X zero). Ships turn by banking.
- **Blue zone** throttle band = optimal turn; speed gauge shows it; supercruise ETA discipline.
- **Flight Assist on/off (Z):** FA-on aircraft-like damping; FA-off Newtonian drift/reversals, higher turn authority. Rotational correction in stations separate.
- **Boost (Tab):** ENG capacitor, thrust burst + heat. **Heat** management across FSD/weapons/scooping/silent running.
- **Pips SYS/ENG/WEP** (arrows, 6 pips, half-pip stealing) — constant micro-decisions, core combat loop.
- **Fire groups,** hardpoints deploy (U), fixed/gimballed/turreted, chaff, heat sinks, shield cells.
- **Capital flight:** same controls, capital response curves — slow pitch/roll, near-zero yaw, massive inertia, FA always effectively on, thruster plumes like weather. Bridge cockpit, turret fire groups, fighter bay launch. **Carrier flight:** station-keeping thrust, docking for other ships while underway (slow), jump drive spool as a ceremony.
- Everything remappable; HOTAS/gamepad via SDL later; mouse widget/deadzone tuning is a feel feature, not a setting afterthought.

## 4. HUD (the cockpit is the game)

Elite layout geometry at 1366×768, HELION UI palette recolor (deep space/teal/amber; orange = warning/combat, blue = analysis semantics):
- **Center:** reticle, target brackets/lead, compass dot.
- **Radar disc bottom-center** (non-negotiable identity): 3D contacts on flight plane with stems, color/shape coding (friendly/neutral/hostile, hardpoints stowed/deployed), zoomable. Heat left, speed + blue zone right.
- **Right:** own-ship hologram, shield rings, hull %, pips + capacitor bars, fuel, status icons.
- **Left:** target hologram + info panel (name/ship/faction/wanted/rank); comms top-left; info/warnings top-right.
- **Panels 1/2/3/4:** nav/targets/contacts (docking request), comms, role, ship systems/fire groups/inventory.
- **Combat vs Analysis mode (M):** weapons vs scanners/mining tools, bracket color language.
- **Capital/carrier bridge HUD:** same grammar, wider radar, subsystem status, fighter/dock traffic board, jump spool readout. One HUD language at every ship size.

## 5. Ships & outfitting

**Hull = slots:** hardpoints (S/M/L/Huge, capital turret mounts), utility mounts, core internals (bulkheads, power plant, thrusters, FSD, life support, distributor, sensors, fuel tank), optional internals (cargo, shield, scoop, refinery, limpets, cabins, hangars, fighter bay, refinery deck). **Class = size, rating E→A = quality** with mass/power/heat tradeoffs; jump range falls with mass. Engineering-lite: 3 grades, deterministic, materials from careers. Rebuy/insurance stakes.

### Ship classes
| Class | Role | Examples (HELION families) | Docking |
|---|---|---|---|
| Small | Starter, fighter, explorer | Aster Sidewinder/Raptor, Horizon Pathfinder | Anywhere |
| Medium | Multirole, miner, trader | Titan Forge Nomad/Porter, Horizon Sentinel | Anywhere |
| Large | Hauler, combat, passenger | Titan Forge Mule, Horizon heavy | Large pads only |
| **Capital** | Warship: turret broadside, fighter bay, subsystem warfare | Faction capital hulls from sheet scale chart | External capital dock / carrier |
| **Carrier** | **Pilotable player-owned mobile station:** hangars, services, storage, jump drive | Titan Forge carrier frame | Is the station; others dock with it |
| **Capital miner** | Strip-mining platform: capital extractor arrays, refinery deck, ore holds, limpet swarms | Titan Forge industrial capital | External dock / carrier refinery link |

~10–14 sub-capital hulls for v1 from sheet families; capital/carrier/capital-miner as flagship endgame hulls (one each at first, faction variants later). Tri budgets from sheets (starter 800–1,200 … frigate 1,800–3,000; capitals/carriers budgeted by LOD, silhouette-first).

### Carriers as mobile stations (mike directive)
Pilotable in normal space and supercruise, jumpable between systems. Services aboard: dock/undock for player + NPC ships, repair/refuel/restock, outfitting (stocked by owner), shipyard storage (owner's fleet), commodity market (owner-set prices — a player shop), cartographics uplink, missions board (owner-posted later). Upkeep: fuel, crew wages, maintenance; tritium-analogue jump fuel mined/refined or bought. Parked carrier = forward base for fringe/deep expeditions, mining operations, alien-arc staging. NPC traffic docks, trades, and pays fees. A carrier is the endgame home Elite never quite delivered.

## 6. Stations, docking, economy, factions

- **Rotating starports** (HELION station kit tiers: outpost / industrial / major hub), mailslot with red/green lights, docking request <7.5 km, assigned pad, timers, no-fire zone, speed limit, rotational correction, landing hologram, hangar services (market, outfitting, shipyard, missions, contacts, cartographics, one-click repair/refuel/restock). Outposts: external pads, small/medium only. Capital external docks + carrier docking.
- **Economy:** per-station economy types, supply/demand, profit routes, rare goods, smuggling (silent running, scans, fines), market compare UI. Bubble economy simulated at 1 Hz aggregate; fringe/deep have no economy until a carrier brings one.
- **Factions:** minor factions own stations/systems; influence + states (boom/war/lockdown/famine); superpowers from faction guides (Commonwealth, Directorate, Red Wake pirates + fringe powers); reputation/ranks unlock ships/permits. Powerplay-lite later: pledge, merits, territory tint.
- **Missions:** board per faction — delivery, courier, assassination, massacre, mining, passenger, salvage, exobiology survey, alien-site reconnaissance. Rank/reputation gates pay.

## 7. Exploration, exobiology, alien arcs

- **Exploration:** honk (discovery scanner) → FSS-lite frequency tuning → DSS probes (surface mapping, hotspots, signals). Cartographics sales, first-discovery/first-mapped credit, fuel scoop + heat discipline. The deep makes this endless; the bubble makes it learnable.
- **Exobiology:** biosignature bodies from system gen; land (Phase 6) or low-orbit sample (earlier), genetic sampler minigame, species catalogue per planet type/atmosphere, sell samples, first-footfall credit. Flora/fauna procedural from sheet environment language; some species are resources, some are hazards, a few are *wrong* (Khepri-adjacent).
- **Khepri alien arcs:** Observer/Guardian organic menace from the sheets — membrane wings, sensor eyes, carapace. Staged arcs: fringe signals → derelict sites → encounters (scan, don't shoot — first) → incursions toward the bubble → capital-scale Guardian events. Alien technology unlocks modules (anti-Khepri weapons, sensors, jump enhancements). Original lore, escalating, tied to exploration depth: the further out, the older and stranger.

## 8. Careers

Trade · mining (belt/ring hotspots, lasers, limpets, refinery; capital miner strip-mining endgame) · bounty/combat (RES, nav beacons, conflict zones, kill-warrant, security response, piracy) · exploration/exobiology · missions/passengers · smuggling · carrier operations (mobile trade/refuel/repair business) · capital warfare (faction wars, Khepri defense). NPC traffic/pirates/security everywhere civilization reaches; the deep is empty until you bring civilization with you.

## 9. Audio

Procedural synth (Hearthbound lineage): per-ship engine personalities, boost stress, hull creaks, FSD charge/countdown, supercruise rumble, interdiction alarm, station ambience/announcers, docking music, UI sonic branding, ship computer voice warnings, scanner honk, capital/carrier bridge ambience (deep thrusters, dock traffic). No Frontier samples/music.

## 10. Architecture & budgets

- `sim/`: flight physics (rigid body, thruster model, FA), galaxy/system generation, economy/factions/missions, NPC AI. Fixed timestep 60 Hz flight / 1 Hz economy. Sim-authoritative from day one (LAN door open).
- `client/`: cockpit/bridge renderer (canopy per manufacturer), HUD/panels/maps, cel art builders from sheets, audio synth, screenshot harness views from day one.
- **EliteBook budgets:** 1366×768, cel geometry, sheet tri budgets, no PBR/shadows/post; <200 draw calls normal space; galaxy map sector-aggregate rendering; generation on demand with caching; RAM budget 4 GB (of 8) leaving OS headroom; 47+ FPS target in cockpit (Hearthbound proved 47–53 on this hardware).
- **Save:** player state + universe deltas only (discoveries, faction state, assets, carrier position/inventory). Galaxy itself is the seed. Save slots, export/import, checksum (Hearthbound lessons).

## 11. Scope discipline

**In:** flight/HUD/docking, supercruise/hyperspace/interdiction, bubble + procedural galaxy, ships/outfitting, careers, exploration/exobiology, factions, capital/carrier/capital-miner, Khepri arcs, procedural audio.
**Deferred/cut:** on-foot/SRV (decision point Phase 6), ship interiors beyond cockpit/bridge, multicrew, full Powerplay politics, engineering grind, atmospheric flight model. LAN multiplayer Phase 7+ if desired — sim design keeps the door open, single-player feel comes first.

## 12. Risks

- Flight feel subjective → Phase 0 acceptance is mike's hands, iterate early.
- Galaxy scale bugs → determinism tests (same seed/coords ⇒ same system) in CI from Phase 1; floating origin from day one.
- Capital/carrier scope → one hull each first, reuse station/docking systems; carrier = station sim + flight, not a new game.
- HUD legibility 1366×768 → radar/panels sized first, font lessons applied.
- IP → mechanics/principles only; original names/art/lore; PERIGEE is a codename, release title later.
- Performance → budgets above, harness-verified on EliteBook every phase.
