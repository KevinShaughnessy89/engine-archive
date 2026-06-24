#pragma once

#include "core/PrecompiledHeader.hpp"

#include "GravityForceGenerator.hpp"
#include "ObjectForceRegistry.hpp"
#include "collision/ICollisionProvider.hpp"
#include "StaticGeometryRegistry.hpp"

class ObjectForceRegistry;
class StaticGeometrySource;
class DynamicObject;

class PhysicsManager : public ICollisionProvider {
   public:
      // FORCE
      GravityForceGenerator Gravity;

      PhysicsManager() {}
      StaticGeometryRegistry staticGeometryRegistry;
      std::vector<std::shared_ptr<DynamicObject>> dynamicObjectRegistry;
      ObjectForceRegistry objectForceRegistry;
      void init();
      void printObjectLibrary();
      void applyGravity();
      void applyProjectileForce(glm::vec3 position, glm::vec3 direction, float force,
                              std::shared_ptr<DynamicObject> object);
      void applyForceOnObject(std::shared_ptr<DynamicObject> dynamicObject, ObjectForceGenerator* fg);
      void addDynamicObject(std::shared_ptr<DynamicObject> obj);
      void addStaticGeometry(std::shared_ptr<StaticGeometrySource> obj, int minX, int maxX, int minZ, int maxZ, int gridSize);
      void runPhysics(float duration);
      void integrateGlobal(float duration);

      std::vector<BroadphaseCandidatePair> sweep() override;
      std::vector<BroadphaseCandidatePair> query(const glm::vec3& position, float radius) override;

   protected:
};