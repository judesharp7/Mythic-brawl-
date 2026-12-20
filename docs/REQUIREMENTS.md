# Software & Product Requirements Specification (SRS)
## Mythic Brawl: Gods of the Anvil and Thunder

> **Historical planning document:** describes the original six-character PC/console scope. The shipped native Android v1.1.0 scope is documented in [`README.md`](../README.md) and [`UPGRADE_NOTES.md`](./UPGRADE_NOTES.md).

**Version:** 1.0  
**Date:** 2026-12-15  
**Related:** [PRD.md](./PRD.md)

---

## 1. Purpose

This document defines functional, non-functional, technical, content, and operational requirements for **Mythic Brawl**. It is intended for engineering, design, art, QA, DevOps, and production.

---

## 2. Scope

### 2.1 In Scope (Launch)
- 1v1 3D fighting game with 2.5D gameplay plane.
- 6 playable characters (Amadioha, Ikenga, Ala, Shango, Ogun, Oya).
- 6 stages (1 per character) + 1 training stage.
- Offline modes: Tutorial, Training, Arcade, Versus, Story-lite.
- Online modes: Casual match, Ranked match, player profile.
- Rollback-based networked matches.
- PC (Windows) Steam release.
- Localization: English (full), Brazilian Portuguese (UI/subtitles), French (UI/subtitles), Spanish (UI/subtitles). Igbo/Yoruba voice callouts preserved with subtitles.

### 2.2 Out of Scope (Launch)
- Cross-play.
- Team/tag battles.
- 4+ player modes.
- User-generated content/mod support.
- In-game tournament bracket system (basic private lobbies post-launch).

---

## 3. Definitions

| Term | Definition |
|---|---|
| Sim | Deterministic gameplay simulation running at fixed 60 ticks/sec |
| Render frame | Visual frame rate (target 60 FPS, uncoupled from sim) |
| Startup/Active/Recovery | Frame phases of an attack |
| Hitstun/Blockstun | Frames where character cannot act after being hit/blocking |
| Hitstop | Brief freeze on hit for impact feel (sim-aware) |
| Rollback | Rewinding sim state to a past frame and resimulating with corrected inputs |
| Desync | Divergence of sim state between peers |
| EX move | Enhanced special consuming meter |
| Super/Ultimate | High-cost cinematic/powerful move consuming meter |

---

## 4. Functional Requirements

### 4.1 Core Combat

| ID | Requirement | Priority |
|---|---|---|
| FR-COM-001 | The game shall run gameplay simulation at a fixed 60 Hz tick independent of render FPS. | P0 |
| FR-COM-002 | The system shall support 2 players controlling 1 character each in a 2.5D plane. | P0 |
| FR-COM-003 | Each character shall have states: idle, walk_fwd, walk_back, crouch, jump_pre, jump_air, land, dash, backdash, light_atk, med_atk, heavy_atk, special_*, block_stand, block_crouch, hitstun_stand, hitstun_crouch, hitstun_air, knockdown, wakeup, throw, throw_tech, KO, win, intro. | P0 |
| FR-COM-004 | State transitions shall be governed by an FSM with explicit legal transitions and cancel windows. | P0 |
| FR-COM-005 | Each attack shall define startup, active, recovery, damage, chip damage, hitstun, blockstun, hitstop, pushback, meter gain, cancel options, and hitbox data in data tables. | P0 |
| FR-COM-006 | The system shall support hitbox/hurtbox collision detection in the sim layer using deterministic boxes/capsules. | P0 |
| FR-COM-007 | The system shall resolve hit/block/throw/throw-tech outcomes per frame according to priority rules. | P0 |
| FR-COM-008 | The system shall support combo hit-count, combo damage scaling, and gravity scaling for juggles. | P0 |
| FR-COM-009 | The system shall support input buffering (configurable, default 8 frames) for specials/supers/cancels. | P0 |
| FR-COM-010 | The system shall support directional inputs: 214/236/623/421/22 (numpad notation) plus button presses. | P0 |
| FR-COM-011 | The system shall implement a 3-bar meter (max 300 units, 100 per bar) with gain/spend rules. | P0 |
| FR-COM-012 | The system shall support EX specials (cost 50 units) and Supers (cost 100) and Ultimate (cost 300). | P0 |
| FR-COM-013 | The system shall support round timer (default 99s), KO, timeout, and double-KO resolution. | P0 |
| FR-COM-014 | The system shall support best-of-3 rounds with round reset. | P0 |
| FR-COM-015 | The system shall support pause in offline modes and pause-request flow in online friend matches (not ranked). | P0 |
| FR-COM-016 | Each character shall implement 1 unique mechanic as defined in PRD character specs. | P0 |
| FR-COM-017 | The system shall support "Covenant Clash" when two heavy attacks collide within clash window (3 frames). | P1 |
| FR-COM-018 | Hitstop shall freeze gameplay sim for both characters for configured frames while preserving input buffer. | P0 |
| FR-COM-019 | The system shall prevent negative health display and trigger KO on health <= 0 at hit resolution. | P0 |
| FR-COM-020 | The system shall be deterministic: same initial state + same input sequence => identical sim state hash. | P0 |

