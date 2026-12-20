# Product Requirements Document (PRD)
## Mythic Brawl: Gods of the Anvil and Thunder

> **Historical planning document:** describes the original PC/console vision. The shipped native Android v1.1.0 scope is documented in [`README.md`](../README.md) and [`UPGRADE_NOTES.md`](./UPGRADE_NOTES.md).

**Version:** 1.0  
**Date:** 2026-12-15  
**Author:** Product / Game Design  
**Status:** Draft for stakeholder review

---

## 1. Executive Summary

**Mythic Brawl: Gods of the Anvil and Thunder** is a premium 3D fighting game for PC and consoles featuring Igbo and Yoruba deities as playable fighters. The game combines classic, competitive 2.5D fighting-game logic (side-view plane, frame-precise combat, rollback netcode) with modern 3D presentation (cinematic stages, high-fidelity character models, VFX-driven divine abilities).

The product goal is to deliver a mechanically deep, tournament-viable fighter that authentically celebrates West African (Nigerian Igbo and Yoruba) mythological traditions through respectful character design, worldbuilding, music, and narrative framing.

### Core Promise
> "Feel the weight of thunder, iron, wind, and earth — a competitive fighting game where every god fights like their myth."

---

## 2. Research Basis & Informed Decisions

This PRD is informed by research into (1) Igbo and Yoruba mythology and deity attributes, (2) modern fighting-game systems, and (3) rollback netcode architecture.

### 2.1 Mythology Research (Design Inputs)

| Tradition | Deity | Mythological domains (research) | Gameplay translation |
|---|---|---|---|
| Igbo | **Amadioha** | Thunder, lightning, divine justice; associated with white ram, red/white symbolism, thunderbolt; enforcer of oaths/covenants; linked with Ani/Ala (earth) | Heavy striker with lightning-charged strikes, justice/counter mechanics, thunderbolt super |
| Igbo | **Ikenga** | Personal power, achievement, war, right hand/agency; horned iconography; sword and severed-head/human-achievement motifs in shrines; success through effort | Technical footsies fighter with sword/shield stance, momentum/achievement meter, precise confirms |
| Igbo | **Ala (Ani)** | Earth goddess, morality, fertility, guardian of law/custom (omenala), underworld of ancestors; offenses against her are grave | Grappler/zone-control hybrid using earth pillars, roots, quakes, command grabs; defensive "law" punishes |
| Yoruba | **Shango (Ṣàngó)** | Thunder, lightning, fire, justice, virility, drumming/dance; double-headed axe (oshe); red/white; former king of Oyo deified | Aggressive rushdown with axe swings, fire-lightning mixups, explosive pressure |
| Yoruba | **Ogun (Ògún)** | Iron, war, blacksmithing, labor, technology, roads; machetes/swords/iron tools; green/black; fierce, disciplined | Mid-range weapon specialist with iron-forged arms, armor interactions, forge/buff mechanics |
| Yoruba | **Oya (Ọya)** | Wind, storms, lightning, transformation, guardian of cemetery gates; warrior queen; associated with change and upheaval; buffalo/tornado imagery | High-mobility mixup fighter with wind dashes, tornado traps, air control, stance transitions |

**Cultural design principles (from research):**
- Treat deities as living cultural/religious figures, not generic "monsters." Avoid caricature.
- Avoid colonial distortions (e.g., Ekwensu is not "Satan"; represent as strategic force of change/chaos if used later).
- Use authentic symbols, colors, materials, and names with correct diacritics in UI where feasible.
- Consult cultural practitioners/scholars from Igbo and Yoruba communities during pre-production and before release.
- Include in-game codex with sourced, respectful lore notes and pronunciation guides.

### 2.2 Fighting Game Architecture Research (Design Inputs)

Research confirms the following industry-standard decisions for a competitive 3D fighter:

