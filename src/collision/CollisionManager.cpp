#include "CollisionManager.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/shapes/AABB.hpp"
#include "collision/shapes/Sphere.hpp"
#include "collision/shapes/ConvexHull.hpp"
#include "environment/TerrainTriangle.hpp"
#include "collision/shapes/Ray.hpp"
#include "collision/OctTree.hpp"
#include "collision/shapes/CollisionShape.hpp"
#include "physics/PhysicsManager.hpp"
#include "physics/ProjectileManager.hpp"
#include "rendering/CameraManager.hpp"
#include "physics/StaticObject.hpp"
#include "physics/DynamicObject.hpp"
#include "environment/EnvironmentManager.hpp"
#include "environment/ChunkManager.hpp"
#include "environment/Terrain.hpp"
#include "environment/TerrainGrid.hpp"
#include "core/Core.hpp"
#include "core/EventManager.hpp"
#include "collision/ContactResolver.hpp"

CollisionPair::CollisionPair(CollisionResult* r, CollisionObject* o1, CollisionObject* o2, CollisionLevel l, int duration)
    : result(r), obj1(o1), obj2(o2), level(l), collisionDuration(duration) {}

CollisionPair::CollisionPair() : result(nullptr), obj1(nullptr), obj2(nullptr), level(CollisionLevel::TWO), collisionDuration(0) {}

CollisionPair::CollisionPair(CollisionPair&& other) noexcept 
    : result(other.result), obj1(other.obj1), obj2(other.obj2), level(other.level), collisionDuration(other.collisionDuration) {
    other.result = nullptr; // Prevent double deletion
    other.obj1 = nullptr;
    other.obj2 = nullptr;
}

