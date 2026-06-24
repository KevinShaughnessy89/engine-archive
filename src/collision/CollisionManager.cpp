#include "core/PrecompiledHeader.hpp"
#include "CollisionManager.hpp"
#include "core/EventManager.hpp"
#include "ai/Enemy.hpp"
#include "ai/EnemyManager.hpp"
#include "collision/ContactManifold.hpp"
#include "collision/OctTree.hpp"
#include "collision/shapes/AABB.hpp"
#include "collision/shapes/CollisionShape.hpp"
#include "collision/shapes/ConvexHull.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/shapes/Ray.hpp"
#include "collision/shapes/Sphere.hpp"
#include "core/Core.hpp"
#include "core/FixedRateClock.hpp"
#include "core/Game.hpp"
#include "environment/ChunkManager.hpp"
#include "environment/EnvironmentManager.hpp"
#include "environment/HeightMapGenerator.hpp"
#include "environment/StaticGeometrySource.hpp"
#include "environment/TriangleGrid.hpp"
#include "environment/Triangle.hpp"
#include "physics/DynamicObject.hpp"
#include "physics/PhysicsManager.hpp"
#include "physics/ProjectileManager.hpp"
#include "physics/StaticObject.hpp"
#include "rendering/CameraManager.hpp"
#include "rendering/CameraManagerStructs.hpp"
#include "CollisionPair.hpp"
#include "core/WorldObjects.hpp"
#include "BroadphaseCandidatePair.hpp"
// void CollisionManager::initOctTree() {

//     // Create OctTree root AABB
//     // auto worldMinMax = Chunks.calculateWorldBounds();
//     glm::vec3 worldMin = worldMinMax.first;
//     glm::vec3 worldMax = worldMinMax.second;
//     glm::vec3 worldBounds = glm::vec3(
//         (worldMax.x + worldMin.x) / 2,
//         0.0f, // get the max height,
//         (worldMax.z + worldMin.z) / 2
//     );
//     glm::vec3 halfExtents = glm::vec3(
//         (worldMax.x - worldMin.x) / 2,
//         0.0f, // get the max height,
//         (worldMax.z - worldMin.z) / 2
//     );

//     AABB* rootAABB = new AABB(worldBounds, halfExtents);
//     this->octTree = new OctTree(rootAABB, 8, 200);

//     // Initialize OctTree
//     // Insert all Dynamic Objects
//     octTree->insert(Physics.dynamicObjectRegistry.begin(),
//     Physics.dynamicObjectRegistry.end());
//     // Insert all Static Objects
//     octTree->insert(Physics.staticObjectRegistry.begin(),
//     Physics.staticObjectRegistry.end());
//     // Insert all Terrain Objects
//     // std::vector<TerrainTriangle*> terrainTriangles =
//     Chunks.getWorldTriangles(); octTree->insert(terrainTriangles.begin(),
//     terrainTriangles.end());

// }

// void CollisionManager::updateOctTree() {

// }

std::vector<std::shared_ptr<ContactManifold>> CollisionManager::queryPosition(const glm::vec3& position, float radius) {
    std::vector<std::shared_ptr<ContactManifold>> results;

    std::vector<BroadphaseCandidateSingle> candidatePairs = World.query(position, radius);



    return results;
}


std::vector<std::shared_ptr<ContactManifold>> CollisionManager::checkIntersections(
    std::vector<BroadphaseCandidatePair> aggregateObjects) {

    std::vector<std::shared_ptr<ContactManifold>> results;

    for (const auto& candidate : aggregateObjects) {
        auto dynamicObject = candidate.dynamicObject.get();

        CollisionResult* bestHit = nullptr;
        float bestT = std::numeric_limits<float>::infinity();

        for (const auto& staticObjectPointer : candidate.staticGeometry) {
            auto staticObject = staticObjectPointer.get();
            CollisionResult* result = staticObject->collideWith(dynamicObject->boundingVolume);
            if (result->collided && result->t < bestT) {
                if (bestHit) delete bestHit;
                bestHit = result;
                bestT = result->t;
            } else {
                delete result;
            }
        }

        if (bestHit) {
                std::shared_ptr<ContactManifold> newManifold = std::make_shared<ContactManifold>(dynamicObject, bestTriangle);
                newManifold->update(bestHit, contactResolver);
                collisions[bestTriangle] = newManifold;
                results.push_back(newManifold);
        }
    }

    return results;
}

