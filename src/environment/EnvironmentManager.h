#ifndef _ENVIRONMENTMANAGER
#define _ENVIRONMENTMANAGER
#include "/home/kevinshaughnessy89/engine/src/environment/Terrain.h"

class ShaderProgram;
class Camera;
class ParticleSystem;

class EnvironmentManager {
    public:
        EnvironmentManager(Camera& extCameraManager);
        ~EnvironmentManager();
        void init(ShaderProgram* skyShader, ShaderProgram* terrainShader, ShaderProgram* particleShader);
        void draw();
        void update(float deltaTime);
        void renderSkyBox();
        void loadSkyBoxTexture();
        void initSkyBox();
        Terrain* getTerrain();
    private:
        Camera& m_CameraManager;
        ParticleSystem* m_ParticleSystem;
        Terrain terrain;
        ShaderProgram* terrainShader;
        ShaderProgram* skyShader;
        ShaderProgram* particleShader;
        GLuint skyBoxTexture;
        GLuint VAO, VBO, EBO;
        static unsigned int skyboxIndices[36];
        static float skyboxVertices[24];


};

#endif
