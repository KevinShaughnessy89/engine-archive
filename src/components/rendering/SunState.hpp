#pragma once

struct SunState {
    glm::vec3 position{0.0f};
    glm::vec3 direction{0.0f};
    glm::vec3 colour{0.0f};
    float intensity = 0.0f;
    float time = 0.0f;
    float size = 0.0f;
    float elevation = 0.0f;
    float azimuth = 0.0f;
    glm::vec3 top{0.0f}, horizon{0.0f}, bottom{0.0f};
};