#include "CollisionManager.hpp"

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

std::vector<ContactManifold*> CollisionManager::checkDynamicTerrainIntersections(float deltaTime) {
    std::vector<ContactManifold*> results;
    std::unordered_map<TerrainTriangle*, ContactManifold*> collisions;

    static std::vector<TerrainTriangle*> lastDynamicTerrainTriangles;

    std::vector<std::shared_ptr<PhysicsObject>> aggregateObjects;

    for (auto& object : Physics.dynamicObjectRegistry) {
        std::shared_ptr<PhysicsObject> obj = object;
        aggregateObjects.push_back(obj);
    }

    for (auto& projectile : Projectiles.activeProjectiles) {
        std::shared_ptr<PhysicsObject> obj = projectile;
        aggregateObjects.push_back(obj);
    }

    static int sweepHits = 0;
    static int triangleHits = 0;

    for (const auto& sharedPtr : aggregateObjects) {
        auto object = sharedPtr.get();

        glm::vec3 positionDelta = object->position - object->previousPosition;
        bool isMoving = abs(positionDelta.x) > 0.01f || abs(positionDelta.y) > 0.01f;

        Terrain* currentTerrain = Chunks.getTerrainAt(object->position);
        CollisionResult* bestHit = nullptr;
        float bestT = std::numeric_limits<float>::infinity();
        TerrainTriangle* bestTriangle = nullptr;

        if (currentTerrain != nullptr) {
            lastDynamicTerrainTriangles =
                currentTerrain->triangleGrid->getTrianglesFromAdjacentGrids(object->position);
            // }

            for (const auto& triangle : lastDynamicTerrainTriangles) {
                if (triangle == nullptr) continue;  // degenerate
                CollisionResult* result = triangle->collideWithSphere(object->boundingSphere);
                if (result->collided && result->t < bestT) {
                    if (bestHit) delete bestHit;
                    bestHit = result;
                    bestT = result->t;
                    triangleHits++;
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
                    if (result->collided && result->t < bestT &&
                        length(object->position - result->intersectionPoint) <
                            length(object->position - object->previousPosition)) {
                        if (bestHit) delete bestHit;
                        bestHit = result;
                        bestT = result->t;
                        bestTriangle = triangle;
                        sweepHits++;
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

// std::vector<CollisionPair> CollisionManager::checkIntersections() {

//     std::vector<OctTree::Node*> currentNodes = octTree->getNodes();
//     std::vector<CollisionPair> results;

//     // first check previous frame collision
//     if (previousFrameCollisions.size() != 0) {
//         for (auto& prev : previousFrameCollisions) {
//                 CollisionResult* result =
//                 prev.obj1->getShape(prev.level)->collideWith(prev.obj2->getShape(prev.level));
//                 if (result->collided) {
//                     prev.level = CollisionLevel::THREE;
//                     prev.collisionDuration++;
//                     results.push_back(std::move(prev));
//                 }
//             }
//         }

//     // use vector pool
//     previousFrameCollisions.clear();

//     for (auto* node : currentNodes) {
//         std::vector<CollisionObject*> thisNodesObjects = node->getObjects();
//         // later implement a collision matrix and test performance against
//         this for (int i = 0; i < thisNodesObjects.size(); i++) {
//             for (int j = 0; j < thisNodesObjects.size() && i !=j; j++) {
//                 if (!redundantCheck(results, thisNodesObjects[i],
//                 thisNodesObjects[j])) {
//                     CollisionResult* result =
//                     thisNodesObjects[i]->getBoundingSphere()->collideWith(thisNodesObjects[j]->getBoundingSphere());
//                     if (result->collided) {
//                         results.emplace_back(result, thisNodesObjects[i],
//                         thisNodesObjects[j], CollisionLevel::TWO, 1);
//                     }
//                 }
//             }
//         }
//     }

//     return results;
// }

// void CollisionManager::checkProjectileCollisions() {
//     for (auto i = Projectiles.projectileRegistry.begin(); i !=
//     Projectiles.projectileRegistry.end();) {
//         for (auto object : Physics.dynamicObjectRegistry) {
//             CollisionResult* result =
//             object->getBoundingVolume()->intersectRay(&(*i)->m_ray); if
//             (result->collided) {
//                 std::cout << "HIT" << std::endl;
//                 Physics.applyProjectileForce(result->intersectionPoint,
//                 (*i)->m_ray.direction, (*i)->force, object);
//             }

//             i = Projectiles.clearResource(i);
//         }
//     }
// }

void CollisionManager::checkCameraTerrainCollisions(float duration,
                                                    CameraUpdateMessage pendingUpdate) {
    float heightGradient = 0.f;

    CameraUpdateMessage completedUpdate = CameraUpdateMessage(pendingUpdate);

    completedUpdate.updatedCameraPosition =
        pendingUpdate.originalCameraPosition;  // default for cases of no meaningfull update

    // if (lastCompletedUpdate.isComplete && pendingUpdate.isNearlyEqual(lastCompletedUpdate)) {
    //     completedUpdate.isComplete = true;
    //     Camera.submitCompletedUpdate(completedUpdate);
    //     return;
    // }

    glm::vec3 cameraPosition = pendingUpdate.originalCameraPosition;
    bool wasGrounded = pendingUpdate.isGrounded;

    static size_t missCount = 0;

    Terrain* currentTerrain = Chunks.getTerrainAt(cameraPosition);
    Sphere* cameraSphere = Camera.getSphere();

    bool collisionDetected = false;
    bool fallbackCollision = false;

    // static glm::vec2 lastGridCoordsMax = glm::vec2(-1000, -1000);
    // static glm::vec2 lastGridCoordsMin = glm::vec2(-2000, -2000);

    if (currentTerrain != nullptr) {
        glm::vec2 gridCoordsMax = glm::vec2(  // Grid coordinates
            cameraPosition.x + 10, cameraPosition.z + 10);
        glm::vec2 gridCoordsMin = glm::vec2(  // Grid coordinates
            cameraPosition.x - 10, cameraPosition.z - 10);
        glm::vec2 gridCoordsCenter = glm::vec2(cameraPosition.x, cameraPosition.z);

        float terrainHeight = std::numeric_limits<float>::min();

        // Should instead use Chunk::worldToGridCoords and only refresh if the grid changes
        // if (lastTerrainTriangles.size() == 0 || cameraPosition.x + 5 > lastGridCoordsMax.x ||
        //     cameraPosition.x - 5 < lastGridCoordsMin.x ||
        //     cameraPosition.z + 5 > lastGridCoordsMax.y ||
        //     cameraPosition.z - 5 < lastGridCoordsMin.y) {
        lastTerrainTriangles =
            currentTerrain->triangleGrid->getTrianglesFromAdjacentGrids(cameraPosition);
        // }

        CollisionResult* bestHit = nullptr;
        float bestT = std::numeric_limits<float>::infinity();
        TerrainTriangle* bestTriangle = nullptr;
        for (const auto& triangle : lastTerrainTriangles) {
            if (triangle == nullptr) continue;  // degenerate
            CollisionResult* result = triangle->collideWithSphere(cameraSphere);
            if (result->collided && result->t < bestT) {
                if (bestHit) delete bestHit;
                bestHit = result;
                bestT = result->t;
                bestTriangle = triangle;
            } else {
                delete result;
            }
        }

        if (bestHit) {
            collisionDetected = true;
            terrainHeight = TriangleGeometry::getBarycentricHeightFromWorld(
                                bestTriangle, bestHit->intersectionPoint) +
                            bestHit->penetrationDepth;
            lastTerrainTriangle = bestTriangle;
            delete bestHit;
        } else {
            auto chunk = Chunks.getChunk(cameraPosition);
            float heightFromMap =
                heightMapGenerator.heightMapAt(chunk->meshData.heightMap2D, cameraPosition.x,
                                               cameraPosition.z, chunk->minX, chunk->minZ);
            if (abs(heightFromMap - cameraPosition.y) < 0.3f) {
                fallbackCollision = true;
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
        // No terrain available - set default values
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

    // Handle dynamic terrain collisions for this sub-step
    std::vector<ContactManifold*> results = checkDynamicTerrainIntersections(duration);
    for (auto manifold : results) {
        contactResolver.resolveCollision(*manifold, duration);
        delete manifold;
    }
}

// bool CollisionManager::redundantCheck(std::vector<CollisionPair> pair,
// CollisionObject* obj1, CollisionObject* obj2) {
//     for (const auto& p : pair) {
//         if (p.obj1 == obj1 && p.obj2 == obj1 || p.obj1 == obj2 && p.obj2 ==
//         obj1) return true;
//     }

//     return false;
// }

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