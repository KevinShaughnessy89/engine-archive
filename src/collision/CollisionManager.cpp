#include "core/PrecompiledHeader.hpp"
#include "CollisionManager.hpp"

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
#include "core/EventManager.hpp"
#include "core/FixedRateClock.hpp"
#include "core/Game.hpp"
#include "environment/ChunkManager.hpp"
#include "environment/EnvironmentManager.hpp"
#include "environment/HeightMapGenerator.hpp"
#include "environment/Terrain.hpp"
#include "environment/TerrainGrid.hpp"
#include "environment/TerrainTriangle.hpp"
#include "physics/DynamicObject.hpp"
#include "physics/PhysicsManager.hpp"
#include "physics/ProjectileManager.hpp"
#include "physics/StaticObject.hpp"
#include "rendering/CameraManager.hpp"
#include "rendering/CameraManagerStructs.hpp"

CollisionPair::CollisionPair(CollisionResult* r, CollisionObject* o1, CollisionObject* o2,
                             CollisionLevel l, int duration)
    : result(r), obj1(o1), obj2(o2), level(l), collisionDuration(duration) {
}

CollisionPair::CollisionPair()
    : result(nullptr),
      obj1(nullptr),
      obj2(nullptr),
      level(CollisionLevel::TWO),
      collisionDuration(0) {
}

CollisionPair::CollisionPair(CollisionPair&& other) noexcept
    : result(other.result),
      obj1(other.obj1),
      obj2(other.obj2),
      level(other.level),
      collisionDuration(other.collisionDuration) {
    other.result = nullptr;  // Prevent double deletion
    other.obj1 = nullptr;
    other.obj2 = nullptr;
}

CollisionPair& CollisionPair::operator=(CollisionPair&& other) noexcept {
    if (this != &other) {
        delete result;  // Clean up existing resource
        result = other.result;
        obj1 = other.obj1;
        obj2 = other.obj2;
        level = other.level;
        collisionDuration = other.collisionDuration;

        // Reset the moved-from object
        other.result = nullptr;
        other.obj1 = nullptr;
        other.obj2 = nullptr;
    }
    return *this;
}

// Copy constructor - creates new object as copy of existing one
CollisionPair::CollisionPair(const CollisionPair& other)
    : obj1(other.obj1),
      obj2(other.obj2),
      level(other.level),
      collisionDuration(other.collisionDuration) {
    // Deep copy the result - create new CollisionResult
    if (other.result != nullptr) {
        result = new CollisionResult(*other.result);
    } else {
        result = nullptr;
    }
}

CollisionPair& CollisionPair::operator=(const CollisionPair& other) {
    if (this != &other) {
        delete result;

        obj1 = other.obj1;
        obj2 = other.obj2;
        level = other.level;
        collisionDuration = other.collisionDuration;

        if (other.result != nullptr) {
            result = new CollisionResult(*other.result);
        } else {
            result = nullptr;
        }
    }
    return *this;
}

CollisionPair::~CollisionPair() {
    delete result;
}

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

std::vector<ContactManifold*> CollisionManager::checkDynamicDynamicIntersections(
    float deltaTime, std::vector<std::shared_ptr<PhysicsObject>> aggregateObjects) {
    std::vector<ContactManifold*> results;
    for (auto& obj1 : aggregateObjects) {
        for (auto& obj2 : aggregateObjects) {
            if (obj1 == obj2) continue;

            CollisionResult* result = obj1->boundingSphere->collideWith(obj2->boundingSphere);
            if (result->collided) {
                ContactManifold* manifold = new ContactManifold(obj1.get(), obj2.get());
                manifold->update(result, contactResolver);
                results.push_back(manifold);
                std::cout << "detected hit" << std::endl;
            } else {
                delete result;
            }
        }
    }

    return results;
}

