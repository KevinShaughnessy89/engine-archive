#pragma once

#include "core/PrecompiledHeader.hpp"
#include "entt-main/src/entt/entity/fwd.hpp"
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
    std::unique_ptr<Skybox> skybox;
    EnvironmentManager();
    ~EnvironmentManager();
    void init();
    void update(double deltaTime);
    std::vector<entt::entity> getStaticGeometryAtPoint(const glm::vec3 point);
    std::vector<entt::entity> staticGeometrySources;

   private:
    ParticleSystem* particleSystem;
};