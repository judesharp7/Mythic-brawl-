#pragma once

#include "platform_android/touch_controls.hpp"
#include "render/render_types.hpp"

#include <array>
#include <cstddef>

namespace mythic {

class GlesRenderer {
public:
    bool init();
    void shutdown();
    void resize(int width, int height);
    void render(const RenderSnapshot& snap, const TouchControlMapper& controls, bool showHitboxes = false);

private:
    // One dynamic buffer for the entire frame: all quads are accumulated on the
    // CPU and submitted in a single glDrawArrays call instead of one draw per quad.
    static constexpr size_t kMaxBatchQuads = 1024;
    static constexpr size_t kFloatsPerVertex = 6;  // x, y, r, g, b, a
    static constexpr size_t kVerticesPerQuad = 6;

    unsigned int program_ = 0;
    unsigned int vao_ = 0;
    unsigned int vbo_ = 0;
    int width_ = 1280;
    int height_ = 720;

    mutable std::array<float, kMaxBatchQuads * kVerticesPerQuad * kFloatsPerVertex> batch_{};
    mutable size_t batchVertexCount_ = 0;

    void beginBatch() const;
    void appendQuad(float x, float y, float w, float h,
                    float r, float g, float b, float a) const;
    void flushBatch() const;

    void drawQuadNorm(float x, float y, float w, float h, float r, float g, float b, float a) const;
    void drawWorldRect(const Recti& rect, float camX, float aspect, float r, float g, float b, float a) const;
    void drawDigit(int digit, float x, float y, float w, float h,
                   float r, float g, float b, float a) const;
    void drawTimer(int seconds, float x, float y, float w, float h,
                   float r, float g, float b, float a) const;
};

}  // namespace mythic
