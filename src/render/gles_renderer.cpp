#include "render/gles_renderer.hpp"

#ifdef __ANDROID__
#include <GLES3/gl3.h>
#include <android/log.h>
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "MythicBrawl", __VA_ARGS__)
#endif

#include <algorithm>

namespace mythic {

#ifdef __ANDROID__
namespace {

// OpenGL ES 3.0 keeps the APK installable on a much wider range of devices
// than the previous 3.2-only shader path.
constexpr const char* kVertSrc = R"(#version 300 es
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec4 aColor;
out vec4 vColor;
void main() {
    gl_Position = vec4(aPos, 0.0, 1.0);
    vColor = aColor;
}
)";

constexpr const char* kFragSrc = R"(#version 300 es
precision mediump float;
in vec4 vColor;
out vec4 fragColor;
void main() {
    fragColor = vColor;
}
)";

GLuint compileShader(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char logBuf[512]{};
        glGetShaderInfoLog(s, sizeof(logBuf), nullptr, logBuf);
        LOGE("Shader compile error: %s", logBuf);
        glDeleteShader(s);
        return 0;
    }
    return s;
}

constexpr u8 kDigitSegments[10] = {
    63,   // 0
    6,    // 1
    91,   // 2
    79,   // 3
    102,  // 4
    109,  // 5
    125,  // 6
    7,    // 7
    127,  // 8
    111   // 9
};

}  // namespace
#endif

bool GlesRenderer::init() {
#ifdef __ANDROID__
    GLuint vs = compileShader(GL_VERTEX_SHADER, kVertSrc);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, kFragSrc);
    if (!vs || !fs) return false;

    program_ = glCreateProgram();
    glAttachShader(program_, vs);
    glAttachShader(program_, fs);
    glLinkProgram(program_);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint linked = 0;
    glGetProgramiv(program_, GL_LINK_STATUS, &linked);
    if (!linked) {
        char logBuf[512]{};
        glGetProgramInfoLog(program_, sizeof(logBuf), nullptr, logBuf);
        LOGE("Shader link error: %s", logBuf);
        glDeleteProgram(program_);
        program_ = 0;
        return false;
    }

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(batch_.size() * sizeof(float)),
                 nullptr, GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
                          static_cast<GLsizei>(kFloatsPerVertex * sizeof(float)),
                          nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE,
                          static_cast<GLsizei>(kFloatsPerVertex * sizeof(float)),
                          reinterpret_cast<void*>(2 * sizeof(float)));
    glBindVertexArray(0);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    return true;
#else
    return true;
#endif
}

void GlesRenderer::shutdown() {
#ifdef __ANDROID__
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (vao_) glDeleteVertexArrays(1, &vao_);
    if (program_) glDeleteProgram(program_);
    vbo_ = 0;
    vao_ = 0;
    program_ = 0;
    batchVertexCount_ = 0;
#endif
}

void GlesRenderer::resize(int width, int height) {
    width_ = std::max(1, width);
    height_ = std::max(1, height);
#ifdef __ANDROID__
    glViewport(0, 0, width_, height_);
#endif
}

void GlesRenderer::beginBatch() const {
#ifdef __ANDROID__
    batchVertexCount_ = 0;
#endif
}

void GlesRenderer::appendQuad(float x, float y, float w, float h,
                              float r, float g, float b, float a) const {
#ifdef __ANDROID__
    if (batchVertexCount_ + kVerticesPerQuad > kMaxBatchQuads * kVerticesPerQuad) {
        flushBatch();
    }

    // Convert screen [0..1] top-down to NDC [-1..1] bottom-up.
    const float ndcX = x * 2.0f - 1.0f;
    const float ndcW = w * 2.0f;
    const float ndcY = 1.0f - (y + h) * 2.0f;
    const float ndcH = h * 2.0f;

    constexpr float kCorners[12] = {
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f,
    };

    for (size_t i = 0; i < kVerticesPerQuad; ++i) {
        const size_t base = (batchVertexCount_ + i) * kFloatsPerVertex;
        batch_[base + 0] = ndcX + kCorners[i * 2] * ndcW;
        batch_[base + 1] = ndcY + kCorners[i * 2 + 1] * ndcH;
        batch_[base + 2] = r;
        batch_[base + 3] = g;
        batch_[base + 4] = b;
        batch_[base + 5] = a;
    }
    batchVertexCount_ += kVerticesPerQuad;
#else
    (void)x; (void)y; (void)w; (void)h;
    (void)r; (void)g; (void)b; (void)a;
#endif
}