### 4.2 Input System

| ID | Requirement | Priority |
|---|---|---|
| FR-INP-001 | The system shall support keyboard, Xbox-compatible gamepad, PlayStation-compatible gamepad, and arcade stick (XInput/DirectInput/Steam Input). | P0 |
| FR-INP-002 | The system shall provide remappable controls per player profile. | P0 |
| FR-INP-003 | The system shall poll inputs once per sim tick and store them in a frame-indexed input ring buffer. | P0 |
| FR-INP-004 | The system shall support "negative edge" disabled by default; configurable in settings. | P2 |
| FR-INP-005 | The system shall expose an input display overlay in Training mode. | P0 |
| FR-INP-006 | The system shall support left/right side auto-correction for command inputs based on facing. | P0 |

### 4.3 Character & Content

| ID | Requirement | Priority |
|---|---|---|
| FR-CHR-001 | The game shall ship with 6 playable characters as specified in PRD. | P0 |
| FR-CHR-002 | Each character shall have a unique move list accessible from pause/training menu. | P0 |
| FR-CHR-003 | Each character shall have at least 2 color palettes at launch. | P1 |
| FR-CHR-004 | Each character shall have intro, win, KO, and taunt animations. | P1 |
| FR-CHR-005 | Each character shall have localized lore entry and pronunciation guide in Codex. | P0 |
| FR-CHR-006 | Character move data shall be data-driven (DataTable/Scriptable equivalent) to allow balance patches without code changes. | P0 |

### 4.4 Stages

| ID | Requirement | Priority |
|---|---|---|
| FR-STG-001 | The game shall ship with 6 themed stages and 1 training grid stage. | P0 |
| FR-STG-002 | Stages shall define fight boundaries, camera bounds, spawn points, and visual layers. | P0 |
| FR-STG-003 | Stage background elements shall be non-interactive and non-authoritative to sim. | P0 |
| FR-STG-004 | Stages shall support music track, ambient SFX, and lighting preset. | P1 |

### 4.5 Game Modes

| ID | Requirement | Priority |
|---|---|---|
| FR-MOD-001 | Tutorial shall teach movement, attacks, blocking, specials, meter, and one combo. | P0 |
| FR-MOD-002 | Training mode shall include hitbox display, frame data display, input display, dummy behavior (stand/crouch/jump/block/record/playback), infinite meter toggle, reset position. | P0 |
| FR-MOD-003 | Arcade mode shall provide 8 sequential matches with difficulty selection. | P0 |
| FR-MOD-004 | Versus mode shall allow local 2-player match on same machine. | P0 |
| FR-MOD-005 | Online Casual shall match players by region/MMR band and start rollback match. | P0 |
| FR-MOD-006 | Online Ranked shall track MMR/ELO, rank tier, wins/losses, and season. | P1 |
| FR-MOD-007 | Replay system shall save match input stream + initial state + version metadata for deterministic replay. | P1 |
| FR-MOD-008 | Codex shall display character lore, cultural notes, symbols, and pronunciation. | P1 |

### 4.6 Online / Netcode

