#pragma once

#include <unordered_map>

#include "rendering/GLState.hpp"
#include "rendering/RenderLayer.hpp"

// Per-layer GL-state overrides driven by the ImGui debug panel (DebugPanel.cpp, "Rendering" tab).
// Each layer's entry starts equal to GLStateFlags::forLayer(that layer) -- the same baseline every
// Renderable/ChunkRenderable/InstancedRenderable in that layer already computes at construction --
// so nothing changes until a checkbox is actually flipped in the panel.
// BatchRenderer::applyState() substitutes these fields onto the entity's own required state,
// scoped to the entity's own layer, before diffing against GLState::current.
namespace DebugState {

struct LayerDebugState {
    bool wireframe = false;
    bool depthTest = true;
    bool depthMask = true;
    bool cullFace = true;
    bool blend = true;
    bool depthClamp = false;
};

// Backing state for the panel's "All" section -- editing a checkbox there stamps that field
// across every entry in layerStates (see DebugPanel::renderDebugPanel()). Not read by
// applyState() itself; it's only a write-through convenience on top of layerStates.
inline LayerDebugState allState;

// Stats tab: toggled by the "Overlay" checkbox, drawn by DebugPanel::renderOverlay() every frame
// (independent of the debug panel's own visibility). currentFPS is updated once per frame in
// Game::run().
inline bool showFpsOverlay = false;
inline float currentFPS = 0.0f;

// Sky tab: while true, Game::updateWorldState() skips SunHelper::updateSunState() so the
// per-frame sun simulation doesn't stomp the debug panel's manual SunState edits (and so
// DebugPanel's cached "original" values have something stable to Revert to). Set the first time
// the Sky tab caches its baseline.
inline bool sunManualOverride = false;

// Per-layer submitted/rendered entity counts, refilled from scratch each frame by
// BatchRenderer::renderBatches() -- "submitted" is however many entities/slots/instances existed
// in that layer this frame, "rendered" is however many survived frustum/occlusion culling and
// actually issued a draw call. Read by DebugPanel's Render Stats tab; not meant for anything else
// to depend on since it's cleared and repopulated every frame.
struct LayerRenderStats {
    int submitted = 0;
    int rendered = 0;
};
inline std::unordered_map<RenderLayer, LayerRenderStats> layerRenderStats;

inline std::unordered_map<RenderLayer, LayerDebugState> layerStates = [] {
    std::unordered_map<RenderLayer, LayerDebugState> states;
    for (RenderLayer layer : kAllRenderLayers) {
        GLStateFlags defaults = GLStateFlags::forLayer(layer);
        LayerDebugState state;
        state.depthTest = defaults.depthTest;
        state.depthMask = defaults.depthMask;
        state.cullFace = defaults.cullFace;
        state.blend = defaults.blend;
        state.depthClamp = defaults.depthClamp;
        // wireframe has no entity-driven counterpart -- always starts off.
        states[layer] = state;
    }
    return states;
}();

}  // namespace DebugState
