#pragma once
#include "core/PrecompiledHeader.hpp"

class UniformUpdater;

class ShadowMapGenerator {
   public:
    ShadowMapGenerator() {}

    void init();
    void renderShadowPass(UniformUpdater& uniformUpdater);
    void computeLightSpaceMatrices();
    // Clamps to [1, 4] (see ShadowState::shadowCascadeCount), then frees and rebuilds the shadow
    // depth texture array/FBO/UBO at the new depth. No-op if count doesn't change.
    void setCascadeCount(int count);

    std::vector<glm::mat4> lightSpaceMatrices;
    std::vector<glm::mat4> lightProjections;

   private:
    void initializeShadowMap();
};
