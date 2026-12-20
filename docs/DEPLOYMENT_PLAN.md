# Deployment Plan
## Mythic Brawl: Gods of the Anvil and Thunder

> **Historical planning document:** describes the original Steam/online-services launch plan. The reproducible native Android APK path is documented in [`README.md`](../README.md) and [`UPGRADE_NOTES.md`](./UPGRADE_NOTES.md).

**Version:** 1.0  
**Date:** 2026-12-15  
**Related:** [PRD.md](./PRD.md), [REQUIREMENTS.md](./REQUIREMENTS.md)

---

## 1. Objective

Define a safe, repeatable path to build, test, release, operate, and update Mythic Brawl across environments (dev → QA → staging → production) with minimal player disruption and strong rollback/recovery capability.

---

## 2. Release Scope

### Launch (Phase 1)
- **Platform:** PC (Windows 10/11 64-bit), Steam
- **Regions:** Global (NA, EU, SA, Africa, Asia) with region-based matchmaking
- **Build type:** Premium downloadable client + online services
- **Content:** 6 characters, 7 stages, offline + online modes per PRD

### Post-Launch (Phase 2)
- PS5/Xbox Series X|S
- Cross-play evaluation
- Lobby/spectator features
- DLC characters/stages

---

## 3. Environments

| Env | Purpose | Access | Data | Build cadence |
|---|---|---|---|---|
| Dev | Daily engineering integration | Internal dev team | Synthetic/test accounts | Continuous (per merge) |
| QA | Manual + automated verification | QA + dev | Test accounts, seeded profiles | Daily/nightly |
| Staging | Release-candidate validation, load tests, Steam staging | Internal + closed beta group | Prod-like anonymized config | Per RC |
| Production | Live players | Public | Real player data | Planned releases/hotfixes |

### Environment Rules
- No direct debug builds in staging/prod.
- Staging uses same infrastructure topology as prod (smaller scale).
- Secrets managed via secret manager (e.g., AWS Secrets Manager / Vault); never in repo.
- Feature flags for risky systems (matchmaking changes, new ranked season rules).

---

## 4. Architecture (Deployment View)

### 4.1 Components

| Component | Type | Hosting | Notes |
|---|---|---|---|
| Game Client | UE5 packaged build | Steam CDN | Windows x64 installer/depot |
| Matchmaking Service | Stateless API + queue workers | Kubernetes (cloud) | Horizontal autoscale |
| Profile/Ranked Service | Stateless API | Kubernetes | Server-authoritative ranked |
| Leaderboard/Season Service | API + DB | Kubernetes + managed DB | Seasonal resets |
| Telemetry Ingest | Event gateway | Managed ingest (Kafka/Kinesis equivalent) + object storage | Batched client events |
| Auth Integration | Steam/EOS token validation | Service module | No password storage |
| Replay Storage (optional) | Object storage | S3-compatible | Metadata + input files |
| Observability | Metrics/logs/traces | Prometheus/Grafana/Loki/ELK or managed equivalent | Alerts to on-call |

### 4.2 Network Model
- **Gameplay:** Peer-to-peer UDP for match inputs (rollback netcode).
- **Services:** HTTPS/WSS to backend.
- **NAT:** STUN-based hole punch attempt; relay fallback added in Phase 1.5 if metrics justify.
- **Ports:** Documented UDP port range configurable by player; default auto-select.

### 4.3 Data Stores

| Data | Store | Backup |
|---|---|---|
| Player profiles/ranked | Managed PostgreSQL | Daily automated + PITR |
| Matchmaking ephemeral state | Redis | Reconstructable; no critical persistence |
| Telemetry/events | Object storage + warehouse | Retention policy 13 months |
| Replays (optional) | Object storage | Lifecycle policy (90 days default) |

---

## 5. CI/CD Pipeline

### 5.1 Source Control & Branching
- **Repo:** Git (code) + Perforce or Git LFS for large binary assets (recommended: Perforce for UE assets; Git for code/tools). Finalize in pre-prod.
- **Branches:**
  - `main` — always releasable
  - `develop` — integration branch
  - `feature/*` — feature work
  - `release/x.y.z` — release stabilization
  - `hotfix/x.y.z` — production fixes
- **PR rules:** code review required, CI green, no direct pushes to `main`/`release`.

### 5.2 CI Stages (per PR/merge)

| Stage | Actions | Gate |
|---|---|---|
| Build | Compile client (Win64) + dedicated service builds | Must pass |
| Lint/Static | C++ static analysis, format checks, asset validation | Must pass |
| Unit Tests | Sim/core logic tests (FSM, frame data, input parser, damage calc) | Must pass |
| Determinism Tests | Golden input replay -> checksum compare across 1000+ runs | Must pass |
| Net Sim Tests | Packet loss/latency/jitter simulation (0-200ms, 0-5% loss) | Must pass for release branch |
| Package | Cook/package UE build, version stamp | Artifact stored |
| Smoke | Boot, menu, local match, training, one online loop on staging | Must pass before RC |

