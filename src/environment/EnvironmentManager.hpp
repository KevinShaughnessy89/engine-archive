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
        void createBatches();
    private:
        ParticleSystem* m_ParticleSystem;

};

#endif