| Decision | Rationale | Research basis |
|---|---|---|
| **2.5D gameplay plane** (3D visuals, 2D fight plane) | Competitive clarity, readable spacing/hitboxes, proven in SF/Tekken side-view modes; simplifies deterministic simulation | Fighting-game architecture practice; 3D fighters use constrained plane for competitive modes |
| **Fixed-timestep deterministic simulation (60 Hz)** | Required for rollback netcode and frame-data fairness; identical inputs must produce identical state | GGPO/rollback fundamentals; deterministic simulation requirement |
| **Rollback netcode (GGPO-style)** | Gold standard for responsive online fighting games; prediction + rollback/resim on mismatch hides latency | GGPO model, modern UE5 rollback plugin patterns, fighting-game netcode literature |
| **Finite State Machine (FSM) per character** | Explicit states (idle/walk/jump/attack/block/hitstun/knockdown) with legal transitions; supports cancel windows and frame rules | Core fighting-game system design; frame-data-driven action design |
| **Frame-data-driven moves** | Startup/active/recovery/hitstun/blockstun/hitstop defined in data tables; decouples tuning from code | Industry practice for balance iteration and testability |
| **Hitbox/hurtbox separation** | Attack boxes active only on active frames; hurtboxes per pose; data-driven per animation frame | Standard combat system design |
| **Input buffer + command parser** | Motion/direction+button buffering (6-10 frame buffer) for reliable specials/supers; leniency without slop | Core fighting-game input processing |
| **Server-assisted matchmaking, peer-to-peer gameplay** | Matchmaking/lobbies/ranked services centralized; fight simulation peer-to-peer with rollback for low latency | Common GGPO integration pattern |

### 2.3 Technology Decision (Summary)

- **Engine:** Unreal Engine 5 (UE5) — high-fidelity 3D characters/VFX, Nanite/Lumen capability (with fighting-game performance constraints), strong animation tooling, Gameplay Ability System (GAS) adaptable for moves, existing rollback plugin ecosystem (e.g., Rollback Core pattern) as reference.
- **Netcode:** Custom GGPO-style rollback layer integrated with deterministic UE5 gameplay simulation; fixed 60-tick sim, state snapshot/restore for gameplay-critical state.
- **Physics:** Deterministic custom gameplay collision for combat (hitboxes/hurtboxes); visual physics (cloth/destruction) cosmetic-only and non-authoritative.
- **Target platforms:** PC (Steam) at launch; PlayStation 5 / Xbox Series X|S post-launch (Phase 2).

---

## 3. Product Goals

### 3.1 Goals
1. Ship a mechanically solid 1v1 3D fighter with 6 playable gods at launch.
2. Achieve "good-feeling" offline combat: responsive controls, clear hit feedback, stable 60 FPS.
3. Deliver playable online matches with rollback netcode (target: acceptable experience up to ~150 ms RTT, excellent under 80 ms).
4. Represent Igbo and Yoruba mythologies with authenticity, beauty, and respect.
5. Build a foundation for live balance patches, DLC characters, and esports/community events.

### 3.2 Non-Goals (Launch)
- No 3D free-movement arena combat (Tekken-style 3D sidestep) at launch; 2.5D plane only.
- No cross-platform play at launch (planned Phase 2).
- No in-match real-money gambling/loot boxes.
- No mobile port at launch.
- No full story campaign cinematics AAA length (launch includes arcade/story-lite mode with illustrated cutscenes).

---

## 4. Target Audience

| Segment | Description | Need |
|---|---|---|
| Core fighting-game players | FGC players, lab monsters, ranked grinders | Tight controls, rollback, frame data, training mode |
| Cultural/mythology enthusiasts | Players interested in African mythology and representation | Authentic lore, beautiful designs, respectful storytelling |
| Casual fighting fans | Players who enjoy stylish 3D fighters | Accessible controls, tutorial, arcade mode, spectacle |
| Content creators/streamers | Streamers, YouTubers | Spectacle, readable matches, replay/share features |

**Age rating target:** Teen (ESRB T / PEGI 12/16 depending on violence depiction) — stylized mythic combat, no gore.

---

## 5. Game Pillars

