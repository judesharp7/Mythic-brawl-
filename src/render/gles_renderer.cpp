#include "render/gles_renderer.hpp"

#ifdef __ANDROID__
#include <GLES3/gl32.h>
#include <android/log.h>
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "MythicBrawl", __VA_ARGS__)
#endif

#include <algorithm>

namespace mythic {

#ifdef __ANDROID__
namespace {

constexpr const char* kVertSrc = R"(#version 320 es
layout(location = 0) in vec2 aPos;
uniform vec4 uRect; // x, y, w, h in NDC [-1..1]
void main() {
    vec2 pos = uRect.xy + aPos * uRect.zw;
    gl_Position = vec4(pos, 0.0, 1.0);
}
)";

constexpr const char* kFragSrc = R"(#version 320 es
precision mediump float;
uniform vec4 uColor;
out vec4 fragColor;
void main() {
    fragColor = uColor;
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
        glDeleteProgram(program_);
        program_ = 0;
        return false;
    }

    uRectLoc_ = glGetUniformLocation(program_, "uRect");
    uColorLoc_ = glGetUniformLocation(program_, "uColor");

    constexpr float kQuadVerts[] = {
        0.0f, 0.0f,
        1.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f,
    };
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(kQuadVerts), kQuadVerts, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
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
#endif
}

void GlesRenderer::resize(int width, int height) {
    width_ = std::max(1, width);
    height_ = std::max(1, height);
#ifdef __ANDROID__
    glViewport(0, 0, width_, height_);
#endif
}

void GlesRenderer::drawQuadNorm(float x, float y, float w, float h, float r, float g, float b, float a) const {
#ifdef __ANDROID__
    // Convert screen [0..1] top-down to NDC [-1..1] bottom-up
    const float ndcX = x * 2.0f - 1.0f;
    const float ndcW = w * 2.0f;
    const float ndcY = 1.0f - (y + h) * 2.0f;
    const float ndcH = h * 2.0f;
    glUniform4f(uRectLoc_, ndcX, ndcY, ndcW, ndcH);
    glUniform4f(uColorLoc_, r, g, b, a);
    glDrawArrays(GL_TRIANGLES, 0, 6);
#else
    (void)x; (void)y; (void)w; (void)h; (void)r; (void)g; (void)b; (void)a;
#endif
}

void GlesRenderer::drawWorldRect(const Recti& rect, float camX, float aspect, float r, float g, float b, float a) const {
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

void GlesRenderer::render(const RenderSnapshot& snap, const TouchControlMapper& controls, bool showHitboxes) {
#ifdef __ANDROID__
    const float topR = static_cast<float>(snap.stage.skyTopColor[0]) / 255.0f;
    const float topG = static_cast<float>(snap.stage.skyTopColor[1]) / 255.0f;
    const float topB = static_cast<float>(snap.stage.skyTopColor[2]) / 255.0f;

    glClearColor(topR, topG, topB, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(program_);
    glBindVertexArray(vao_);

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

    // Fighters
    for (size_t i = 0; i < 2; ++i) {
        const auto& f = snap.fighters[i];
        const bool isHit = isHitstunState(f.state);
        const float r = isHit ? 1.0f : f.primaryColor[0];
        const float g = isHit ? 0.85f : f.primaryColor[1];
        const float b = isHit ? 0.85f : f.primaryColor[2];

        // Body silhouette from hurtbox
        drawWorldRect(f.hurtbox, camX, aspect, r, g, b, 0.95f);

        // Head / sacred crest accent
        const Recti crest{f.hurtbox.x, f.hurtbox.top() + 120, 170, 130};
        drawWorldRect(crest, camX, aspect, f.accentColor[0], f.accentColor[1], f.accentColor[2], 0.95f);

        // Unique mechanic aura strip when charged
        if (f.mechanicRatio > 0.2f) {
            const Recti aura{f.hurtbox.x, f.hurtbox.y, f.hurtbox.halfW + 45, f.hurtbox.halfH + 45};
            drawWorldRect(aura, camX, aspect, f.accentColor[0], f.accentColor[1], f.accentColor[2], 0.22f * f.mechanicRatio);
        }

        // Active hitbox VFX
        if (f.hasActiveHitbox) {
            drawWorldRect(f.hitbox, camX, aspect,
                          f.accentColor[0], f.accentColor[1], f.accentColor[2],
                          showHitboxes ? 0.65f : 0.45f);
        }
        if (showHitboxes) {
            drawWorldRect(f.hurtbox, camX, aspect, 0.1f, 0.9f, 0.3f, 0.25f);
        }
    }

    // Covenant Clash screen flash
    if (snap.clashFlash) {
        drawQuadNorm(0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0.95f, 0.7f, 0.28f);
    }

    // HUD: Health bars (top left & top right)
    drawQuadNorm(0.05f, 0.05f, 0.39f, 0.045f, 0.12f, 0.12f, 0.14f, 0.9f);
    drawQuadNorm(0.05f + 0.39f * (1.0f - snap.fighters[0].hpRatio), 0.05f,
                 0.39f * snap.fighters[0].hpRatio, 0.045f, 0.90f, 0.22f, 0.22f, 1.0f);

    drawQuadNorm(0.56f, 0.05f, 0.39f, 0.045f, 0.12f, 0.12f, 0.14f, 0.9f);
    drawQuadNorm(0.56f, 0.05f, 0.39f * snap.fighters[1].hpRatio, 0.045f, 0.92f, 0.68f, 0.18f, 1.0f);

    // Timer center box
    drawQuadNorm(0.465f, 0.045f, 0.07f, 0.055f, 0.18f, 0.16f, 0.20f, 0.95f);

    // 3-bar Ase/Chi meter (bottom edges above controls)
    for (int bar = 0; bar < 3; ++bar) {
        const float fill0 = std::clamp(snap.fighters[0].meterRatio - static_cast<float>(bar), 0.0f, 1.0f);
        drawQuadNorm(0.05f + bar * 0.095f, 0.11f, 0.088f, 0.02f, 0.15f, 0.15f, 0.2f, 0.85f);
        drawQuadNorm(0.05f + bar * 0.095f, 0.11f, 0.088f * fill0, 0.02f, 0.25f, 0.75f, 1.0f, 0.95f);

        const float fill1 = std::clamp(snap.fighters[1].meterRatio - static_cast<float>(bar), 0.0f, 1.0f);
        drawQuadNorm(0.862f - bar * 0.095f, 0.11f, 0.088f, 0.02f, 0.15f, 0.15f, 0.2f, 0.85f);
        drawQuadNorm(0.862f - bar * 0.095f, 0.11f, 0.088f * fill1, 0.02f, 0.25f, 0.75f, 1.0f, 0.95f);
    }

    // Virtual Touch Controls Overlay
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

    glBindVertexArray(0);
#else
    (void)snap; (void)controls; (void)showHitboxes;
#endif
}

}  // namespace mythic
