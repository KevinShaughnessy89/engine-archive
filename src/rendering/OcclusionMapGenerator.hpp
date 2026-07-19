#pragma once

class ShaderProgram;

namespace OcclusionMapGenerator {
inline GLuint ssaoRawFBO;
inline GLuint ssaoRawTexture;
inline GLuint gBufferFBO;
inline GLuint gPositionTexture;
inline GLuint gNormalTexture;
inline GLuint gBufferDepthRBO;
inline GLuint ssaoBlurFBO;
inline GLuint ssaoBlurTexture;
inline GLuint noiseTexture;

inline ShaderProgram* gShader;
inline ShaderProgram* ssaoShader;
inline ShaderProgram* gBufferInstancedShader;
inline ShaderProgram* blurShader;

inline std::vector<glm::vec3> sampleKernel;

// Same convention as ShadowState::shadowMapTextureUnit (8) and SceneState::irradianceMapTextureUnit
// (9).
inline constexpr int ssaoBlurTextureUnit = 10;

void init();
void generateOcclusionMap();
void generateKernel();
}  // namespace OcclusionMapGenerator