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

    glm::vec3 cameraPosition = pendingUpdate.originalCameraPosition;
    completedUpdate.updatedCameraPosition =
        cameraPosition;  // default for cases of terrain but no update

    if (gradientQueue.size() > 2) {
        for (int i = 0; i < gradientQueue.size(); i++) {
            float dy = gradientQueue[i + 1].height - gradientQueue[i].height;
            float dt = gradientQueue[i + 1].time - gradientQueue[i].time;

            heightGradient += dy / dt;
        }

        heightGradient /= gradientQueue.size();
    }

    static size_t missCount = 0;

    Terrain* currentTerrain = Chunks.getTerrainAt(cameraPosition);

    if (currentTerrain != nullptr) {
        glm::vec2 cameraMin = glm::vec2(  // Grid coordinates
            cameraPosition.x - 1, cameraPosition.z - 1);
        glm::vec2 cameraMax = glm::vec2(cameraPosition.x + 1, cameraPosition.z + 1);

        bool isGrounded = false;
        float terrainHeight = 0.0f;
        float cameraHeight = Camera.getHeadHeight();  // Assuming this method exists

        // Try easy pass first if we have a previous triangle
        if (lastTerrainTriangle != nullptr) {
            Ray ray(cameraPosition, glm::vec3(0.0f, -1.0f, 0.0f));
            CollisionResult* result = lastTerrainTriangle->intersectRay(&ray);

            if (result->collided) {
                float distance = glm::distance(cameraPosition, result->intersectionPoint);
                isGrounded = true;
                terrainHeight = TriangleGeometry::getBarycentricHeightFromWorld(
                    lastTerrainTriangle, result->intersectionPoint);
            }

            delete result;
        }

        if (!isGrounded) {
            std::vector<TerrainTriangle*> contactTriangles =
                currentTerrain->triangleGrid->getTrianglesInArea(cameraMin, cameraMax);

            glm::vec3 forwardDir = 1.3f * glm::normalize(Camera.getCameraVelocity());
            glm::vec3 rayDir = glm::vec3(0.f, -1.f, 0.f);
            glm::vec3 rayOrigin = cameraPosition;
            rayOrigin.y += 50.f;
            Ray rays[2] = {Ray(rayOrigin, rayDir), Ray(rayOrigin + forwardDir, rayDir)};

            for (const auto& triangle : contactTriangles) {
                for (const auto& ray : rays) {
                    CollisionResult* result = triangle->intersectRay(&rays[0]);

                    if (result->collided) {
                        isGrounded = true;
                        float lerpHeight = TriangleGeometry::getBarycentricHeightFromWorld(
                            triangle, result->intersectionPoint);
                        std::cout << "cameraOriginalPosition: " << cameraPosition << std::endl;
                        std::cout << "Triangle vertices: " << std::endl;
                        std::cout << triangle->vertices[0] << std::endl;
                        std::cout << triangle->vertices[1] << std::endl;
                        std::cout << triangle->vertices[2] << std::endl;
                        std::cout << "[Collision] Received " << cameraPosition << std::endl;
                        std::cout << "height: " << lerpHeight << std::endl;
                        terrainHeight += lerpHeight;
                        lastTerrainTriangle = triangle;
                    }

                    delete result;
                }
                if (isGrounded) terrainHeight *= 0.5f;
            }
        }

        completedUpdate.isComplete = true;
        if (isGrounded && pendingUpdate.mode == CameraMode::FIXED) {
            completedUpdate.updatedCameraPosition =
                glm::vec3(cameraPosition.x, terrainHeight, cameraPosition.z);
            completedUpdate.isGrounded = true;
            missCount = 0;
            // std::cout << "hieght: " << terrainHeight << std::endl;
            gradientQueue.push({terrainHeight, duration});
        } else if (!isGrounded && missCount < 5) {
            missCount++;
        } else if (!isGrounded && missCount > 5) {
            completedUpdate.isGrounded = false;
        }
    } else {
        // No terrain available - set default values

        completedUpdate.isComplete = true;
        completedUpdate.isGrounded = false;
        completedUpdate.updatedCameraPosition = pendingUpdate.originalCameraPosition;
    }

    Camera.submitCompletedUpdate(completedUpdate);
}

void CollisionManager::processCollisions(float duration) {
    std::unique_lock lock(taskMutex);

    CameraUpdateMessage pendingUpdate;

    bool updateAvailable =
        Camera.getPendingUpdate(pendingUpdate);  // returns last pushed pending update;

    collisionProcessed = false;

    if (updateAvailable) {
        taskQueue.push([duration, pendingUpdate, this]() {
            this->checkCameraTerrainCollisions(duration, pendingUpdate);
        });
        taskCV.notify_one();

        taskCV.wait(lock, [this]() { return collisionProcessed.load(); });
    } else {
        return;
    }
}

void CollisionManager::processTaskQueue() {
    while (true) {
        std::function<void()> task;
        {
            std::unique_lock<std::mutex> lock(taskMutex);

            // Wait for tasks to arrive
            taskCV.wait(lock, [this]() { return !taskQueue.empty(); });

            // Process the most recent task (discard older ones if backed up)
            while (!taskQueue.empty()) {
                task = taskQueue.front();
                taskQueue.pop();

                // If there are more tasks, skip older ones
                if (!taskQueue.empty()) {
                    std::cout << "Skipping stale camera task\n";
                    continue;
                }
            }
        }

        task();

        {
            std::unique_lock<std::mutex> lock(taskMutex);
            collisionProcessed = true;
            taskCV.notify_one();
        }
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