#pragma once

// Populated by BatchRenderer::renderShadowPass() each frame, read by UniformUpdater when it
// sets terrain uniforms - keeps the shadow map/light-space matrix out of the per-entity uniform
// plumbing, same role TextureState plays for the active texture unit counter.
namespace ShadowState {
// Shared by BatchRenderer::computeLightSpaceMatrix() and UniformUpdater's terrain "sunPosition"
// uniform so the shadow map's light direction and the shading light direction never diverge.
inline constexpr glm::vec3 sunDirection = glm::vec3(0.7f, 0.09f, 0.4f);
inline glm::mat4 lightSpaceMatrix = glm::mat4(1.0f);
inline GLuint shadowMapTexture = 0;
// Fixed unit past the handful terrain material samplers ever use, so it never collides with
// TextureState::firstFreeTextureID's per-entity counter.
inline constexpr int shadowMapTextureUnit = 8;
}  // namespace ShadowState
