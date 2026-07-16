#pragma once

#include "core/PrecompiledHeader.hpp"
#include "rendering/RenderLayer.hpp"

// The full set of GL capability/value state a renderable cares about. Every Renderable /
// ChunkRenderable / InstancedRenderable carries one of these (set at construction time from its
// RenderLayer) describing the state GL must be in while it draws. BatchRenderer::applyState()
// diffs a given instance against GLState::current instead of bracketing each draw with its own
// enable/disable pair.
struct GLStateFlags {
    GLenum depthFunc = GL_LESS;
    bool depthTest = true;
    bool depthMask = true;
    bool cullFace = true;
    bool depthClamp = false;
    bool blend = true;
    GLenum blendSrcFactor = GL_SRC_ALPHA;
    GLenum blendDstFactor = GL_ONE_MINUS_SRC_ALPHA;
    bool wireframe = false;

    // Layers not listed here render with the defaults above, which match the baseline GL state set
    // once in Game::init().
    static GLStateFlags forLayer(RenderLayer layer) {
        GLStateFlags flags;
        switch (layer) {
            case RenderLayer::Skybox:
                flags.depthFunc = GL_LEQUAL;
                flags.depthMask = false;
                flags.cullFace = false;
                break;
            case RenderLayer::Sun:
                flags.depthMask = false;
                flags.cullFace = false;
                // The sun's orbit (SunHelper::distance/h) can exceed farPlane (e.g. ~1131 units
                // at zenith vs. a 1000-unit far plane), which the hardware would otherwise clip
                // entirely. Clamp instead of clip so it still draws, pinned at max depth, without
                // touching the global far plane tuning.
                flags.depthClamp = true;
                break;
            default:
                break;
        }
        return flags;
    }
};

namespace GLState {
inline GLStateFlags current;
}
