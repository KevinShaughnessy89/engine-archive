#ifndef _ENVIRONMENTMANAGER
#define _ENVIRONMENTMANAGER

#include "core/PrecompiledHeader.hpp"
#include "environment/Terrain.hpp"
#include "core/Module.hpp"

class ShaderProgram;
class CameraManager;
class ParticleSystem;
class ChunkManager;
class Mesh;
class CollisionManager;
struct MeshVertex;

class EnvironmentManager {
    public:
        EnvironmentManager();
        ~EnvironmentManager();
        void init();
        void draw();
        void update(float deltaTime);
        void renderSkyBox();
        void createSkyBoxModel();
    private:
        ParticleSystem* m_ParticleSystem;
        ShaderProgram* terrainShader;
        ShaderProgram* skyShader;
        ShaderProgram* particleShader;
        Model* skyBoxModel;

};

#endif