void GlesRenderer::flushBatch() const {
#ifdef __ANDROID__
    if (batchVertexCount_ == 0) return;
    const GLsizeiptr bytes = static_cast<GLsizeiptr>(batchVertexCount_ * kFloatsPerVertex * sizeof(float));
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferSubData(GL_ARRAY_BUFFER, 0, bytes, batch_.data());
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(batchVertexCount_));
    batchVertexCount_ = 0;
#endif
}

void GlesRenderer::drawQuadNorm(float x, float y, float w, float h,
                                float r, float g, float b, float a) const {
    appendQuad(x, y, w, h, r, g, b, a);
}

void GlesRenderer::drawWorldRect(const Recti& rect, float camX, float aspect,
                                 float r, float g, float b, float a) const {
    const float worldSpanX = 7.5f * (aspect / 1.7777f);
    const float worldSpanY = 4.2f;
    const float leftM = static_cast<float>(rect.left()) / static_cast<float>(kScale);
    const float rightM = static_cast<float>(rect.right()) / static_cast<float>(kScale);
    const float botM = static_cast<float>(rect.bottom()) / static_cast<float>(kScale);
    const float topM = static_cast<float>(rect.top()) / static_cast<float>(kScale);

    const float nx = ((leftM - camX) / worldSpanX) + 0.5f;
    const float nw = (rightM - leftM) / worldSpanX;
    const float groundScreenY = 0.78f;
    const float ny = groundScreenY - (topM / worldSpanY);
    const float nh = (topM - botM) / worldSpanY;
    drawQuadNorm(nx, ny, nw, nh, r, g, b, a);
}

void GlesRenderer::drawDigit(int digit, float x, float y, float w, float h,
                             float r, float g, float b, float a) const {
#ifdef __ANDROID__
    const int d = std::clamp(digit, 0, 9);
    const u8 mask = kDigitSegments[d];
    const float t = std::max(0.0025f, h * 0.115f);
    const float half = h * 0.5f;
    const float vh = std::max(0.001f, half - 1.5f * t);
    const float innerW = std::max(0.001f, w - 2.0f * t);

    // 0=top, 1=top-right, 2=bottom-right, 3=bottom, 4=bottom-left,
    // 5=top-left, 6=middle.
    if (mask & (1U << 0)) drawQuadNorm(x + t, y, innerW, t, r, g, b, a);
    if (mask & (1U << 1)) drawQuadNorm(x + w - t, y + t, t, vh, r, g, b, a);
    if (mask & (1U << 2)) drawQuadNorm(x + w - t, y + half + t * 0.5f, t, vh, r, g, b, a);
    if (mask & (1U << 3)) drawQuadNorm(x + t, y + h - t, innerW, t, r, g, b, a);
    if (mask & (1U << 4)) drawQuadNorm(x, y + half + t * 0.5f, t, vh, r, g, b, a);
    if (mask & (1U << 5)) drawQuadNorm(x, y + t, t, vh, r, g, b, a);
    if (mask & (1U << 6)) drawQuadNorm(x + t, y + half - t * 0.5f, innerW, t, r, g, b, a);
#else
    (void)digit; (void)x; (void)y; (void)w; (void)h;
    (void)r; (void)g; (void)b; (void)a;
#endif
}

void GlesRenderer::drawTimer(int seconds, float x, float y, float w, float h,
                             float r, float g, float b, float a) const {
    const int secs = std::clamp(seconds, 0, 99);
    const float digitW = w * 0.36f;
    const float digitH = h * 0.74f;
    const float digitY = y + (h - digitH) * 0.5f;
    drawDigit(secs / 10, x + w * 0.08f, digitY, digitW, digitH, r, g, b, a);
    drawDigit(secs % 10, x + w * 0.56f, digitY, digitW, digitH, r, g, b, a);
}

