#include "core/PrecompiledHeader.hpp"
#include "entt-main/src/entt/entity/fwd.hpp"
#ifndef _ENVIRONMENTMANAGER
#define _ENVIRONMENTMANAGER

#include "core/Module.hpp"
#include "environment/StaticGeometrySource.hpp"

class ShaderProgram;
class Camera;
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
    void update(double deltaTime);
    std::vector<entt::entity> getStaticGeometryAtPoint(glm::vec3 point);
    std::vector<entt::entity> staticGeometrySources;

   private:
    ParticleSystem* particleSystem;
};

#endif