### 5.3 CD Stages

| Stage | Trigger | Action |
|---|---|---|
| Dev deploy | Merge to `develop` | Deploy services to dev; publish internal client build |
| QA deploy | Nightly / manual | Deploy to QA; run automated regression |
| Staging deploy | Release branch cut | Deploy RC to staging; run soak/load tests |
| Prod deploy (services) | Manual approval | Rolling deploy, canary 5% → 25% → 100% |
| Prod deploy (client) | Manual approval | Upload Steam depot to beta branch → live branch |

### 5.4 Versioning
- Semantic versioning: `MAJOR.MINOR.PATCH` (e.g., `1.0.0`)
- Build metadata: commit SHA + build number embedded in client and backend.
- Network compatibility: client and ranked services enforce minimum compatible version.
- Replay compatibility: guaranteed within patch version; best-effort within minor.

---

## 6. Infrastructure as Code & Config

- All cloud infra defined as IaC (Terraform/Pulumi).
- Kubernetes manifests/Helm charts versioned in repo.
- Environment config separated from code (`dev/staging/prod` values).
- Secrets injected at runtime from secret manager.
- Feature flags stored in config service (e.g., LaunchDarkly/Unleash/self-hosted).

---

## 7. Deployment Procedure (Production)

### 7.1 Pre-Release Checklist (T-7 to T-1 days)
- [ ] Release candidate build passes all CI gates.
- [ ] Determinism soak: 10,000 replay comparisons, zero mismatch.
- [ ] Online soak: 200+ matches across simulated latency profiles.
- [ ] Load test: matchmaking/profile APIs at 2x expected launch peak.
- [ ] Security scan: dependency/container scan, API pen-test checklist.
- [ ] Steam store assets, depots, branch config verified.
- [ ] Crash reporting enabled (Sentry/Crashpad/UE Crash Reporter).
- [ ] Dashboards and alerts verified in staging.
- [ ] Rollback plan rehearsed.
- [ ] On-call schedule confirmed.
- [ ] Cultural/content sign-off complete.
- [ ] Final legal/ratings checks complete.

### 7.2 Release Day Runbook (Client + Services)

**T-120 min (services)**
1. Announce maintenance window (if needed) on status page/Discord/Steam.
2. Deploy backend services to prod canary (5%).
3. Run synthetic checks: auth, matchmaking queue, profile read/write, leaderboard.
4. Monitor error rates/latency for 15 min.

**T-90 min**
5. Promote services to 25%, monitor 15 min.
6. Promote to 100%.

**T-60 min (client)**
7. Upload Steam build to `default` branch (or set live time).
8. Verify install/launch on clean Steam account.
9. Verify online match end-to-end (casual + ranked).

**T-0 (launch)**
10. Publish store page/release.
11. Monitor dashboards (see Section 9).

**T+60 min**
12. Confirm no P0 incidents; post launch status.

### 7.3 Hotfix Procedure
- Branch from `main` as `hotfix/x.y.z`.
- Fix + targeted tests + determinism check.
- Deploy services canary; push client hotfix to Steam.
- If hotfix affects sim, bump version and mark replay compatibility note.
- Postmortem within 48 hours for P0/P1 incidents.

---

## 8. Rollback & Recovery

| Scenario | Action | Target RTO |
|---|---|---|
| Bad service deploy | Roll back to previous Helm/manifest version | < 15 min |
| Bad client build | Revert Steam default branch to previous build | < 30 min |
| DB migration issue | Stop writes, restore PITR/backup, redeploy compatible service | < 60 min |
| Matchmaking outage | Enable maintenance mode, queue drain, failover region | < 15 min |
| Desync spike | Feature-flag disable ranked, keep casual/training, investigate | < 10 min |
| Backend overload | Autoscale + rate limit + queue backpressure | < 10 min |

**Rules:**
- Every DB migration must have a backward-compatible rollout plan (expand/contract).
- Keep previous 2 client builds available on Steam beta branches.
- Maintain "kill switch" feature flags for ranked, matchmaking, and telemetry.

---

## 9. Observability & Operations

### 9.1 Metrics (Dashboards)

| Category | Metrics | Alert threshold |
|---|---|---|
| Client health | Crash rate, boot success, FPS p95, load time | Crash-free < 99.5% |
| Matchmaking | Queue time p50/p95, match success rate | p95 > 120s |
| Online matches | Match completion %, disconnect %, desync % | Desync > 1% / 15 min |
| Network | RTT distribution, rollback frames avg/max, packet loss | Rollback avg > 6 frames sustained |
| Services | API latency p95, error rate 5xx, CPU/mem | 5xx > 1% / 5 min |
| Auth | Login success rate | < 98% |
| Ranked | Result submission success, duplicate/conflict rate | Conflict > 0.5% |