std::shared_ptr<ContactManifold> CollisionManager::checkIntersection(const BroadphaseCandidatePair& candidate) {
    auto objectA = candidate.objectA.get();
    auto objectB = candidate.objectB.get();

    CollisionResult* bestHit = nullptr;
    float bestT = std::numeric_limits<float>::infinity();

    CollisionResult* result = objectA->collideWith(objectB->boundingVolume);
    if (result->collided && result->t < bestT) {
        if (bestHit) delete bestHit;
        bestHit = result;
        bestT = result->t;
        return result;
    } else {
        delete result;
        return nullptr;
    }


    if (bestHit) {
        std::shared_ptr<ContactManifold> newManifold = std::make_shared<ContactManifold>(dynamicObject, bestTriangle);
        newManifold->update(bestHit, contactResolver);
        collisions[bestTriangle] = newManifold;
        results.push_back(newManifold);
    }
}

void CollisionManager::checkCameraTerrainCollisions(float duration,
                                                    CameraUpdateMessage pendingUpdate) {
    float heightGradient = 0.f;

    CameraUpdateMessage completedUpdate = CameraUpdateMessage(pendingUpdate);

    completedUpdate.updatedCameraPosition =
        pendingUpdate.originalCameraPosition; // I think this just sets a default in case it returns with no changes

    glm::vec3 cameraPosition = pendingUpdate.originalCameraPosition;
    bool wasGrounded = pendingUpdate.isGrounded;

    static size_t missCount = 0;

    Terrain* currentTerrain = Chunks.getTerrainAt(cameraPosition);
    Sphere* cameraSphere = Camera.getSphere();

    cameraSphere->currentCenter += pendingUpdate.cameraVelocity * duration; // make sure intersection tests happens where the sphere will be next frame, hopefully fixes lack of downhill correction

    bool collisionDetected = false;
    bool fallbackCollision = false;

    if (currentTerrain != nullptr) {
        // std::cout << "[CollisionManager] Terrain found at position ("
        //           << cameraPosition.x << ", " << cameraPosition.y << ", " << cameraPosition.z << ")" << std::endl;

        glm::vec2 gridCoordsMax = glm::vec2(cameraPosition.x + 10, cameraPosition.z + 10);  // Magic number, bad practice
        glm::vec2 gridCoordsMin = glm::vec2(cameraPosition.x - 10, cameraPosition.z - 10);
        glm::vec2 gridCoordsCenter = glm::vec2(cameraPosition.x, cameraPosition.z);

        float terrainHeight = std::numeric_limits<float>::min();

        lastTerrainTriangles =
            currentTerrain->triangleGrid->getTrianglesFromAdjacentGrids(cameraPosition);

        // std::cout << "[CollisionManager] Triangle count from adjacent grids: "
                //   << lastTerrainTriangles.size() << std::endl;

        CollisionResult* bestHit = nullptr;
        float bestT = std::numeric_limits<float>::infinity();
        TerrainTriangle* bestTriangle = nullptr;

        for (const auto& triangle : lastTerrainTriangles) {
            if (triangle == nullptr) {
                continue;
            }

            CollisionResult* result = triangle->collideWithSphere(cameraSphere);

            if (result->collided && result->t < bestT) {
                // std::cout << "[CollisionManager] New best hit: t=" << result->t
                //           << " penetrationDepth=" << result->penetrationDepth
                //           << " intersectionPoint=" << result->contactPoint.position << std::endl;
                if (bestHit) delete bestHit;
                bestHit = result;
                bestT = result->t;
                bestTriangle = triangle;
            } else {
                delete result;
            }
        }

        if (bestHit) {
            // std::cout << "[CollisionManager] Best hit selected: t=" << bestT
            //           << " penetrationDepth=" << bestHit->penetrationDepth
            //           << " intersectionPoint=" << bestHit->intersectionPoint << std::endl;

            collisionDetected = true;
            terrainHeight = TriangleGeometry::getBarycentricHeightFromWorld(
                                bestTriangle, bestHit->intersectionPoint) +
                            bestHit->penetrationDepth;

            // std::cout << "[CollisionManager] Computed terrainHeight=" << terrainHeight << std::endl;

            lastTerrainTriangle = bestTriangle;
            delete bestHit;
        } else {
            auto chunk = Chunks.getChunk(cameraPosition);
            float heightFromMap =
                heightMapGenerator.heightMapAt(chunk->meshData.heightMap2D, cameraPosition.x,
                                               cameraPosition.z, chunk->minX, chunk->minZ);

            if (abs(heightFromMap - cameraPosition.y) < 0.3f) {
                fallbackCollision = true;
                // std::cout << "[CollisionManager] Fallback collision accepted" << std::endl;
            } else {
            }
        }

        completedUpdate.isComplete = true;

        smoothTerrainHeight(terrainHeight, fallbackCollision);

        if ((collisionDetected || fallbackCollision) && pendingUpdate.mode == CameraMode::FIXED) {
            completedUpdate.updatedCameraPosition =
                glm::vec3(cameraPosition.x,
                          terrainHeight == std::numeric_limits<float>::min()
                              ? pendingUpdate.originalCameraPosition.y
                              : terrainHeight,
                          cameraPosition.z);
            completedUpdate.isGrounded = true;
            missCount = 0;
            gradientQueue.push({terrainHeight, duration});

        } else if (!collisionDetected && missCount < 5) {
            missCount++;
        } else if (!collisionDetected && missCount > 5) {
            completedUpdate.isGrounded = false;
        }
    } else {
        completedUpdate.isComplete = true;
        completedUpdate.isGrounded = false;
    }
    
    lastCompletedUpdate = completedUpdate;
    Camera.submitCompletedUpdate(completedUpdate);
}

