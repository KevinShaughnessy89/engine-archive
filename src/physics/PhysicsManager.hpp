#pragma once

#include "core/PrecompiledHeader.hpp"

#include "GravityForceGenerator.hpp"
#include "ObjectForceRegistry.hpp"
#include "StaticGeometryRegistry.hpp"
#include "collision/ResolvedConstraint.hpp"

class ObjectForceRegistry;
class StaticGeometrySource;

class PhysicsManager {
   public:
      // FORCE
      GravityForceGenerator Gravity;

      PhysicsManager() {}
      StaticGeometryRegistry staticGeometryRegistry;
      std::vector<std::unique_ptr<DynamicObject>> dynamicObjectRegistry;
      ObjectForceRegistry objectForceRegistry;
      void init();
      void printObjectLibrary();
      void applyGravity();
      void applyProjectileForce(glm::vec3 position, glm::vec3 direction, float force,
                              std::unique_ptr<DynamicObject> object);
      void applyForceOnObject(std::unique_ptr<DynamicObject> dynamicObject, ObjectForceGenerator* fg);
      void addDynamicObject(std::unique_ptr<DynamicObject> obj);
      void addStaticGeometry(StaticGeometrySourcePtr obj, int minX, int maxX, int minZ, int maxZ, int gridSize);
      void runPhysics(float duration);
      void integrateGlobal(float duration);
      ResolvedConstraint resolveKinematicMove(glm::vec3& newPosition, glm::vec3& newVelocity, CollisionShapePtr boundingVolume);

      void updateIitw(DynamicObject& obj);

      glm::vec3 localToWorldPoint (DynamicObject& obj, glm::vec3 localPoint);
      glm::vec3 localToWorldVector(DynamicObject& obj, glm::vec3 localVector);
      glm::vec3 worldToLocalPoint (DynamicObject& obj, glm::vec3 worldPoint);
      glm::vec3 worldToLocalVector(DynamicObject& obj, glm::vec3 worldVector);
      glm::vec3 getVelocityAtPoint(const DynamicObject& obj, const glm::vec3& point);

      void addForce(DynamicObject& obj, const glm::vec3& force);
      void addForceAtPoint(DynamicObject& obj, glm::vec3 worldPoint, glm::vec3 worldForce);

      bool shouldSleep(const DynamicObject& obj, float duration);
      void update(DynamicObject& obj, float duration);
      void integrate(DynamicObject& obj, float duration); 

   protected:
};