#pragma once

class ImageBasedLighting {
   public:
    ImageBasedLighting() = default;
    ~ImageBasedLighting() = default;

    GLuint environmentCubeMap, captureFBO, captureRBO, cubeVAO, cubeVBO;
    void initialize();
    void generateEnvironmentMap();
    void render();
    void renderCube();
};