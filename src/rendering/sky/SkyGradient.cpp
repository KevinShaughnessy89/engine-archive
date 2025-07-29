#include "core/Core.hpp"
#include "SkyGradient.hpp"

std::vector<UniformData>& SkyGradient::update() {

    SunHelper::updateSunPosition(sunPosition, colour);

    SunHelper::calculateSkyColors(top, horizon, bottom, sunPosition);

    latestUniforms.clear();

    latestUniforms.insert(latestUniforms.end(), {
        {"sunDirection", sunDirection}, 
        {"colour", colour}, 
        {"size", size}, 
        {"intensity", intensity},
        {"top", top},
        {"horizon", horizon},
        {"bottom", bottom}
    });

    return latestUniforms;
}