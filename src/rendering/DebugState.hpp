#pragma once

#include <unordered_map>

#include "environment/TerrainConfig.hpp"
#include "rendering/GLState.hpp"
#include "rendering/RenderLayer.hpp"

// Per-layer GL-state overrides driven by the ImGui debug panel (DebugPanel.cpp, "Rendering" tab).
// Each layer's entry starts equal to GLStateFlags::forLayer(that layer) -- the same baseline every
// Renderable/ChunkRenderable/InstancedRenderable in that layer already computes at construction --
// so nothing changes until a checkbox is actually flipped in the panel.
// GLState::applyState() substitutes these fields onto the entity's own required state,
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

// Terrain tab: gates ChunkGenerationPipeline::runPostProcessing()'s call to
// TerrainAssetFactory::generateTreePlacements().
inline bool shouldGenerateFoliage = false;

// Terrain > Noise tab: domain-warp params for getHeightAt() (strength is a world-space offset).
inline float warpFrequency = 0.0001f;
inline float warpStrength = 300.0f;

// Terrain > Noise tab: global noise frequencies. Spatially uniform on purpose -- a biome-blended
// frequency samples at x*f(x), and the x*grad(f) term shears ripples/needles at transitions.
inline float lowlandFrequency = 0.0012f;
inline float mountainFrequency = 0.0001f;
inline float microFrequency = 0.02f;

// Terrain > Noise tab: hard cap on micro-detail amplitude, as slope budget / micro frequency.
inline float detailSlopeBudget = 0.045f;

// Per-layer submitted/rendered entity counts, refilled from scratch each frame by
// Renderer::renderBatches() -- "submitted" is however many entities/slots/instances existed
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
