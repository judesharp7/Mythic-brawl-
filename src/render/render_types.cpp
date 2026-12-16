#include "render/render_types.hpp"
#include <algorithm>

namespace mythic {

RenderSnapshot extractRenderSnapshot(const Simulation& sim) {
    const MatchState& st = sim.state();
    RenderSnapshot snap{};
    snap.frame = st.frame;
    snap.timerSeconds = (st.roundTimerFrames + kTickRateHz - 1) / kTickRateHz;
    snap.clashFlash = (st.lastClashFrame > 0 && st.frame >= st.lastClashFrame &&
                       (st.frame - st.lastClashFrame) < 12);
    snap.hitstopActive = (st.hitstopFrames > 0);
    snap.phase = st.phase;
    snap.roundWins = st.roundWins;
    snap.stage = getStageDef(st.stage);

    for (size_t i = 0; i < st.projectiles.size(); ++i) {
        const ProjectileState& projectile = st.projectiles[i];
        ProjectileRenderInfo& renderProjectile = snap.projectiles[i];
        renderProjectile.active = projectile.active;
        if (!projectile.active) continue;

        renderProjectile.bounds = Recti{
            projectile.posX, projectile.posY, projectile.halfW, projectile.halfH
        };
        const CharacterDef& owner = getCharacterDef(st.players[projectile.ownerIndex].charId);
        for (size_t c = 0; c < 3; ++c) {
            renderProjectile.color[c] = static_cast<float>(owner.accentColor[c]) / 255.0f;
        }
    }

    for (size_t i = 0; i < 2; ++i) {
        const PlayerState& p = st.players[i];
        const CharacterDef& def = sim.characterDef(i);
        FighterRenderInfo& f = snap.fighters[i];

        f.charId = p.charId;
        f.x = static_cast<float>(p.posX) / static_cast<float>(kScale);
        f.y = static_cast<float>(p.posY) / static_cast<float>(kScale);
        f.facing = static_cast<float>(p.facing);
        f.hpRatio = std::clamp(static_cast<float>(p.hp) / static_cast<float>(def.maxHealth), 0.0f, 1.0f);
        f.meterRatio = std::clamp(static_cast<float>(p.meter) / 100.0f, 0.0f, 3.0f);
        f.mechanicRatio = (p.charId == CharacterId::Ikenga)
                              ? (static_cast<float>(p.mechanicValue) / 5.0f)
                              : (static_cast<float>(p.mechanicValue) / 100.0f);
        f.state = p.state;
        f.comboCount = p.comboCount;
        f.hurtbox = p.hurtbox(def);

        MoveDef dummyMove{};
        f.hasActiveHitbox = p.activeHitbox(def, f.hitbox, dummyMove);

        for (size_t c = 0; c < 3; ++c) {
            f.primaryColor[c] = static_cast<float>(def.primaryColor[c]) / 255.0f;
            f.accentColor[c] = static_cast<float>(def.accentColor[c]) / 255.0f;
        }
    }
    return snap;
}

}  // namespace mythic
