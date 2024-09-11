#include "CollisionManager.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/shapes/CollisionAABB.hpp"
#include "collision/shapes/Sphere.hpp"
#include "collision/shapes/ConvexHull.hpp"
#include "collision/shapes/TerrainTriangle.hpp"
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



void CollisionManager::initOctTree() {
    
    // Create OctTree root CollisionAABB
    auto worldMinMax = Chunks.calculateWorldBounds();
    glm::vec3 worldMin = worldMinMax.first;
    glm::vec3 worldMax = worldMinMax.second;
    glm::vec3 worldBounds = glm::vec3(
        (worldMax.x + worldMin.x) / 2,
        0.0f, // get the max height,
        (worldMax.z + worldMin.z) / 2
    );
    glm::vec3 halfExtents = glm::vec3(
        (worldMax.x - worldMin.x) / 2,
        0.0f, // get the max height,
        (worldMax.z - worldMin.z) / 2
    );

    CollisionAABB* rootAABB = new CollisionAABB(worldBounds, halfExtents);
    this->octTree = new OctTree(rootAABB);
    
    // Initialize OctTree
    // Insert all Dynamic Objects
    for (const auto& object : Physics.dynamicObjectRegistry) {
        octTree->insert(object);
    }
    // Insert all Static Objects
    for (const auto& object : Physics.staticObjectRegistry) {
        octTree->insert(object);
    }
    // Insert all Terrain Objects
    std::vector<TerrainTriangle*> terrainTriangles = Chunks.getWorldTriangles();
    for (const auto* triangle : terrainTriangles) {
        octTree->insert(triangle);
    }

    
}

void CollisionManager::updateOctTree() {


}
 
std::vector<CollisionPair> CollisionManager::checkIntersections() {

    std::vector<OctTree::Node*> currentNodes = octTree->getNodes();
    std::vector<CollisionPair> results;

    // first check previous frame collision
    if (previousFrameCollisions.size() != 0) {
        for (auto& prev : previousFrameCollisions) {
                CollisionResult* result = prev.obj1->getShape(prev.level)->collideWith(prev.obj2->getShape(prev.level));
                if (result->collided) {
                    prev.level = CollisionLevel::THREE;
                    prev.collisionDuration++;
                    results.push_back(std::move(prev));
                }
            }
        }
    
    // use vector pool
    previousFrameCollisions.clear();

    

    for (auto* node : currentNodes) {
        std::vector<CollisionObject*> thisNodesObjects = node->getObjects();
        // later implement a collision matrix and test performance against this
        for (int i = 0; i < thisNodesObjects.size(); i++) {
            for (int j = 0; j < thisNodesObjects.size() && i !=j; j++) {
                if (!redundantCheck(results, thisNodesObjects[i], thisNodesObjects[j])) {
                    CollisionResult* result = thisNodesObjects[i]->getBoundingSphere()->collideWith(thisNodesObjects[j]->getBoundingSphere());
                    if (result->collided) {
                        results.emplace_back(result, thisNodesObjects[i], thisNodesObjects[j], CollisionLevel::TWO, 1);
                    }
                }
            }
        }
    }

    return results;
}

void CollisionManager::checkProjectileCollisions() {
    for (auto i = Projectiles.projectileRegistry.begin(); i != Projectiles.projectileRegistry.end();) {
        for (auto object : Physics.DynamicObjectRegistry) {
            CollisionResult* result = object->getBV()->intersectRay(&(*i)->m_ray);
            if (result->collided) {
                std::cout << "HIT" << std::endl;
                Physics.applyProjectileForce(result->intersectionPoint, (*i)->m_ray.direction, (*i)->force, object);
            }

            i = Projectiles.clearResource(i);
        }
    }
}

void CollisionManager::checkCameraTerrainCollisions() {

    Terrain* currentTerrain = Chunks.getCurrentTerrain();
    glm::vec3 cameraPosition = Camera.getCameraPosition();

    glm::vec2 cameraMin = glm::vec2(
        cameraPosition.x - 1,
        cameraPosition.z - 1
    );
   glm::vec2 cameraMax = glm::vec2(
        cameraPosition.x + 1,
        cameraPosition.z + 1
    );

    std::vector<TerrainTriangle*> contactTriangles = currentTerrain->meshGrid->getTrianglesInArea(cameraMin, cameraMax);
    bool collisionDetected = false;
    for (const auto& triangle : contactTriangles) {

        CollisionResult* result = triangle->collideWithSphere(cameraPosition, Camera.sphereRadius);
        if (result->collided) {
            Camera.setTerrainHeight(currentTerrain->getTerrainHeight(cameraPosition, triangle));
            collisionDetected = true;
            delete result;
            result = nullptr;
            break;
        }

        delete result;
        result = nullptr;
    }

    Camera.setGroundedStatus(collisionDetected);
}

void CollisionManager::ProcessCollisions(float duration)  {
    static int iteration = 0;
    if (iteration == 3) {
        checkIntersections();
        checkProjectileCollisions();
        checkCameraTerrainCollisions();
        iteration = 0;  
    } else {
        iteration++;
    }
}

bool CollisionManager::redundantCheck(std::vector<CollisionPair> pair, CollisionObject* obj1, CollisionObject* obj2) {
    for (const auto& p : pair) {
        if (p.obj1 == obj1 && p.obj2 == obj1 || p.obj1 == obj2 && p.obj2 == obj1) return true;
    }

    return false;
}