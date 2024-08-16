#ifndef _ENVIRONMENTMANAGER
#define _ENVIRONMENTMANAGER
#include "/home/kevinshaughnessy89/engine/src/environment/Terrain.h"

class ShaderProgram;
class Camera;

class EnvironmentManager {
    public:
        EnvironmentManager() : terrain(128.0f, 128.0f, 2.5f)  {}
        void init(ShaderProgram* skyShader, ShaderProgram* terrainShader);
        void draw(ShaderProgram* skyShader, ShaderProgram* terrainShader, Camera& CameraManager);
        void renderSkyBox(ShaderProgram* shader, Camera& CameraManager);
        void loadSkyBoxTexture(ShaderProgram* shader);
        void initSkyBox(ShaderProgram* shader);
        Terrain terrain;
        GLuint skyBoxTexture;
        static unsigned int skyboxIndices[36];
        static float skyboxVertices[24];
        GLuint VAO, VBO, EBO;
        Terrain* getTerrain();
    private:
};

#endif