CollisionPair& CollisionPair::operator=(CollisionPair&& other) noexcept {
    if (this != &other) {
        delete result; // Clean up existing resource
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
//     octTree->insert(Physics.dynamicObjectRegistry.begin(), Physics.dynamicObjectRegistry.end());
//     // Insert all Static Objects
//     octTree->insert(Physics.staticObjectRegistry.begin(), Physics.staticObjectRegistry.end());
//     // Insert all Terrain Objects
//     // std::vector<TerrainTriangle*> terrainTriangles = Chunks.getWorldTriangles();
//     octTree->insert(terrainTriangles.begin(), terrainTriangles.end());

    
// }

// void CollisionManager::updateOctTree() {


// }
 
// std::vector<CollisionPair> CollisionManager::checkIntersections() {

//     std::vector<OctTree::Node*> currentNodes = octTree->getNodes();
//     std::vector<CollisionPair> results;

//     // first check previous frame collision
//     if (previousFrameCollisions.size() != 0) {
//         for (auto& prev : previousFrameCollisions) {
//                 CollisionResult* result = prev.obj1->getShape(prev.level)->collideWith(prev.obj2->getShape(prev.level));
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
//         // later implement a collision matrix and test performance against this
//         for (int i = 0; i < thisNodesObjects.size(); i++) {
//             for (int j = 0; j < thisNodesObjects.size() && i !=j; j++) {
//                 if (!redundantCheck(results, thisNodesObjects[i], thisNodesObjects[j])) {
//                     CollisionResult* result = thisNodesObjects[i]->getBoundingSphere()->collideWith(thisNodesObjects[j]->getBoundingSphere());
//                     if (result->collided) {
//                         results.emplace_back(result, thisNodesObjects[i], thisNodesObjects[j], CollisionLevel::TWO, 1);
//                     }
//                 }
//             }
//         }
//     }

//     return results;
// }

// void CollisionManager::checkProjectileCollisions() {
//     for (auto i = Projectiles.projectileRegistry.begin(); i != Projectiles.projectileRegistry.end();) {
//         for (auto object : Physics.dynamicObjectRegistry) {
//             CollisionResult* result = object->getBoundingVolume()->intersectRay(&(*i)->m_ray);
//             if (result->collided) {
//                 std::cout << "HIT" << std::endl;
//                 Physics.applyProjectileForce(result->intersectionPoint, (*i)->m_ray.direction, (*i)->force, object);
//             }

//             i = Projectiles.clearResource(i);
//         }
//     }
// }

void CollisionManager::checkCameraTerrainCollisions() {
    static size_t missCount = 0;
    
    glm::vec3 cameraPosition = Camera.getCameraPosition();

    Terrain* currentTerrain = Chunks.getTerrainAt(cameraPosition);

    if (currentTerrain == nullptr) {
        return;
    }

    glm::vec2 cameraMin = glm::vec2( // Grid coordinates
        cameraPosition.x - 1,
        cameraPosition.z - 1
    );
    glm::vec2 cameraMax = glm::vec2(
        cameraPosition.x + 1,
        cameraPosition.z + 1
    );

    bool isGrounded = false;
    float terrainHeight = 0.0f;
    float cameraHeight = Camera.getHeadHeight(); // Assuming this method exists

    // Try easy pass first if we have a previous triangle
    if (lastTerrainTriangle != nullptr) {
        Ray ray(cameraPosition, glm::vec3(0.0f, -1.0f, 0.0f));
        CollisionResult* result = lastTerrainTriangle->intersectRay(&ray);
        
        if (result->collided) {
            float distance = glm::distance(cameraPosition, result->intersectionPoint);
                isGrounded = true;
                terrainHeight = TriangleGeometry::getBarycentricHeightFromWorld(lastTerrainTriangle, result->intersectionPoint);
                std::cout << "from last triangle:  " << terrainHeight << std::endl;
        }

        delete result;
    }

    if (!isGrounded) {
        std::vector<TerrainTriangle*> contactTriangles = currentTerrain->triangleGrid->getTrianglesInArea(cameraMin, cameraMax);
        
        for (const auto& triangle : contactTriangles) {
            // if (triangle == lastTerrainTriangle) continue; // Skip if we already checked this one
            
            Ray ray(cameraPosition, glm::vec3(0.f, -1.f, 0.f));
            CollisionResult* result = triangle->intersectRay(&ray);
            
            if (result->collided) {
                glm::vec3 rayOrigin = cameraPosition; cameraPosition.y += 0.5f;
                isGrounded = true;
                // if (result->intersectionPoint.y > terrainHeight) { std::cout << "found a higher one" << std::endl; }
                terrainHeight = TriangleGeometry::getBarycentricHeightFromWorld(triangle, result->intersectionPoint);
                std::cout << "intersection " << result->intersectionPoint.x << ", " << result->intersectionPoint.y << ", " << result->intersectionPoint.z << std::endl;
                std::cout << "found height " << terrainHeight << std::endl;
                lastTerrainTriangle = triangle;
            }
                
            delete result;
        }
    }

    // Set the camera's grounded status and terrain height
    if (isGrounded) {
        missCount = 0;
        Camera.setGroundedStatus(true);
        Camera.setTerrainHeight(terrainHeight);
    } else if (!isGrounded && missCount < 5) {
        missCount++;
    } else if (!isGrounded && missCount > 5) {
        Camera.setGroundedStatus(false);
    }
}

void CollisionManager::processCollisions(float duration)  {
    // static int iteration = 0;
    // if (iteration % 0 == 0) {
        // checkIntersections();
        // checkProjectileCollisions();
        {
            std::lock_guard lock(taskMutex);
            taskQueue.push([this](){this->checkCameraTerrainCollisions();});
            taskCV.notify_one();
        }
    // } else {
    //     iteration++;
    // }
}

void CollisionManager::processTaskQueue() {
    while (true) {
        std::function<void()> task;
        {
            std::unique_lock lock(taskMutex);
            taskCV.wait(lock, [this]() {
                return !taskQueue.empty();
            });

            task = taskQueue.front();
            taskQueue.pop();
            task();
        }
    }
}

// bool CollisionManager::redundantCheck(std::vector<CollisionPair> pair, CollisionObject* obj1, CollisionObject* obj2) {
//     for (const auto& p : pair) {
//         if (p.obj1 == obj1 && p.obj2 == obj1 || p.obj1 == obj2 && p.obj2 == obj1) return true;
//     }

//     return false;
// }