| ID | Requirement | Priority |
|---|---|---|
| FR-NET-001 | The netcode shall use rollback prediction for remote inputs. | P0 |
| FR-NET-002 | The system shall save sim state snapshots per frame in a ring buffer (minimum 120 frames). | P0 |
| FR-NET-003 | The system shall support rollback and resimulation of at least 8 frames within one render frame budget. | P0 |
| FR-NET-004 | The system shall exchange inputs via UDP with redundant input packets (last N inputs per packet). | P0 |
| FR-NET-005 | The system shall implement input delay auto-tuning based on measured RTT/jitter (user-overridable). | P1 |
| FR-NET-006 | The system shall detect desync via periodic state checksum comparison. | P0 |
| FR-NET-007 | On desync detection, the system shall log diagnostic data, end match gracefully, and mark match as invalid. | P0 |
| FR-NET-008 | The system shall support GGPO-style disconnect handling with timeout (default 5 seconds). | P0 |
| FR-NET-009 | Matchmaking shall use a backend service for queueing, region selection, and session creation. | P0 |
| FR-NET-010 | The system shall support NAT traversal/STUN where possible; fallback relay if required (Phase 1.5). | P1 |
| FR-NET-011 | Online matches shall use deterministic seed exchange at match start (RNG seed, stage, characters, skins). | P0 |
| FR-NET-012 | The system shall display ping/rollback frames indicator in online matches (toggleable). | P1 |

### 4.7 UI/UX

| ID | Requirement | Priority |
|---|---|---|
| FR-UI-001 | The game shall provide main menu: Play, Training, Codex, Profile, Settings, Quit. | P0 |
| FR-UI-002 | The game shall provide character select with portrait, archetype, difficulty, and stage preview. | P0 |
| FR-UI-003 | In-match HUD shall show health bars, meter, round icons, timer, combo counter, and player names. | P0 |
| FR-UI-004 | Settings shall include audio, video, controls, accessibility, and online options. | P0 |
| FR-UI-005 | The game shall support pause menu with move list, controls, and restart/quit. | P0 |
| FR-UI-006 | The UI shall be navigable by keyboard and gamepad. | P0 |

### 4.8 Meta/Progression

| ID | Requirement | Priority |
|---|---|---|
| FR-META-001 | The system shall track player profile: level, XP, wins/losses, character usage. | P1 |
| FR-META-002 | The system shall unlock codex entries and cosmetic palettes via gameplay milestones. | P2 |
| FR-META-003 | The system shall save settings and profile locally and sync to backend when online. | P1 |

---

## 5. Non-Functional Requirements

### 5.1 Performance

| ID | Requirement | Target |
|---|---|---|
| NFR-PERF-001 | Gameplay simulation tick rate | 60 Hz fixed (16.666 ms budget per sim tick) |
| NFR-PERF-002 | Render frame rate (PC target hardware) | 60 FPS minimum on recommended spec; 60 FPS cap option |
| NFR-PERF-003 | Input-to-action latency (local) | <= 4 frames (66.7 ms) perceived; target 2-3 frames pipeline |
| NFR-PERF-004 | Rollback resim budget | 8 rollback frames resimulated within 5 ms on target hardware |
| NFR-PERF-005 | Match load time (SSD, PC) | < 10 seconds character select to fight start |
| NFR-PERF-006 | Memory budget (PC) | < 8 GB VRAM recommended; < 16 GB RAM |
| NFR-PERF-007 | Network bandwidth per match | < 64 kbps average per client |

### 5.2 Reliability & Stability

| ID | Requirement | Target |
|---|---|---|
| NFR-REL-001 | Crash-free sessions | >= 99.5% |
| NFR-REL-002 | Deterministic sim desync rate | < 0.5% of online matches in telemetry |
| NFR-REL-003 | Replay determinism | 100% for same build + same inputs + same seed |
| NFR-REL-004 | Autosave on settings change | Within 2 seconds |

### 5.3 Security

| ID | Requirement | Priority |
|---|---|---|
| NFR-SEC-001 | Ranked match results shall be server-validated. | P0 |
| NFR-SEC-002 | Client-server API communication shall use TLS 1.2+. | P0 |
| NFR-SEC-003 | Player credentials shall be handled via platform/identity provider (Steam/EOS); no plaintext passwords stored by game. | P0 |
| NFR-SEC-004 | Basic anti-tamper checks for ranked client version/hash. | P1 |
| NFR-SEC-005 | Rate limiting on matchmaking and profile endpoints. | P1 |

