#pragma once

struct SkyState {
    float time;
    vec3 sunDirection;
    vec3 colour;
    float size;
    float intensity;

    // Sky colors
    vec3 top;
    vec3 horizon;
    vec3 bottom;
}