void GlesRenderer::render(const RenderSnapshot& snap, const TouchControlMapper& controls, bool showHitboxes) {
#ifdef __ANDROID__
    const float topR = static_cast<float>(snap.stage.skyTopColor[0]) / 255.0f;
    const float topG = static_cast<float>(snap.stage.skyTopColor[1]) / 255.0f;
    const float topB = static_cast<float>(snap.stage.skyTopColor[2]) / 255.0f;

    glClearColor(topR, topG, topB, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(program_);
    glBindVertexArray(vao_);
    beginBatch();

    const float aspect = static_cast<float>(width_) / static_cast<float>(height_);
    const float camX = std::clamp((snap.fighters[0].x + snap.fighters[1].x) * 0.5f, -3.0f, 3.0f);

    // Stage sky lower band + shrine horizon + earth floor
    drawQuadNorm(0.0f, 0.42f, 1.0f, 0.36f,
                 snap.stage.skyBottomColor[0] / 255.0f,
                 snap.stage.skyBottomColor[1] / 255.0f,
                 snap.stage.skyBottomColor[2] / 255.0f, 1.0f);
    drawQuadNorm(0.0f, 0.78f, 1.0f, 0.22f,
                 snap.stage.groundColor[0] / 255.0f,
                 snap.stage.groundColor[1] / 255.0f,
                 snap.stage.groundColor[2] / 255.0f, 1.0f);
    drawQuadNorm(0.0f, 0.775f, 1.0f, 0.008f,
                 snap.stage.accentColor[0] / 255.0f,
                 snap.stage.accentColor[1] / 255.0f,
                 snap.stage.accentColor[2] / 255.0f, 0.85f);

    const float accentR = snap.stage.accentColor[0] / 255.0f;
    const float accentG = snap.stage.accentColor[1] / 255.0f;
    const float accentB = snap.stage.accentColor[2] / 255.0f;

    // Perspective floor tiles add depth without textures or extra draw calls.
    for (int tile = -7; tile <= 7; ++tile) {
        const float worldX = static_cast<float>(tile);
        const float nx = ((worldX - camX) / (7.5f * (aspect / 1.7777f))) + 0.5f;
        drawQuadNorm(nx, 0.785f, 0.002f, 0.215f,
                     accentR, accentG, accentB, 0.10f);
    }
    for (int band = 1; band <= 3; ++band) {
        const float y = 0.79f + static_cast<float>(band) * 0.055f;
        drawQuadNorm(0.0f, y, 1.0f, 0.0015f, accentR, accentG, accentB, 0.07f);
    }

    switch (snap.stage.theme) {
        case StageTheme::Training:
            for (int line = 1; line < 8; ++line) {
                drawQuadNorm(line * 0.125f, 0.52f, 0.002f, 0.25f, 0.7f, 0.76f, 0.84f, 0.18f);
            }
            break;
        case StageTheme::StormCourtyard:
            drawQuadNorm(0.12f, 0.44f, 0.07f, 0.29f, 0.28f, 0.29f, 0.43f, 0.9f);
            drawQuadNorm(0.81f, 0.44f, 0.07f, 0.29f, 0.28f, 0.29f, 0.43f, 0.9f);
            drawQuadNorm(0.10f, 0.43f, 0.80f, 0.025f, accentR, accentG, accentB, 0.72f);
            break;
        case StageTheme::CarvedArena:
            for (int marker = 0; marker < 5; ++marker) {
                drawQuadNorm(0.17f + marker * 0.16f, 0.56f, 0.035f, 0.17f,
                             0.30f, 0.18f, 0.10f, 0.82f);
                drawQuadNorm(0.18f + marker * 0.16f, 0.58f, 0.012f, 0.12f,
                             accentR, accentG, accentB, 0.58f);
            }
            break;
        case StageTheme::SacredGrove:
            for (int tree = 0; tree < 5; ++tree) {
                const float x = 0.08f + tree * 0.205f;
                drawQuadNorm(x + 0.07f, 0.45f, 0.035f, 0.23f, 0.19f, 0.20f, 0.13f, 0.92f);
                drawQuadNorm(x, 0.48f, 0.17f, 0.12f, 0.20f, 0.34f, 0.23f, 0.8f);
            }
            break;
        case StageTheme::RoyalPalace:
            drawQuadNorm(0.17f, 0.45f, 0.055f, 0.27f, 0.36f, 0.18f, 0.12f, 0.94f);
            drawQuadNorm(0.77f, 0.45f, 0.055f, 0.27f, 0.36f, 0.18f, 0.12f, 0.94f);
            drawQuadNorm(0.14f, 0.43f, 0.72f, 0.035f, accentR, accentG, accentB, 0.85f);
            drawQuadNorm(0.25f, 0.64f, 0.50f, 0.018f, accentR, accentG, accentB, 0.46f);
            break;
        case StageTheme::MoltenForge:
            drawQuadNorm(0.0f, 0.70f, 1.0f, 0.055f, 0.20f, 0.08f, 0.04f, 0.95f);
            for (int vent = 0; vent < 4; ++vent) {
                drawQuadNorm(0.12f + vent * 0.24f, 0.65f, 0.075f, 0.12f,
                             0.24f, 0.18f, 0.16f, 0.96f);
                drawQuadNorm(0.145f + vent * 0.24f, 0.67f, 0.025f, 0.055f,
                             accentR, accentG, accentB, 0.8f);
            }
            break;
        case StageTheme::TempestGate:
            drawQuadNorm(0.16f, 0.44f, 0.055f, 0.30f, 0.28f, 0.19f, 0.34f, 0.92f);
            drawQuadNorm(0.79f, 0.44f, 0.055f, 0.30f, 0.28f, 0.19f, 0.34f, 0.92f);
            drawQuadNorm(0.24f, 0.54f, 0.52f, 0.009f, accentR, accentG, accentB, 0.38f);
            drawQuadNorm(0.29f, 0.60f, 0.42f, 0.009f, accentR, accentG, accentB, 0.28f);
            break;
        case StageTheme::AbyssalCrossroads:
            drawQuadNorm(0.0f, 0.56f, 1.0f, 0.045f, 0.22f, 0.16f, 0.14f, 0.86f);
            drawQuadNorm(0.47f, 0.44f, 0.06f, 0.34f, 0.22f, 0.16f, 0.14f, 0.86f);
            for (int marker = 0; marker < 4; ++marker) {
                const float x = 0.14f + marker * 0.23f;
                drawQuadNorm(x, 0.48f, 0.045f, 0.08f, accentR, accentG, accentB, 0.85f);
                drawQuadNorm(x + 0.012f, 0.60f, 0.021f, 0.055f, accentR, accentG, accentB, 0.6f);
            }
            break;
        case StageTheme::SunkenTemple:
            for (int ripple = 0; ripple < 4; ++ripple) {
                drawQuadNorm(0.0f, 0.49f + ripple * 0.045f, 1.0f, 0.008f,
                             accentR, accentG, accentB, 0.18f);
            }
            drawQuadNorm(0.17f, 0.45f, 0.05f, 0.29f, 0.18f, 0.31f, 0.38f, 0.86f);
            drawQuadNorm(0.78f, 0.45f, 0.05f, 0.29f, 0.18f, 0.31f, 0.38f, 0.86f);
            break;
        case StageTheme::VolcanicPit:
            drawQuadNorm(0.0f, 0.67f, 1.0f, 0.055f, 0.19f, 0.11f, 0.10f, 0.9f);
            drawQuadNorm(0.08f, 0.48f, 0.15f, 0.22f, 0.24f, 0.20f, 0.18f, 0.96f);
            drawQuadNorm(0.29f, 0.53f, 0.13f, 0.17f, 0.28f, 0.22f, 0.20f, 0.96f);
            drawQuadNorm(0.58f, 0.50f, 0.14f, 0.20f, 0.26f, 0.20f, 0.18f, 0.96f);
            drawQuadNorm(0.79f, 0.47f, 0.13f, 0.23f, 0.22f, 0.18f, 0.17f, 0.96f);
            drawQuadNorm(0.0f, 0.72f, 1.0f, 0.012f, accentR, accentG, accentB, 0.62f);
            break;
    }

    for (const auto& projectile : snap.projectiles) {
        if (projectile.active) {
            drawWorldRect(projectile.bounds, camX, aspect,
                          projectile.color[0], projectile.color[1], projectile.color[2], 0.9f);
        }
    }

    // Fighters
    for (size_t i = 0; i < 2; ++i) {
        const auto& f = snap.fighters[i];
        const bool isHit = isHitstunState(f.state);
        const float r = isHit ? 1.0f : f.primaryColor[0];
        const float g = isHit ? 0.85f : f.primaryColor[1];
        const float b = isHit ? 0.85f : f.primaryColor[2];

        // Ground shadow.
        const Recti shadow{f.hurtbox.x, 40, f.hurtbox.halfW + 90, 45};
        drawWorldRect(shadow, camX, aspect, 0.02f, 0.02f, 0.03f, 0.28f);

        // Body silhouette from hurtbox, plus simple limbs for readability.
        drawWorldRect(f.hurtbox, camX, aspect, r, g, b, 0.95f);
        const i32 legH = f.hurtbox.halfH / 2;
        const i32 legW = f.hurtbox.halfW / 3;
        drawWorldRect(Recti{f.hurtbox.x - legW, f.hurtbox.y - legH, legW / 2, legH},
                      camX, aspect, r * 0.75f, g * 0.75f, b * 0.75f, 0.92f);
        drawWorldRect(Recti{f.hurtbox.x + legW, f.hurtbox.y - legH, legW / 2, legH},
                      camX, aspect, r * 0.75f, g * 0.75f, b * 0.75f, 0.92f);
        drawWorldRect(Recti{f.hurtbox.x + static_cast<i32>(f.facing * static_cast<float>(f.hurtbox.halfW + 90)),
                            f.hurtbox.top() - 320, 130, 260},
                      camX, aspect, r, g, b, 0.9f);

        // Head / sacred crest accent.
        const Recti crest{f.hurtbox.x, f.hurtbox.top() + 120, 170, 130};
        drawWorldRect(crest, camX, aspect, f.accentColor[0], f.accentColor[1], f.accentColor[2], 0.95f);

        // Unique mechanic aura strip when charged.
        if (f.mechanicRatio > 0.2f) {
            const Recti aura{f.hurtbox.x, f.hurtbox.y, f.hurtbox.halfW + 45, f.hurtbox.halfH + 45};
            drawWorldRect(aura, camX, aspect, f.accentColor[0], f.accentColor[1], f.accentColor[2],
                          0.22f * f.mechanicRatio);
        }

        // Active hitbox VFX and impact spark.
        if (f.hasActiveHitbox) {
            drawWorldRect(f.hitbox, camX, aspect,
                          f.accentColor[0], f.accentColor[1], f.accentColor[2],
                          showHitboxes ? 0.65f : 0.45f);
            if (snap.hitstopActive) {
                drawWorldRect(Recti{f.hitbox.x, f.hitbox.y, 120, 420}, camX, aspect,
                              1.0f, 0.96f, 0.72f, 0.85f);
                drawWorldRect(Recti{f.hitbox.x, f.hitbox.y, 360, 110}, camX, aspect,
                              1.0f, 0.96f, 0.72f, 0.85f);
            }
        }
        if (showHitboxes) {
            drawWorldRect(f.hurtbox, camX, aspect, 0.1f, 0.9f, 0.3f, 0.25f);
        }
    }

    // Covenant Clash screen flash.
    if (snap.clashFlash) {
        drawQuadNorm(0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0.95f, 0.7f, 0.28f);
    }

    // HUD: Health bars (top left & top right).
    drawQuadNorm(0.05f, 0.05f, 0.39f, 0.045f, 0.12f, 0.12f, 0.14f, 0.9f);
    drawQuadNorm(0.05f + 0.39f * (1.0f - snap.fighters[0].hpRatio), 0.05f,
                 0.39f * snap.fighters[0].hpRatio, 0.045f, 0.90f, 0.22f, 0.22f, 1.0f);

    drawQuadNorm(0.56f, 0.05f, 0.39f, 0.045f, 0.12f, 0.12f, 0.14f, 0.9f);
    drawQuadNorm(0.56f, 0.05f, 0.39f * snap.fighters[1].hpRatio, 0.045f, 0.92f, 0.68f, 0.18f, 1.0f);

    // Round-win pips.
    for (int pip = 0; pip < 2; ++pip) {
        const bool p1Won = pip < snap.roundWins[0];
        const bool p2Won = pip < snap.roundWins[1];
        drawQuadNorm(0.05f + static_cast<float>(pip) * 0.018f, 0.101f, 0.013f, 0.013f,
                     p1Won ? 0.95f : 0.25f, p1Won ? 0.82f : 0.25f, p1Won ? 0.35f : 0.3f, 0.95f);
        drawQuadNorm(0.937f - static_cast<float>(pip) * 0.018f, 0.101f, 0.013f, 0.013f,
                     p2Won ? 0.95f : 0.25f, p2Won ? 0.82f : 0.25f, p2Won ? 0.35f : 0.3f, 0.95f);
    }

    // Numeric round timer (now visible on the native Android HUD).
    drawQuadNorm(0.465f, 0.045f, 0.07f, 0.055f, 0.18f, 0.16f, 0.20f, 0.95f);
    drawTimer(snap.timerSeconds, 0.465f, 0.045f, 0.07f, 0.055f, 1.0f, 0.94f, 0.78f, 1.0f);

    // 3-bar Ase/Chi meter (bottom edges above controls).
    for (int bar = 0; bar < 3; ++bar) {
        const float fill0 = std::clamp(snap.fighters[0].meterRatio - static_cast<float>(bar), 0.0f, 1.0f);
        drawQuadNorm(0.05f + bar * 0.095f, 0.11f, 0.088f, 0.02f, 0.15f, 0.15f, 0.2f, 0.85f);
        drawQuadNorm(0.05f + bar * 0.095f, 0.11f, 0.088f * fill0, 0.02f, 0.25f, 0.75f, 1.0f, 0.95f);

        const float fill1 = std::clamp(snap.fighters[1].meterRatio - static_cast<float>(bar), 0.0f, 1.0f);
        drawQuadNorm(0.862f - bar * 0.095f, 0.11f, 0.088f, 0.02f, 0.15f, 0.15f, 0.2f, 0.85f);
        drawQuadNorm(0.862f - bar * 0.095f, 0.11f, 0.088f * fill1, 0.02f, 0.25f, 0.75f, 1.0f, 0.95f);
    }

    // Virtual Touch Controls Overlay.
    const float sr = controls.stickRadius();
    drawQuadNorm(controls.stickCenterX() - sr, controls.stickCenterY() - sr * aspect,
                 sr * 2.0f, sr * 2.0f * aspect, 1.0f, 1.0f, 1.0f, 0.14f);

    const u16 held = controls.sampleButtons();
    for (const auto& btn : controls.buttonLayouts()) {
        const bool active = (held & static_cast<u16>(btn.bit)) != 0;
        const float r = btn.radius;
        drawQuadNorm(btn.cx - r, btn.cy - r * aspect, r * 2.0f, r * 2.0f * aspect,
                     active ? 1.0f : 0.85f, active ? 0.75f : 0.85f, active ? 0.25f : 0.90f,
                     active ? 0.45f : 0.20f);
    }

    // Submit every quad above in one draw call.
    flushBatch();
    glBindVertexArray(0);
#else
    (void)snap; (void)controls; (void)showHitboxes;
#endif
}

}  // namespace mythic