void CollisionManager::processCollisions(float duration) {

    std::vector<BroadphaseCandidatePair> aggregateObjects = WorldObjects.sweep();

    std::vector<std::shared_ptr<ContactManifold>> results =
        checkIntersections(duration, aggregateObjects);

    for (auto manifold : results) {
        contactResolver.resolveCollision(*manifold, duration);
    }

    for (auto result : result) {
        EventManager.publish(Event{
            COLLISION_EVENT,
            std::vector<std::shared_ptr<ContactManifold>>{result}
        });
    }
}

void CollisionManager::smoothTerrainHeight(float& input, bool fallbackCollision) {
    static std::vector<float> previousSmoothedInput(10);

    if (previousSmoothedInput.size() < 2) {
        previousSmoothedInput.push_back(input);
        return;
    }

    static float lastAverageGrad = 0.f;
    float previousSmoothed = previousSmoothedInput[previousSmoothedInput.size() - 1];
    const float alpha = 0.1f;
    int averageGradInterval = 20;
    int elementsToUse = std::min(10, static_cast<int>(previousSmoothedInput.size()));
    int startIndex = previousSmoothedInput.size() - elementsToUse;

    float averageGrad = 0;
    int gradCount = 0;

    if (!fallbackCollision) {
        for (int i = startIndex; i < startIndex + elementsToUse - 1; i++) {
            float grad = previousSmoothedInput[i + 1] - previousSmoothedInput[i];
            averageGrad += grad;
            gradCount++;
        }
        averageGrad /= gradCount;
        lastAverageGrad = averageGrad;
    }

    if (fallbackCollision) {
        float newOutput = previousSmoothed + lastAverageGrad;
        input = newOutput;
        previousSmoothedInput.push_back(newOutput);
        return;
    }

    float smoothedHeight = alpha * input + (1 - alpha) * previousSmoothed;

    previousSmoothedInput.push_back(smoothedHeight);

    input = smoothedHeight;
}
