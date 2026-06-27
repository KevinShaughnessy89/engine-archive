#pragma once

struct SunState {
    glm::vec3 position;
    glm::vec3 direction;
    glm::vec3 colour;
    float intensity;
    float time;
    float size;
    float elevation;
    float azimuth;
    glm::vec3 top, horizon, bottom;
};