#pragma once

#include "platform_android/touch_controls.hpp"
#include "render/render_types.hpp"

namespace mythic {

class GlesRenderer {
public:
    bool init();
    void shutdown();
    void resize(int width, int height);
    void render(const RenderSnapshot& snap, const TouchControlMapper& controls, bool showHitboxes = false);

private:
    unsigned int program_ = 0;
    unsigned int vao_ = 0;
    unsigned int vbo_ = 0;
    int uRectLoc_ = -1;
    int uColorLoc_ = -1;
    int width_ = 1280;
    int height_ = 720;

    void drawQuadNorm(float x, float y, float w, float h, float r, float g, float b, float a) const;
    void drawWorldRect(const Recti& rect, float camX, float aspect, float r, float g, float b, float a) const;
};

}  // namespace mythic