### 5.4 Scalability

| ID | Requirement | Target |
|---|---|---|
| NFR-SCL-001 | Backend shall support 10,000 concurrent matchmaking users at launch scale. | P1 |
| NFR-SCL-002 | Matchmaking service shall be horizontally scalable. | P1 |
| NFR-SCL-003 | Telemetry ingestion shall handle 1M events/day. | P2 |

### 5.5 Usability & Accessibility

| ID | Requirement | Priority |
|---|---|---|
| NFR-ACC-001 | Remappable controls for all actions. | P0 |
| NFR-ACC-002 | Subtitle support for all dialogue/callouts. | P0 |
| NFR-ACC-003 | Colorblind-friendly HUD options (health bar/meter palettes). | P1 |
| NFR-ACC-004 | Adjustable camera shake, flash intensity, and hitstop visuals. | P1 |
| NFR-ACC-005 | Scalable UI text size (100/125/150%). | P2 |
| NFR-ACC-006 | Menu narration hooks (Phase 1.5). | P2 |

### 5.6 Maintainability

| ID | Requirement | Priority |
|---|---|---|
| NFR-MNT-001 | Move data shall be editable in data tables without C++ recompilation. | P0 |
| NFR-MNT-002 | Characters shall use shared base framework (FSM, hitbox component, input component). | P0 |
| NFR-MNT-003 | Build pipeline shall produce versioned artifacts with commit hash. | P0 |
| NFR-MNT-004 | Automated tests shall cover sim determinism and core combat rules. | P0 |

---

## 6. System Architecture Requirements

### 6.1 High-Level Architecture

```
┌─────────────────────────────────────────────────────────────────────┐
│                          GAME CLIENT (UE5)                          │
│  ┌─────────────┐  ┌─────────────┐  ┌────────────┐  ┌────────────┐  │
│  │ Input System│→ │ Command     │→ │ Sim Layer  │→ │ Render     │  │
│  │ (raw poll)  │  │ Parser/Buf  │  │ (60Hz FSM) │  │ (VFX/Anim) │  │
│  └─────────────┘  └─────────────┘  └─────┬──────┘  └────────────┘  │
│                                          │                          │
│  ┌─────────────┐  ┌─────────────┐  ┌─────▼──────┐  ┌────────────┐  │
│  │ UI/HUD      │  │ Audio       │  │ Rollback   │  │ Snapshot   │  │
│  │             │  │             │  │ Manager    │  │ Ring Buffer│  │
│  └─────────────┘  └─────────────┘  └─────┬──────┘  └────────────┘  │
│                                          │                          │
│                                    ┌─────▼──────┐                   │
│                                    │ Net Transport│ (UDP)            │
│                                    └─────┬──────┘                   │
└──────────────────────────────────────────┼──────────────────────────┘
                                           │
                               ┌───────────▼───────────┐
                               │   Online Services      │
                               │ Matchmaking | Profiles │
                               │ Leaderboard | Telemetry│
                               │ Auth (Steam/EOS)       │
                               └───────────────────────┘
```

### 6.2 Module Requirements

| Module | Responsibility | Key Rules |
|---|---|---|
| Input System | Poll device, map to actions, timestamp by frame | No logic in render tick; fixed-tick only |
| Command Parser | Translate directional sequences + buttons into move intents | Buffer window configurable; facing-aware |
| Simulation | Authoritative gameplay state: positions, FSM, hitboxes, HP, meter | Pure deterministic; no floats from non-deterministic sources; fixed-point or controlled float policy |
| Snapshot/State | Serialize/restore full gameplay-relevant state | Must exclude cosmetic-only state |
| Rollback Manager | Predict remote inputs, detect mismatch, rollback, resim | Max rollback window 8-10 frames |
| Net Transport | UDP packets, input redundancy, ping/pong, ack | Packet loss tolerant |
| Render/Presentation | Animations, VFX, camera, UI feedback | Reads sim state; never writes sim state |
| Online Backend | Auth, matchmaking, ranked, telemetry | Server authoritative for ranked records |

### 6.3 Determinism Rules (Mandatory)

