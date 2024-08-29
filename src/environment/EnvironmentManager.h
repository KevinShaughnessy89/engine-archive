#ifndef _ENVIRONMENTMANAGER
#define _ENVIRONMENTMANAGER
#include "/home/kevinshaughnessy89/engine/src/environment/Terrain.h"

class ShaderProgram;
class Camera;
class ParticleSystem;
class ChunkManager;
class CollisionManager;

class EnvironmentManager {
    public:
        EnvironmentManager(Camera& extCameraManager, CollisionManager& extCollisionManager);
        ~EnvironmentManager();
        void init(ShaderProgram* skyShader, ShaderProgram* terrainShader, ShaderProgram* particleShader);
        void draw();
        void update(float deltaTime);
        void renderSkyBox();
        void loadSkyBoxTexture();
        void initSkyBox();
        Terrain* getTerrain(const glm::vec3& cameraPosition);
    private:
        Camera& m_CameraManager;
        CollisionManager& m_CollisionManager;
        ParticleSystem* m_ParticleSystem;
        ChunkManager* m_ChunkManager;
        ShaderProgram* terrainShader;
        ShaderProgram* skyShader;
        ShaderProgram* particleShader;
        GLuint skyBoxTexture;
        GLuint VAO, VBO, EBO;
        static unsigned int skyboxIndices[36];
        static float skyboxVertices[24];


};

#endif
