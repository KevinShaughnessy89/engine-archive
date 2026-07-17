#pragma once

namespace SceneState {
inline GLuint irradianceMap = 0;
inline GLuint environmentMap = 0;
// Fixed unit past the material samplers, same convention as ShadowState::shadowMapTextureUnit (8),
// so it never collides with TextureState::firstFreeTextureID's per-entity counter.
inline constexpr int irradianceMapTextureUnit = 9;
}  // namespace SceneState