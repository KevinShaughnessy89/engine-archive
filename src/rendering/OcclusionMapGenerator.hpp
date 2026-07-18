#pragma once

#include <glm/ext/vector_float3.hpp>
namespace OcclusionMapGenerator {
inline GLuint occlusionMapFBO;
inline GLuint occlusionMapTexture;
inline GLuint gBufferFBO;
inline GLuint gPositionTexture;
inline GLuint gNormalTexture;
inline GLuint rboDepth;
inline GLuint occlusionFBO;
inline GLuint occlusionTexture;
inline GLuint noiseTexture;

inline std::vector<glm::vec3> sampleKernel;

inline void init();
inline void generateOcclusionMap();
inline void generateKernel();
}  // namespace OcclusionMapGenerator