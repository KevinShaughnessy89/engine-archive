#pragma once

struct SkyState {
    float time;
    glm::vec3 sunDirection;
    glm::vec3 colour;
    float size;
    float intensity;

    // Sky colors
    glm::vec3 top;
    glm::vec3 horizon;
    glm::vec3 bottom;
};