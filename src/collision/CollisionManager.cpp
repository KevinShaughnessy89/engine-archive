#include "CollisionManager.hpp"

#include "collision/CollisionResult.hpp"
#include "collision/ContactManifold.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/shapes/Sphere.hpp"
#include "collision/shapes/Triangle.hpp"
#include "components/collision/ShapeData.hpp"
#include "components/physics/JustCreated.hpp"
#include "components/physics/PhysicsComponents.hpp"
#include "core/CommandBuffer.hpp"
#include "core/Core.hpp"
#include "core/Game.hpp"
#include "core/PrecompiledHeader.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "environment/ChunkManager.hpp"
#include "environment/TerrainConfig.hpp"

std::vector<entt::entity> CollisionManager::getCandidates(const glm::vec3& position) {
    std::vector<entt::entity> aggregateCandidates;

    std::vector<entt::entity> staticCandidates =
        Chunks.getTerrainAt(position)->collisionGrid.getAdjacentObjects(position);

    auto view = Registry.view<Velocity, ShapeData>();

    aggregateCandidates.insert(aggregateCandidates.end(), staticCandidates.begin(),
                               staticCandidates.end());

    for (auto& candidate : view) {
        if (Registry.all_of<JustCreated>(candidate)) continue;
        aggregateCandidates.push_back(candidate);
    }

    return aggregateCandidates;
}

std::vector<ContactManifold> CollisionManager::checkIntersectionsAtPoint(
    const glm::vec3& position, const ShapeData& incidentVolume) {
    return checkIntersectionsFromCandidates(getCandidates(position), incidentVolume);
}

std::vector<ContactManifold> CollisionManager::checkIntersectionsFromCandidates(
    const std::vector<entt::entity>& candidates, const ShapeData& incidentVolume) {
    std::vector<ContactManifold> results;

    for (auto candidate : candidates) {
        ShapeData& shapeData = Registry.get<ShapeData>(candidate);
        CollisionResult result = checkIntersection(shapeData, incidentVolume);
        if (result.collided) {
            results.push_back(populateManifold(incidentVolume, shapeData, result));
        }
    }
    return results;
}

void CollisionManager::processHeightMapCollisions(std::vector<entt::entity> dynamicObjects,
                                                  float duration) {
    for (auto dynamicEntity : dynamicObjects) {
        Position position = Registry.get<Position>(dynamicEntity);
        ShapeData& dynamicShape = Registry.get<ShapeData>(dynamicEntity);

        auto* terrain = Chunks.getTerrainAt(position.current);
        if (!terrain) {
            continue;
        }

        if (!std::holds_alternative<SphereData>(dynamicShape.data)) continue;

        constexpr bool logTerrainContacts = true;

        std::vector<entt::entity> staticCandidates =
            terrain->collisionGrid.getAdjacentObjects(dynamicEntity);

        bool touchingTerrain = false;
        for (auto staticEntity : staticCandidates) {
            if (staticEntity == dynamicEntity) continue;

            ShapeData& staticShape = Registry.get<ShapeData>(staticEntity);

            if (checkIntersection(dynamicShape, staticShape).collided) {
                touchingTerrain = true;
                break;
            }
        }

        SphereData& sphereData = std::get<SphereData>(dynamicShape.data);

        constexpr float normalSampleSpacing =
            static_cast<float>(TerrainConfig::gridSize) / TerrainConfig::triangleCount;

        glm::vec3 normal = heightMapGenerator.getNormalAt(
            sphereData.currentCenter.x, sphereData.currentCenter.z, normalSampleSpacing);

        float height =
            heightMapGenerator.getHeightAt(sphereData.currentCenter.x, sphereData.currentCenter.z);

        glm::vec3 terrainPoint(sphereData.currentCenter.x, height, sphereData.currentCenter.z);

        glm::vec3 contactPosition = sphereData.currentCenter - normal * sphereData.radius;

        glm::vec3 distanceToCenter = sphereData.currentCenter - terrainPoint;

        float normalDistance = glm::dot(distanceToCenter, normal);

        float penetrationDepth = sphereData.radius - normalDistance;

        if (touchingTerrain) {
            glm::vec3 velBefore = Registry.get<Velocity>(dynamicEntity).linear;

            contactResolver.resolveHeightMapCollision(contactPosition, normal, penetrationDepth,
                                                      duration, dynamicEntity);

            if (logTerrainContacts) {
                const auto& velAfter = Registry.get<Velocity>(dynamicEntity);
                std::cout << "[terrain] e=" << static_cast<uint32_t>(dynamicEntity)
                          << " pen=" << penetrationDepth << " n.y=" << normal.y
                          << " vPre=" << glm::to_string(velBefore)
                          << " vPost=" << glm::to_string(velAfter.linear)
                          << " |w|=" << glm::length(velAfter.angular)
                          << " candidates=" << staticCandidates.size() << "\n";
            }
        } else if (logTerrainContacts && penetrationDepth > 0.0f &&
                   penetrationDepth < 2.0f * sphereData.radius) {
            // The analytic surface says the sphere is inside the terrain, but no candidate
            // triangle intersects it. This is the exact moment a ball starts falling
            // through: either the collision grid returned the wrong/empty cell (chunk
            // seam?) or the triangle test disagrees with the height map here.
            std::cout << "[terrain] GATE MISS e=" << static_cast<uint32_t>(dynamicEntity)
                      << " pen=" << penetrationDepth
                      << " center=" << glm::to_string(sphereData.currentCenter)
                      << " pos=" << glm::to_string(position.current)
                      << " candidates=" << staticCandidates.size() << "\n";
        }
    }
}

std::vector<ContactManifold> CollisionManager::checkDynamicIntersections(
    std::vector<entt::entity> dynamicObjects) {
    std::vector<ContactManifold> results;

    for (auto entityA : dynamicObjects) {
        for (auto entityB : dynamicObjects) {
            if (entityA == entityB) continue;

            ShapeData& shapeA = Registry.get<ShapeData>(entityA);
            ShapeData& shapeB = Registry.get<ShapeData>(entityB);

            CollisionResult result = checkIntersection(shapeA, shapeB);
            if (result.collided) {
                results.push_back(populateManifold(shapeA, shapeB, result));
            }
        }
    }

    return results;
}

void CollisionManager::processCollisions(float duration) {
    auto view = Registry.view<Velocity, ShapeData>();

    std::vector<entt::entity> dynamicObjects;

    for (auto entity : view) {
        if (Registry.all_of<JustCreated>(entity)) continue;
        dynamicObjects.push_back(entity);
    }

    processHeightMapCollisions(dynamicObjects, duration);

    std::vector<ContactManifold> dynamicResults = checkDynamicIntersections(dynamicObjects);

    for (auto& manifold : dynamicResults) {
        contactResolver.resolveCollisionImpulse(manifold, duration, manifold.a, manifold.b);
    }
}

CollisionResult CollisionManager::checkIntersection(const ShapeData& objectA,
                                                    const ShapeData& objectB) {
    return std::visit(CollisionVisitor{}, objectA.data, objectB.data);
}

ContactManifold CollisionManager::populateManifold(const ShapeData& objectA,
                                                   const ShapeData& objectB,
                                                   CollisionResult result) {
    ContactManifold manifold(objectA.owner, objectB.owner);

    std::visit(ManifoldVisitor{manifold, result}, objectA.data, objectB.data);

    return manifold;
}