std::vector<ContactManifold*> CollisionManager::checkDynamicTerrainIntersections(
    float deltaTime, std::vector<std::shared_ptr<PhysicsObject>> aggregateObjects) {
    std::vector<ContactManifold*> results;

    static std::vector<TerrainTriangle*> lastDynamicTerrainTriangles;

    for (const auto& sharedPtr : aggregateObjects) {
        auto object = sharedPtr.get();

        glm::vec3 positionDelta = object->position - object->previousPosition;
        bool isMoving = abs(positionDelta.x) > 0.01f || abs(positionDelta.y) > 0.01f || abs(positionDelta.z) > 0.01f;

        Terrain* currentTerrain = Chunks.getTerrainAt(object->position);
        CollisionResult* bestHit = nullptr;
        float bestT = std::numeric_limits<float>::infinity();
        TerrainTriangle* bestTriangle = nullptr;

        if (currentTerrain != nullptr) {
            lastDynamicTerrainTriangles =
                currentTerrain->triangleGrid->getTrianglesFromAdjacentGrids(object->boundingSphere->currentCenter);
            // }

            for (const auto& triangle : lastDynamicTerrainTriangles) {
                if (triangle == nullptr) continue;  // degenerate
                CollisionResult* result = triangle->collideWithSphere(object->boundingSphere);
                if (result->collided && result->t < bestT) {
                    if (bestHit) delete bestHit;
                    bestHit = result;
                    bestT = result->t;
                    bestTriangle = triangle;
                } else {
                    delete result;
                }
            }

            if (!bestHit && isMoving) {
                for (const auto& triangle : lastDynamicTerrainTriangles) {
                    if (triangle == nullptr) continue;  // degenerate
                    CollisionResult* result =
                        object->boundingSphere->sphereSweepAgainstTriangle(triangle);
                    if (result->collided && result->t < bestT) {
                        if (bestHit) delete bestHit;
                        bestHit = result;
                        bestT = result->t;
                        bestTriangle = triangle;
                    } else {
                        delete result;
                    }
                }
            }

            if (bestHit) {
                if (collisions.contains(bestTriangle)) {
                    collisions[bestTriangle]->update(bestHit, contactResolver);
                    if (collisions[bestTriangle]->isSeperated) {
                        collisions.erase(bestTriangle);
                    } else {
                        results.push_back(collisions[bestTriangle]);
                    }
                } else {
                    ContactManifold* newManifold = new ContactManifold(object, bestTriangle);
                    newManifold->update(bestHit, contactResolver);
                    collisions[bestTriangle] = newManifold;
                    results.push_back(newManifold);
                }
            }
        }
    }

    return results;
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
                //           << " intersectionPoint=" << result->intersectionPoint << std::endl;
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
    // Handle camera collisions for this sub-step
    CameraUpdateMessage pendingUpdate;
    bool updateAvailable = Camera.getPendingUpdate(pendingUpdate);
    if (updateAvailable) {
        checkCameraTerrainCollisions(duration, pendingUpdate);
    }

    std::vector<std::shared_ptr<PhysicsObject>> aggregateObjects;

    for (auto& object : Physics.dynamicObjectRegistry) {
        std::shared_ptr<PhysicsObject> obj = object;
        aggregateObjects.push_back(obj);
    }

    for (auto& projectile : Projectiles.activeProjectiles) {
        std::shared_ptr<PhysicsObject> obj = projectile;
        aggregateObjects.push_back(obj);
    }

    for (auto& enemy : Enemies.enemies) {
        std::shared_ptr<PhysicsObject> obj = enemy;
        aggregateObjects.push_back(obj);
    }

    // Handle dynamic-terrain collisions for this sub-step
    std::vector<ContactManifold*> dynamicTerrainResults =
        checkDynamicTerrainIntersections(duration, aggregateObjects);

    std::vector<ContactManifold*> dynamicDynamicResults =
        checkDynamicDynamicIntersections(duration, aggregateObjects);

    std::vector<ContactManifold*> results;
    results.insert(results.end(), dynamicTerrainResults.begin(), dynamicTerrainResults.end());
    results.insert(results.end(), dynamicDynamicResults.begin(), dynamicDynamicResults.end());

    for (auto manifold : results) {
        contactResolver.resolveCollision(*manifold, duration);
        if (manifold->isSeperated) delete manifold;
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