### 9.2 Logging
- Structured JSON logs with correlation/match IDs.
- Client network diagnostics opt-in/controlled sampling.
- No PII in logs; hash user IDs.

### 9.3 Crash Reporting
- UE crash reporter + Sentry/Crashpad for symbolicated stack traces.
- Auto-upload symbols per build.

### 9.4 Alerting & On-Call
- Pager/on-call rotation for launch window (first 2 weeks 24/7 coverage).
- Severity levels:
  - **P0:** login/matchmaking/ranked down globally
  - **P1:** high desync/crash spike, region outage
  - **P2:** degraded non-critical feature
  - **P3:** cosmetic/minor issue

---

## 10. Testing & QA Plan (Deployment-Relevant)

| Test | When | Tool/Method |
|---|---|---|
| Unit/sim tests | Every PR | Automated CI (C++/UE Automation) |
| Determinism replay tests | Every PR + nightly | Headless sim runner, checksum compare |
| Network fault injection | Nightly/release | Clumsy/NetEm-like profiles: 50/100/150/200ms, 0-5% loss, jitter |
| Load test (backend) | Pre-release | k6/Locust/Gatling |
| Soak test | RC | 2-hour sessions, memory leak/crash monitoring |
| Compatibility test | RC | Min/recommended PC specs, GPU matrix |
| Steam integration test | RC | Auth, achievements, depots, cloud save |
| Closed beta | Staging | Invite-only, telemetry + feedback |

### Minimum PC Specs (Target)
- **Min:** Windows 10 64-bit, i5-8400/Ryzen 5 2600, 16 GB RAM, GTX 1060/RX 580 (6-8 GB), 30 GB SSD
- **Rec:** Windows 11 64-bit, i7-10700/Ryzen 5 5600, 16 GB RAM, RTX 3060/RX 6700 XT, 30 GB SSD

---

## 11. Security & Compliance

- TLS for all backend APIs.
- Steam/EOS token validation server-side.
- Least-privilege IAM for services.
- Signed build artifacts.
- Regular dependency and container vulnerability scans.
- GDPR/CCPA baseline: privacy policy, data deletion request flow, minimal data collection.
- Age rating submission (ESRB/PEGI) before launch.
- Backups encrypted at rest and in transit.

---

## 12. Release Calendar & Cadence

| Cadence | Content |
|---|---|
| Weekly (internal) | Dev/QA builds |
| Bi-weekly (pre-launch) | Staging RCs |
| Launch day | v1.0.0 |
| Hotfix window | As needed (first 2 weeks) |
| Balance patch | Every 2-4 weeks post-launch |
| Content update | Every 6-8 weeks (Phase 2) |

---

## 13. Responsibilities (RACI)

| Activity | Product | Engineering | Art | QA | DevOps | Community |
|---|---|---|---|---|---|---|
| Release scope | A | C | C | C | C | C |
| Client build | C | R | C | C | A | I |
| Backend deploy | C | R | I | C | A | I |
| Test sign-off | C | C | I | A | C | I |
| Rollback decision | A | C | I | C | R | I |
| Player comms | C | C | I | I | C | A |

*A=Accountable, R=Responsible, C=Consulted, I=Informed*

---

## 14. Risks & Contingencies

| Risk | Contingency |
|---|---|
| Steam launch build fails certification/check | Keep previous approved RC; hotfix branch ready |
| Matchmaking overload at launch | Autoscale, queue rate limits, region caps, temporary casual-only queue |
| Severe desync bug discovered post-launch | Disable ranked via feature flag, patch rollback/sim, invalidate affected matches |
| DDoS on backend | WAF/CDN, rate limiting, autoscale, provider DDoS protection |
| Save/profile corruption | PITR restore, profile schema validation, backup verification drills |

---

## 15. Post-Launch Checklist

- [ ] Monitor P0/P1 dashboards for 24 hours continuously.
- [ ] Review crash/desync telemetry daily (week 1).
- [ ] Publish known issues list.
- [ ] Collect player feedback (Steam, Discord, in-game telemetry).
- [ ] Triage hotfix backlog within 24 hours.
- [ ] Conduct launch retrospective within 5 business days.
- [ ] Confirm backups and restore drill completed.

---

## 16. Deliverables Produced by This Plan

- CI/CD pipeline configs
- IaC modules and environment configs
- Release runbook (this document)
- Rollback playbook
- Monitoring dashboards/alerts
- On-call rota
- Launch checklist ticket board