1. **Divine Weight:** Every attack feels consequential. Hits have impact (hitstop, camera shake, VFX, audio). Gods feel powerful, not floaty.
2. **Readable Depth:** Easy to perform basics; hard to master spacing, cancels, meter, and matchups.
3. **Myth Made Playable:** A deity's mythology drives their kit, animations, voice lines, stage, and win poses.
4. **Fair Online:** Rollback netcode and deterministic simulation make online matches trustworthy.
5. **Cultural Respect:** Authenticity and consultation are production requirements, not marketing afterthoughts.

---

## 6. Gameplay Overview

### 6.1 Core Loop
Select God → Enter Match (local/online/training) → Fight 1v1 rounds (best of 3, 99s default) → Win by KO/timeout/life lead → Earn XP/currency/codex unlocks → Progress mastery.

### 6.2 Combat System (High Level)
- **Health:** 10,000 HP (tunable per character via data).
- **Rounds:** Best-of-3 (configurable). 99-second timer.
- **Movement:** Walk, dash, backdash, jump (neutral/forward/back), crouch. No sidestep (2.5D).
- **Attacks:** Light / Medium / Heavy / Special (S) / Throw. 6-button-style simplified to 4 attack buttons + directions for accessibility.
- **Blocking:** Hold back (stand), hold down-back (crouch). Air block disabled by default (character-specific exceptions possible via design).
- **Meter (Ase/Chi Meter):** 3 bars. Gained by dealing/taking damage, whiffing specials (small), advancing. Spent on EX specials, Super Arts, Divine Burst.
- **Combo system:** Hit-confirm chains, cancel windows (normal→special→super), launchers/juggles with scaling, gravity scaling, combo limit rules.
- **Throws:** 5F startup, tech window 10F, throw break with throw input.
- **Unique mechanic:** **Covenant Clash** — when two heavy strikes collide in a defined window, a cinematic clash occurs; winner gains meter and frame advantage (ties to justice/oath theme).

### 6.3 Frame-Data Baseline (Target)

| Action | Startup | Active | Recovery | On Block | Notes |
|---|---:|---:|---:|---:|---|
| Light | 4-6F | 2-3F | 6-9F | -1 to +2 | Fast confirm |
| Medium | 8-12F | 3-4F | 12-16F | -4 to -1 | Mid poke |
| Heavy | 14-22F | 4-6F | 18-28F | -10 to -6 | High damage, clash-eligible |
| Throw | 5F | 2F | 20F | N/A | Techable |
| Jump | 3F pre-jump | — | — | — | Universal |
| Dash | — | 16F total | — | — | Character-tunable |

*All values are targets for tuning; actual per-character data lives in data tables.*

### 6.4 Game Modes

| Mode | Launch | Description |
|---|---:|---|
| Tutorial | Yes | Controls, movement, blocking, cancels, meter, character-specific trials |
| Training | Yes | Dummy recording, hitbox display, frame data overlay, save states, input display |
| Arcade | Yes | 8-fight ladder with character-specific intro/rival/ending (illustrated) |
| Versus (Local) | Yes | 1v1 couch versus, controller remap |
| Online Casual | Yes | Quick match, rollback netcode, rematch |
| Online Ranked | Yes | ELO/MMR tiers, seasonal reset, match replay save |
| Codex | Yes | Lore entries, deity bios, pronunciation, art unlocks |
| Story-lite | Yes | Per-character 5-chapter illustrated narrative arc |
| Tournament/Lobby | Phase 1.5 | Private lobbies, spectator |
| Practice Missions | Phase 1.5 | Combo trials per character |

---

## 7. Character Roster (Launch)

### 7.1 Roster Strategy
- 6 launch characters (3 Igbo, 3 Yoruba), balanced across archetypes.
- Each character has: 1 unique mechanic, 8-12 normals, 4 specials, 2 EX specials, 1 Super, 1 Ultimate (3-bar), 1 throw, 1 cinematic clash animation, 1 stage association.
- Post-launch DLC: Ekwensu (Igbo, trickster), Oshun (Yoruba, charm/flow zoner), Yemoja (Yoruba, water/ranged control), and additional gods.

