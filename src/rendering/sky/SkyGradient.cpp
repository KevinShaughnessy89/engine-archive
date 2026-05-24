#include "core/PrecompiledHeader.hpp"
#include "SkyGradient.hpp"

#include "core/Core.hpp"

std::vector<UniformData>& SkyGradient::updateModelUniforms() {
    SunHelper::updateSunPosition(sunPosition, colour);

    SunHelper::calculateSkyColors(top, horizon, bottom, sunPosition);

    latestUniforms.clear();

    latestUniforms.insert(latestUniforms.end(), {{"sunDirection", sunDirection},
                                                 {"colour", colour},
                                                 {"size", size},
                                                 {"intensity", intensity},
                                                 {"top", top},
                                                 {"horizon", horizon},
                                                 {"bottom", bottom}});

    return latestUniforms;
}
