#pragma once

#include "rendering/sky/Skybox.hpp"
#include "rendering/sky/SunModel.hpp"

class ParticleSystem;
class InstancedModel;

class EnvironmentManager {
   public:
    std::unique_ptr<SunModel> sunModel;
    std::unique_ptr<Skybox> skybox;
    std::unique_ptr<InstancedModel> treeModel;
    EnvironmentManager();
    ~EnvironmentManager();
    void init();
    void update(double deltaTime);

   private:
    ParticleSystem* particleSystem;
};