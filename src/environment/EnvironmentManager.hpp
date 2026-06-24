#include "core/PrecompiledHeader.hpp"
#ifndef _ENVIRONMENTMANAGER
#define _ENVIRONMENTMANAGER

#include "core/Module.hpp"

#include "environment/StaticGeometrySource.hpp"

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
    void update(double deltaTime);

   private:
    ParticleSystem* particleSystem;
};

#endif
