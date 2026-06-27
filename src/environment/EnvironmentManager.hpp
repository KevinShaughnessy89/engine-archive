#pragma once
#include "core/Module.hpp"
#include "core/PrecompiledHeader.hpp"
#include "entt-main/src/entt/entity/fwd.hpp"
#include "environment/StaticGeometrySource.hpp"
#include "rendering/sky/SkyGradient.hpp"
#include "rendering/sky/Skybox.hpp"
#include "rendering/sky/SunModel.hpp"

class ShaderProgram;
class Camera;
class ParticleSystem;
class ChunkManager;
class Mesh;
class CollisionManager;
struct MeshVertex;

class EnvironmentManager {
   public:
    std::unique_ptr<SunModel> sunModel;
    std::unique_ptr<SkyGradient> skyGradient;
    std::unique_ptr<Skybox> skybox;
    EnvironmentManager();
    ~EnvironmentManager();
    void init();
    void update(double deltaTime);
    std::vector<entt::entity> getStaticGeometryAtPoint(glm::vec3 point);
    std::vector<entt::entity> staticGeometrySources;

   private:
    ParticleSystem* particleSystem;
};