1. No gameplay logic in `Tick()` without fixed-step accumulation.
2. No use of wall-clock time, random without seeded RNG, or non-deterministic physics in sim.
3. All gameplay state uses consistent numeric representation (project standard: fixed-point for positions/velocities OR tightly controlled deterministic float with documented compiler/platform constraints; decision at prototype).
4. Physics queries for combat use deterministic custom hitbox checks, not UE physics sim.
5. Animation events that affect gameplay must be driven by sim frame data, not animation montage timing alone.
6. Object iteration order must be deterministic (stable IDs).
7. Every sim-affecting system must be included in snapshot/restore.

### 6.4 Data Model (Core Entities)

| Entity | Key Fields |
|---|---|
| CharacterDef | id, name, tradition, archetype, baseHP, walkSpeed, dashSpeed, jumpArc, hurtboxes, moveListRef, uniqueMechanicRef |
| MoveDef | id, name, input, startupF, activeF, recoveryF, damage, chip, hitstun, blockstun, hitstop, blockType, cancelInto[], hitboxes[], meterGain, meterCost, properties |
| HitboxDef | frameStart, frameEnd, offsetX/Y, width, height, type (hit/hurt/throw/proximity) |
| MatchState | frame, round, timer, rngSeed, players[2], projectiles[], stageId, checksum |
| PlayerState | charId, posX/posY, velX/velY, facing, stateId, stateFrame, hp, meter, comboCount, momentum/heat/etc, buffs |
| InputFrame | frame, dir, buttons, checksum |
| ReplayFile | version, date, seed, p1Char, p2Char, stage, inputs[], result |

---

## 7. Content Requirements

### 7.1 Character Content Per Fighter
- 1 gameplay rig + 1 high-fidelity model (LOD0-2).
- 60+ gameplay animations (locomotion, normals, specials, hit reacts, block, KO, intro, win).
- 1 signature VFX set (10-20 effects).
- 1 voice set (efforts, callouts, intro/win lines; ~60-100 lines).
- 1 move list data asset.
- 1 codex entry (500-800 words) with pronunciation and cultural notes.

### 7.2 Stage Content Per Stage
- 1 environment art set with 3 depth layers.
- 1 lighting setup.
- 1 music track (loopable, 2-3 min).
- Ambient audio layer.

### 7.3 Audio Requirements
- Master mix with dynamic ducking for supers/ultimates.
- Music: 7 tracks minimum (6 stages + menu).
- SFX: shared combat library + per-character signature layer.

---

## 8. External Interfaces

| Interface | Purpose | Protocol/Notes |
|---|---|---|
| Steamworks SDK | Auth, achievements, invites, cloud saves | Steam API |
| EOS (optional) | Cross-platform auth/friends future-proofing | EOS SDK |
| Matchmaking API | Queue, match create, region | HTTPS/REST + WebSocket |
| Profile/Leaderboard API | Player stats, ranks | HTTPS/REST |
| Telemetry endpoint | Gameplay/network events | HTTPS batched JSON |
| UDP game transport | Real-time input exchange | Custom UDP protocol |

---

## 9. Constraints

- Must run at stable 60 Hz sim on target PC spec.
- No gameplay-impacting non-deterministic systems.
- Cultural depictions require consultant sign-off before content lock.
- Launch scope limited to 6 characters.
- Team must maintain replay compatibility within same major patch version where feasible.

---

## 10. Acceptance Criteria (Launch Gate)

1. All P0 functional requirements pass QA test cases.
2. 60-minute soak test with no crash on recommended spec.
3. 1000 automated sim determinism runs produce identical checksums.
4. Online matches playable at 100 ms RTT with stable rollback (no unhandled desync in 200-match test).
5. All 6 characters complete move lists and unique mechanics implemented.
6. Training mode includes frame data/hitbox/input display.
7. Cultural consultant review sign-off recorded for all character lore and visual designs.
8. Steam build passes store/release checklist.

---

## 11. Traceability

| PRD Area | SRS Section |
|---|---|
| Combat pillars | FR-COM-*, 6.3 |
| Character roster | FR-CHR-*, 7.1 |
| Rollback netcode | FR-NET-*, NFR-PERF-004, 6.1-6.3 |
| Modes | FR-MOD-* |
| Accessibility | NFR-ACC-* |
| Cultural respect | FR-CHR-005, 7.1, 9 |
| KPIs | 10, NFR-PERF/REL |