### 7.2 Character Summary

| # | Character | Tradition | Archetype | Difficulty | Fantasy |
|---:|---|---|---|---|---|
| 1 | Amadioha | Igbo | Power / Counter-Striker | Medium | Divine judge who punishes reckless offense with thunder |
| 2 | Ikenga | Igbo | Technical / Footsies | Hard | Ambitious warrior who builds momentum through earned success |
| 3 | Ala | Igbo | Grappler / Terrain Control | Medium | Earth mother who commands ground, roots, and moral law |
| 4 | Shango | Igbo-Yoruba (Yoruba) | Rushdown / Pressure | Medium | Thunder king whose axe and fire overwhelm |
| 5 | Ogun | Yoruba | Mid-range / Weapon | Medium-Hard | Iron master who forges weapons mid-fight and controls space |
| 6 | Oya | Yoruba | Mobility / Mixup | Hard | Storm queen who transforms movement into offense |

> Note: Roster is designed for mirror cultural parity and gameplay archetype coverage. Final roster subject to cultural consultation.

### 7.3 Detailed Character Designs

#### 1) Amadioha — "The Thunder's Verdict" (Igbo)
- **Identity:** God of thunder, lightning, and divine justice; arbiter of oaths.
- **Archetype:** Power / Counter-Striker. Wins by making opponents afraid to press buttons.
- **Visual design:**
  - **Silhouette:** Broad-shouldered, towering (7'2" in-game scale), asymmetrical storm-cloak over one shoulder.
  - **Face/Head:** Stern, mature face; glowing white eyes when charged; close-cropped hair with white chalk (nzu) markings on forehead and arms.
  - **Body:** Muscular but regal; dark bronze skin with faint lightning-vein luminescence under skin during charge states.
  - **Costume:** Layered red-and-white warrior robe (ichafu-inspired wrap) with thunder-knot belt; bronze bracers engraved with ram-horn motifs; bare feet grounded like a judge.
  - **Sacred symbols:** White ram iconography on belt buckle and shoulder guard; thunderstone (edi) pendant; lightning-shaped staff/scepter that can transform into a bolt.
  - **VFX palette:** White-blue lightning, crimson justice flash, ozone smoke.
  - **Audio:** Deep baritone; thunder-rumble sub-layer on heavy attacks; Igbo-language callouts for supers.
- **Personality:** Calm, authoritative, incorruptible. Speaks in measured verdicts. Not cruel — righteous.
- **Signature moves:**
  - *Oath Breaker* (Special): Command counter; if struck during window, teleports behind and strikes with lightning gavel. Punishes reckless offense.
  - *Thunder Ram* (Special): Shoulder charge wreathed in ram-spirit energy; armor on startup frames at EX.
  - *Edi Fall* (Special): Calls a thunderstone from sky at set arc; controls space.
  - *Sky Verdict* (Super): Full-screen lightning pillar after brief cinematic gavel slam.
  - *Ani's Witness* (Ultimate): Grabs opponent, judges "oath" (cinematic), triple thunder strike; deals bonus damage if opponent landed a counter-hit recently (justice mechanic).
- **Unique mechanic — Verdict Gauge:** Blocking/parrying "dishonorable" moves (throws, back-hits in lore-flavor) builds Verdict. At full, next counter deals bonus hitstun and meter gain.
- **Stage:** *The Sacred Oath Ground* — red-earth courtyard under storm sky, kola-nut shrine, lightning-struck iroko tree.

#### 2) Ikenga — "The Right Hand of Victory" (Igbo)
- **Identity:** Spirit of personal power, achievement, war, and the right hand.
- **Archetype:** Technical / Footsies. Rewards precision and momentum.
- **Visual design:**
  - **Silhouette:** Athletic warrior with horned headdress/helm; one oversized right gauntlet/arm motif; sword in right hand, shield in left.
  - **Face/Head:** Youthful but intense; ritual chalk lines; horned crest shaped like traditional Ikenga carvings (stylized, respectful).
  - **Body:** Lean, defined fighter build; kinetic, forward-leaning stance.
  - **Costume:** Warrior wrapper (red/black/earth tones), leather chest harness, carved-wood-and-bronze pauldrons; right arm adorned with achievement bands (added visually as Momentum rises).
  - **Weapons:** *Mma Ikenga* (double-edged ritual sword) and *Ngiti* (round carved shield) with horn motif.
  - **VFX palette:** Gold-amber energy, dust bursts, ancestral echo silhouettes on big hits.
  - **Audio:** Sharp blade clangs, war chants, breathy exertion; confident voice.
- **Personality:** Driven, competitive, honorable. Believes victory is earned.
- **Signature moves:**
  - *Horn Breaker* (Special): Forward thrust with sword; long reach, strong whiff-punish tool.
  - *Shield of the Right Hand* (Special): Parry stance; successful parry grants Momentum stack.
  - *Achievement Rush* (Special): Cancelable advancing slashes (L/M/H variants).
  - *Ikenga's Ascent* (Super): Rising multi-hit sword dance.
  - *Unbroken Will* (Ultimate): Cinematic duel sequence; damage scales with current Momentum stacks.
- **Unique mechanic — Momentum (Ikenga Stacks):** Landing clean hits/parries builds stacks (max 5). Each stack slightly improves frame advantage and damage on specials. Taking a clean hit loses 1 stack. Represents earned achievement.
- **Stage:** *The Village Arena of Titles* — marketplace-turned-arena, carved Ikenga shrine in background, drummers.

#### 3) Ala — "The Earth That Judges" (Igbo)
- **Identity:** Earth goddess, morality, fertility, guardian of omenala (custom/law), queen of the underworld.
- **Archetype:** Grappler / Terrain Control. Controls space and punishes with command grabs.
- **Visual design:**
  - **Silhouette:** Regal, grounded stance; wide ceremonial skirt that blends into earth effects; tall crown.
  - **Face/Head:** Serene but terrifying when angered; white/orange chalk patterns; crown shaped like earth mound/crescent with python motif.
  - **Body:** Full-figured, powerful maternal form; rooted animations.
  - **Costume:** Earth-toned (terracotta, deep green, ivory) layered cloth; beaded necklaces and anklets; python-coil armlets; bare hands with clay markings.
  - **VFX palette:** Red earth, green life energy, glowing ancestral spirits, cracked ground.
  - **Audio:** Low drums, earth rumbles, python hiss accents; calm voice that turns thunderous on supers.
- **Personality:** Nurturing but absolute. Protective of order; merciless to taboo-breakers.
- **Signature moves:**
  - *Earth's Embrace* (Special): Command grab; pulls opponent into ground and erupts them upward.
  - *Omenala Pillar* (Special): Summons earth pillar; controls neutral, can anti-air.
  - *Root Bind* (Special): Ground-root snare at range; slow startup, huge reward on hit.
  - *Python Coil* (EX): Close-range multi-hit grab with armor.
  - *Nso Ani* (Super): Ground collapses into ancestral realm hands that drag opponent.
  - *Womb of the Earth* (Ultimate): Cinematic — the earth opens, ancestor spirits judge, massive eruption.
- **Unique mechanic — Sacred Ground:** Certain attacks "claim" ground zones briefly. While standing in claimed zone, Ala gains minor damage reduction and faster command-grab startup. Opponent actions in zone build Ala's meter (taboo against defiling earth).
- **Stage:** *The Mbari Grove* — sacred earthen shrine with Mbari-inspired art, kola nut altar, udala tree.

#### 4) Shango — "The Thunder King of Oyo" (Yoruba)
- **Identity:** Orisha of thunder, lightning, fire, virility, dance, and justice; legendary king of Oyo.
- **Archetype:** Rushdown / Pressure. Explosive offense and scary close-range mixups.
- **Visual design:**
  - **Silhouette:** Athletic-king build; dramatic flowing sash; double-headed axe held one- or two-handed.
  - **Face/Head:** Charismatic, fierce; braided hair/beard options; crown-like headpiece with red/white beads.
  - **Body:** Muscular performer-warrior; battle-dance idle animation.
  - **Costume:** Red and white royal battle attire, beaded ileke necklaces, leather war skirt, bronze arm rings; oshe motifs.
  - **Weapon:** *Oshe Shango* (double-headed axe) — can split into twin hatchets for certain moves.
  - **VFX palette:** Red lightning, fire bursts, ember trails, thunder flash.
  - **Audio:** Bata drum hits on attacks, thunder cracks; booming charismatic voice; Yoruba chants.
- **Personality:** Flamboyant, proud, magnetic, dangerous. A king who fights like a storm.
- **Signature moves:**
  - *Oshe Cleave* (Special): Overhead axe slam; causes ground fire on EX.
  - *Thunder Step* (Special): Fast advancing dash strike with lightning follow-up; main pressure tool.
  - *Firebrand Toss* (Special): Throws spinning hatchet projectile; short-range but fast.
  - *King's Dance* (Special): Stance/dance feint that can cancel into strike, grab, or backdash.
  - *Oba Koso* (Super): Lightning-charged axe combo ending in thunder explosion.
  - *Wrath of Oyo* (Ultimate): Cinematic — sky darkens, Shango leaps up, descends as lightning-axe meteor.
- **Unique mechanic — Heat of Thunder:** Consecutive offensive actions build Heat. At high Heat, fire properties are added to normals (extra chip/pressure) but Shango takes slightly more damage (reckless pride). Heat decays when passive.
- **Stage:** *Oyo Palace Courtyard* — royal pillars, thunder clouds, bronze drums, red banners.

#### 5) Ogun — "The Blade That Opens the Road" (Yoruba)
- **Identity:** Orisha of iron, war, blacksmithing, labor, craft, and roads.
- **Archetype:** Mid-range / Weapon. Controls space with heavy iron normals and forge buffs.
- **Visual design:**
  - **Silhouette:** Broad, armored-smith silhouette; machete/cleaver in one hand, forged chain or secondary blade in other.
  - **Face/Head:** Hardened veteran; scarred; iron jaw-guard/helm option; green headwrap.
  - **Body:** Powerful, work-scarred physique; asymmetrical armor (one side heavily plated).
  - **Costume:** Green and black warrior-smith garb, palm-fiber accents, iron pauldrons, forge apron elements fused with battle armor; iron anklets.
  - **Weapons:** *Ada Ogun* (machete) + transformable iron implements (chain-blade, spike, hammer mode on certain moves).
  - **VFX palette:** Sparks, molten orange, dark iron, green Ogun energy.
  - **Audio:** Metal clangs, forge bellows, chain rattle; gruff voice.
- **Personality:** Direct, relentless, industrious. Speaks little; lets iron speak.
- **Signature moves:**
  - *Road Cleaver* (Special): Long-range machete sweep; excellent mid-range control.
  - *Iron Quench* (Special): Slams weapon into ground to "forge" a buff — next heavy gains armor.
  - *Chain Snare* (Special): Mid-range chain pull; brings opponent into blade range.
  - *Forge Burst* (Special): Molten spark explosion point-blank; anti-pressure tool.
  - *Path of Iron* (Super): Advancing multi-weapon combo (machete → hammer → spike).
  - *The Road Opener* (Ultimate): Cinematic — Ogun forges a colossal blade and cleaves through the battlefield.
- **Unique mechanic — Forge Temper:** Ogun can spend a small meter to "temper" one of three weapon aspects (Edge/Guard/Weight) for 10 seconds: Edge = more damage, Guard = more armor frames, Weight = more hitstun/break. Only one active.
- **Stage:** *The Iron Road Forge* — roadside shrine, anvils, glowing furnace, palm trees at dusk.

#### 6) Oya — "The Tempest at the Gate" (Yoruba)
- **Identity:** Orisha of winds, storms, lightning, transformation, and guardian of the cemetery gates.
- **Archetype:** Mobility / Mixup. Overwhelms with movement, air options, and stance changes.
- **Visual design:**
  - **Silhouette:** Tall, agile, flowing fabric and swirling wind effects; twin fans/blades or buffalo-horned staff.
  - **Face/Head:** Intense eyes, warrior queen presence; headwrap flowing into storm-torn ribbons; copper/bronze jewelry.
  - **Body:** Athletic, dancer-warrior build; constantly in motion.
  - **Costume:** Deep burgundy, purple, and copper layers; storm-cloak; beaded waist chain; leather greaves; buffalo-horn motif.
  - **Weapon:** *Iru Oya* (twin storm fans that double as bladed weapons) and wind-channeling dance.
  - **VFX palette:** Violet wind, magenta lightning, leaf/debris particles, tornado spirals.
  - **Audio:** Howling wind, sharp whooshes, thunder snaps; commanding voice.
- **Personality:** Fierce, unpredictable, transformative. Respects courage, despises stagnation.
- **Signature moves:**
  - *Tornado Step* (Special): Air dash / ground dash cancel with cross-up potential.
  - *Storm Fan* (Special): Projectile-like wind slice; controls approach.
  - *Buffalo Charge* (Special): Low-profile rushing attack with horn imagery.
  - *Gate of Change* (Special): Stance switch that alters next special's properties (air/ground/feint).
  - *Cemetery Gate* (Super): Vortex pulls opponent in, multi-hit wind slashes.
  - *Oya's Rebirth* (Ultimate): Cinematic — transforms into storm form, rends battlefield, deposits opponent on other side.
- **Unique mechanic — Storm Stance:** Oya can shift between *Calm* (better defense/whiff recovery) and *Tempest* (better speed/mixup, lower defense). Stance changes are fast but punishable if spammed.
- **Stage:** *The Marketplace Gate* — crossroads marketplace at storm's edge, cemetery gate in distance, swirling leaves.

---

## 8. Art & Audio Direction

### 8.1 Visual Direction
- **Style:** "Mythic realism" — realistic materials and anatomy, stylized divine VFX and color accents.
- **Character fidelity:** Hero-quality models (target 80k-120k tris gameplay LOD0, 40-60k LOD1), 4K PBR textures, facial blendshapes for cinematics.
- **Animation:** 60 FPS animation budget for gameplay; keyframe + mocap hybrid; strong silhouettes and readable poses.
- **VFX:** Niagara-based; gameplay-critical VFX must not obscure hitboxes/readability.
- **Camera:** Side-view fight camera with dynamic zoom/pan; cinematic super camera cuts (skippable in competitive settings).

### 8.2 Audio Direction
- **Music:** Fusion of traditional West African instruments (talking drum, bata, ogene, udu, shekere) with modern orchestral/electronic hybrid.
- **Voice:** Authentic accents; Igbo/Yoruba callouts for key moves with subtitles; English available for menu/narrative.
- **SFX:** Heavy, layered impacts; elemental signatures per character.

### 8.3 Cultural Authenticity Pipeline
- Cultural consultants (Igbo and Yoruba scholars/practitioners) engaged at concept, pre-alpha, and content-lock.
- Sensitivity review for religious symbols, names, sacred representations.
- Codex entries reviewed for accuracy.

---

## 9. Technical Overview

- **Engine:** Unreal Engine 5.4+ (target latest stable at production start).
- **Language:** C++ for core simulation/netcode, Blueprints for UI/prototyping where safe.
- **Netcode:** Rollback GGPO-style; deterministic 60 Hz simulation; snapshot via state serialization.
- **Platforms:** PC (Windows) Steam launch; PS5/Xbox Series X|S Phase 2.
- **Online services:** Dedicated backend for accounts, matchmaking, leaderboards, telemetry (e.g., PlayFab/Nakama/custom).
- **Source control:** Git + LFS/Perforce for large binaries (decision in tech setup).

---

## 10. Monetization & Business Model

- **Premium base game:** $39.99 USD (target).
- **DLC characters:** $6.99 each / season pass.
- **Cosmetics:** Skins, stage variants, announcer packs — cosmetic only, no gameplay advantage.
- **No loot boxes.** No pay-to-win.
- **Free balance patches** for all players.

---

## 11. Success Metrics (KPIs)

| Metric | Target (6 months post-launch) |
|---|---|
| Steam review score | "Mostly Positive" (75%+) |
| Average session length | 45+ minutes |
| Day-7 retention | 20%+ |
| Ranked match completion rate | 95%+ |
| Online rollback stability | < 2% desync/match-failure rate |
| Median matchmaking time (populated regions) | < 90 seconds |
| Crash-free sessions | 99.5%+ |

---

## 12. Risks & Mitigations

| Risk | Impact | Likelihood | Mitigation |
|---|---|---:|---|
| Cultural misrepresentation | High (reputational, ethical) | Medium | Early/ongoing cultural consultants, review gates, community advisors |
| Rollback desyncs in UE5 | High | Medium | Deterministic sim discipline, state checksums, automated desync tests, isolate visual/non-sim |
| Scope creep (roster/art) | High | High | 6-character launch cap, shared rig template, modular VFX pipeline |
| Performance (3D VFX at 60 FPS) | Medium | Medium | Performance budgets, LODs, VFX caps, fixed sim/render separation |
| Online population fragmentation | Medium | Medium | Cross-region fallback, bots in casual, strong Discord/community plan |
| Frame-data balance issues | Medium | High | Data-driven moves, telemetry, playtests, regular patches |

---

## 13. Milestones (High Level)

| Phase | Duration | Exit Criteria |
|---|---:|---|
| Pre-Production | 3 months | Vertical slice prototype, 2 fighters playable, rollback proof-of-concept, art bible, cultural consultation plan |
| Production Alpha | 6 months | 6 fighters graybox-complete, core systems, online prototype, training mode |
| Beta | 4 months | Content complete, balance pass, closed beta, netcode hardening |
| Gold/Launch | 2 months | Certification, launch build, day-1 patch plan |
| Post-Launch | Ongoing | Balance patches, DLC, tournaments, season 2 |

**Estimated total to launch:** ~15 months (team-size dependent).

---

## 14. Open Questions

1. Final engine version and source-control (Git LFS vs Perforce) decision.
2. Confirm voice-cast approach (local Nigerian talent vs diaspora + local).
3. Confirm whether to include Ekwensu at launch given sensitive representation history (requires consultation).
4. Decide on GGPO middleware license/integration vs custom rollback implementation.
5. Confirm platform certification budget for Phase 2 consoles.
6. Legal review of deity representation and trademark for title.

---

## 15. Appendices

### A. Glossary
- **Ase/Àṣẹ:** Yoruba concept of divine enabling power/authority to make things happen (used as meter name flavor).
- **Chi:** Igbo concept of personal spiritual force/destiny (alternate meter flavor in UI localization).
- **Omenala:** Igbo customs/laws of the land.
- **Oshe:** Shango's double-headed axe.
- **GGPO:** Rollback networking model popularized by Tony Cannon.

### B. References (Research Sources)
- Igbo deity attributes: Amadioha (thunder/justice, white ram, thunderstone), Ikenga (achievement/right hand, horned figure, sword/shield), Ala (earth/morality/fertility), Ekwensu (trickster/strategic force/bargain/chaos, not inherently evil in pre-colonial framing).
- Yoruba Orisha attributes: Shango (thunder/fire/axe/king of Oyo), Ogun (iron/war/smithing), Oya (wind/storms/transformation/cemetery gate), Oshun/Yemoja (DLC candidates).
- Fighting-game systems: fixed 60 Hz deterministic sim, FSM, frame data (startup/active/recovery), hitbox/hurtbox separation, input buffer, cancel windows, combo scaling.
- Rollback netcode: GGPO-style prediction, rollback, deterministic resimulation, state serialization/snapshots, peer-to-peer transport, desync detection.
- UE5 rollback reference: Rollback Core plugin pattern (SaveGame state snapshot, fixed tick, input provider interface).
