#ifndef _ENVIRONMENTMANAGER
#define _ENVIRONMENTMANAGER

#include "core/PrecompiledHeader.hpp"
#include "environment/Terrain.hpp"

class ShaderProgram;
class CameraManager;
class ParticleSystem;
class ChunkManager;
class CollisionManager;

class EnvironmentManager {
    public:
        EnvironmentManager();
        ~EnvironmentManager();
        void init();
        void draw();
        void update(float deltaTime);
        void renderSkyBox();
        void loadSkyBoxTexture();
        void initSkyBox();
    private:
        ParticleSystem* m_ParticleSystem;
        ShaderProgram* terrainShader;
        ShaderProgram* skyShader;
        ShaderProgram* particleShader;
        GLuint skyBoxTexture;
        GLuint VAO, VBO, EBO;
        static unsigned int skyboxIndices[36];
        static float skyboxVertices[24];


};

#endif
