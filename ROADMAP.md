# PERIGEE — Roadmap

**Codename:** PERIGEE (internal; release title later) · Elite Dangerous feel/HUD/controls · HELION sheets art basis · EliteBook 8460p target
**Design:** `DESIGN.md` · **Research:** `~/workspace/perigee-research/elite-dangerous-research.md`
**Working method (proven on Hearthbound):** cycle-based iteration, screenshot verification both resolutions, warning-free builds, real-assert tests, versioned packages, private GitHub repo + snapshot pushes, EliteBook harness loop, mike verdicts gate each phase. Existing saves not a concern during testing unless mike says otherwise.

**Galaxy promise:** billions of stars in data (seeded procedural, generated on demand), authored human bubble ~200–400 systems, fringe + deep for exploration/exobiology/Khepri arcs. Capital ships, pilotable carriers (mobile stations), capital mining ship are flagship endgame — phased after the core loop proves itself, architected for from day one.

---

## Phase 0 — Cockpit / flight / HUD / docking
*The feel phase. Nothing else until flying is right.*
- One Aster starter ship, cockpit canopy + HUD (radar disc, pips, throttle/blue zone, heat, target panel, compass)
- 6DOF flight: mouse pitch/roll, weak yaw A/D, Q/E strafe, R/F vertical, W/S throttle, Tab boost, Z FA on/off, rotational correction
- One rotating station (HELION kit): mailslot, docking request, pad landing hologram, hangar, basic services shell
- Normal-space environment: planet/star sky (directional), traffic NPCs, asteroid field
- Screenshot harness + EliteBook loop from day one; settings/remapping; procedural engine/UI audio
- **Acceptance: mike flies, boosts, FA-off drifts, threads the mailslot, lands — and says it feels like Elite.** 47+ FPS on EliteBook.

## Phase 1 — Travel & galaxy skeleton
- Supercruise (gravity wells, blue-zone approach, safe disengage/emergency drop, exclusion zones)
- Hyperspace jumps, fuel + scooping + heat, jump range vs mass
- **Procedural galaxy v1:** seeded sector generation, star catalogue on demand, determinism tests; bubble authored ~50 systems first (grow to 200–400), fringe/deep generated
- Galaxy map (sector aggregates → stars, route plot fastest/economical, filters, bookmarks) + system map (orrery)
- Interdiction minigame (escape vector / submit / high-wake)
- **Acceptance:** plot a route across the bubble, jump/scoop/supercruise/dock; jump 500 ly into the deep and back; same seed/coords ⇒ same system, proven by tests + revisit.

## Phase 2 — Ships & outfitting
- 8–12 hulls across Aster/Titan Forge/Horizon (small/medium/large), shipyard, rebuy/insurance
- Modules: core/optional/hardpoint/utility, class+rating, power/mass/heat fitting puzzle, fire groups
- Engineering-lite (3 grades, deterministic, career materials)
- NPC ship variety + liveries from faction guides
- **Acceptance:** buy/fit three role builds (fighter/trader/explorer) that fly measurably differently; fitting screen clear at 1366×768.

## Phase 3 — Careers & living bubble
- Trade market (economy types, supply/demand, routes, smuggling), mining (hotspots, lasers, limpets, refinery, depletion)
- Combat/bounty (RES, nav beacons, conflict zones, kill-warrant, security, piracy), missions board + reputation/ranks
- Minor factions, influence/states, superpowers; bubble authored growth toward 200–400 systems
- Station services complete (market/outfitting/shipyard/missions/contacts/cartographics)
- **Acceptance:** earn a medium ship three different ways (trade/mine/bounty) without touching the others; faction war visibly changes a system.

## Phase 4 — Exploration & exobiology (orbit tier)
- Honk → FSS-lite → DSS probes; cartographics, first-discovery/mapped credit
- Biosignature detection + low-orbit sampling; species catalogue v1; sample sales
- Fringe anchor sites: derelicts, generation ships, first Khepri traces (Observer encounters, scan-don't-shoot)
- Nebulae/region sky identity across the deep
- **Acceptance:** 1,000 ly expedition loop (jump/scoop/honk/FSS/DSS/sample/return/sell) is profitable and tense; first Khepri contact is memorable.

## Phase 5 — Capital ships, carriers, capital mining
*Flagship phase — mike's divergences from Elite.*
- **Capital warship:** bridge cockpit, capital flight curves, turret fire groups, subsystem targeting, fighter bay, external capital docks, faction capital events
- **Carrier:** pilotable mobile station — hangars, services, storage, owner market, jump drive + fuel logistics, upkeep/crew, NPC dock/trade traffic, forward-base operations
- **Capital mining ship:** extractor arrays, refinery deck, ore holds, limpet swarms, ring strip-mining, carrier refinery link
- Capital jump drives (range/charge/fuel/arrival signature), capital interdiction rules, mass-lock
- **Acceptance:** buy/fly a capital in a faction battle; jump a carrier to the fringe, dock your fleet, run it as a profitable mobile station; strip-mine a ring with the capital miner and refine aboard.

## Phase 6 — Planetary landing & surface exobiology
- Glide → surface flight → landing (pads + rough terrain), surface ports
- On-surface exobiology sampling, species catalogue full, first-footfall credit
- SRV decision point (mike's call; default defer)
- Khepri surface sites, Guardian-analogue ruins, alien tech unlocks
- **Acceptance:** land, sample three species, lift off, sell — loop feels like exploration, not a minigame tax.

## Phase 7 — Factions at scale & alien war
- Powerplay-lite: pledge, merits, reinforce/acquire/undermine, territory tint, weekly tick
- Khepri incursion arcs toward the bubble; capital defense events; anti-Khepri tech progression
- Bubble expansion events (colonization drives into the fringe, carrier-supported)
- **Acceptance:** a Power war and a Khepri incursion both change where it's safe/profitable to fly.

## Phase 8 — LAN multiplayer (if mike wants it)
- Shared bubble instance, wings, carrier visits/trade, capital fleet actions
- Sim-authoritative protocol (designed in from Phase 0), identity/PIN, chat
- **Acceptance:** two pilots wing up, one docks at the other's carrier, jump together to the fringe.

---

## Cross-cutting (every phase)
- Screenshot harness views per feature, both resolutions, inspected before delivery
- Determinism + save-compat tests; galaxy seed contract never breaks silently
- EliteBook harness run + mike verdict per phase; feel verdicts (flight, docking, supercruise, capital handling) are gates, not polish
- Art passes from HELION sheets (hulls → stations → asteroids/environments → damage/VFX → icons), readable palette, no black-on-black
- Audio secondary to visuals/flight until mike says otherwise; procedural only
- Known-gaps ledger + changelog per cycle; versioned packages; save carry-forward notes

## Explicit deferrals
On-foot gameplay · ship interiors beyond cockpit/bridge · multicrew · atmospheric flight · full Powerplay politics · engineering grind/RNG · release title/branding (PERIGEE codename until mike chooses)
