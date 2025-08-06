#include "CollisionManager.hpp"

#include "collision/ContactResolver.hpp"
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

    if (currentTerrain != nullptr) {
        glm::vec2 gridCoordsMax = glm::vec2(  // Grid coordinates
            cameraPosition.x + 1, cameraPosition.z + 1);
        glm::vec2 gridCoordsMin = glm::vec2(  // Grid coordinates
            cameraPosition.x - 1, cameraPosition.z - 1);
        glm::vec2 gridCoordsCenter = glm::vec2(cameraPosition.x, cameraPosition.z);

        float terrainHeight = std::numeric_limits<float>::min();

        std::vector<TerrainTriangle*> contactTriangles =
            Chunks.getAdjacentGridTriangles(cameraPosition);

        // glm::vec3 rayDir = glm::vec3(0.f, -1.f, 0.f);
        // glm::vec3 rayOrigin = cameraPosition;
        // rayOrigin.y += 50.f;
        // Ray ray(rayOrigin, rayDir);

        CollisionResult* bestHit = nullptr;
        float bestT = std::numeric_limits<float>::infinity();
        TerrainTriangle* bestTriangle = nullptr;

        for (const auto& triangle : contactTriangles) {
            if (triangle == nullptr) continue;  // degenerate
            CollisionResult* result = triangle->collideWithSphere(cameraSphere);
            if (result->collided && result->t < bestT) {  // && result->t > 0 - for raycasting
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
                bestTriangle, bestHit->intersectionPoint);
            lastTerrainTriangle = bestTriangle;
            delete bestHit;
        }
        // else {
        //     std::cout << "miss" << std::endl;
        //     auto chunk = Chunks.getChunk(cameraPosition);
        //     float heightFromMap =
        //         heightMapGenerator.heightMapAt(chunk->meshData.heightMap, cameraPosition.x,
        //                                        cameraPosition.x, chunk->minX, chunk->minZ);
        //     if (abs(heightFromMap - cameraPosition.y) < 0.3f) {
        //         fallbackCollision = true;
        //     }
        // }

        completedUpdate.isComplete = true;

        // if (!collisionDetected) {
        //     printf("Intersection failed at: (%.6f, %.6f)\n", cameraPosition.x, cameraPosition.z);
        // }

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

    // std::cout << "sending updatedCameraPostions: " << completedUpdate.updatedCameraPosition
    //           << std::endl;
    lastCompletedUpdate = completedUpdate;

    Camera.submitCompletedUpdate(completedUpdate);
}

void CollisionManager::processCollisions(float duration) {
    CameraUpdateMessage pendingUpdate;

    bool updateAvailable =
        Camera.getPendingUpdate(pendingUpdate);  // returns last pushed pending update;

    if (updateAvailable) {
        checkCameraTerrainCollisions(duration, pendingUpdate);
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