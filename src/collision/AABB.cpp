#include "AABB.h"
#include "/home/kevinshaughnessy89/engine/src/physics/DynamicObject.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Plane.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ObjectContact.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Model.h"

const std::vector<std::pair<int, int>> AABB::edgeIndices = {
    {0, 1}, {1, 3}, {3, 2}, {2, 0},  // Bottom face
    {4, 5}, {5, 7}, {7, 6}, {6, 4},  // Top face
    {0, 4}, {1, 5}, {2, 6}, {3, 7}   // Vertical edges
};

AABB::AABB() {
    for (int i = 0; i < 8; i++) {
        initialCorners.push_back(glm::vec3(0.0f, 0.0f, 0.0f));
        currentCorners.push_back(glm::vec3(0.0f, 0.0f, 0.0f));
    }
    std::cout << "default constructor: ";
    printData();
    std::cout << std::endl;
}

//     6----7
//    /|   /|
//   2----3 |
//   | 4--|-5
//   |/   |/
//   0----1
AABB::AABB(PhysicsObject& obj) : AABB() {
    // this function creates memory leaks
    if (obj.objectModel != NULL) {
        std::cout << "object: " << obj.UID << std::endl;
        float* max = obj.objectModel->getMaxCoordinates();
        float* min = obj.objectModel->getMinCoordinates();

        for (int i = 0; i < 3; i++) {
            this->max[i] = max[i];
            this->min[i] = min[i];
        }
        // Calculate the range for each axis
        float rangeX = (max[0] - min[0]);
        float rangeY = (max[1] - min[1]);
        float rangeZ = (max[2] - min[2]);

        // Calculate the center using the actual range
        glm::vec3 initialCenter = glm::vec3(
            (max[0] + min[0]) / 2.0f,
            (max[1] + min[1]) / 2.0f,
            (max[2] + min[2]) / 2.0f
        );
        
        // Calculate half-width extents using the range
        this->r[0] = rangeX / 2.0f;
        this->r[1] = rangeY / 2.0f;
        this->r[2] = rangeZ / 2.0f;
        this->currentCenter = initialCenter;
        this->initialCenter = initialCenter;

        initialCorners[0] = glm::vec3(-r[0], -r[1], -r[2]);
        initialCorners[1] = glm::vec3( r[0], -r[1], -r[2]);
        initialCorners[2] = glm::vec3(-r[0],  r[1], -r[2]);
        initialCorners[3] = glm::vec3( r[0],  r[1], -r[2]);
        initialCorners[4] = glm::vec3(-r[0], -r[1],  r[2]);
        initialCorners[5] = glm::vec3( r[0], -r[1],  r[2]);
        initialCorners[6] = glm::vec3(-r[0],  r[1],  r[2]);
        initialCorners[7] = glm::vec3( r[0],  r[1],  r[2]); 
    }
    std::cout << "explicit constructor: ";
    printData();
    std::cout << std::endl;
}

void AABB::update(PhysicsObject& obj) {
    std::cout << "object: " << obj.UID << std::endl;
    currentCenter = initialCenter;
    currentCorners = initialCorners; // gotta reset so model matrix transformation don't over accumulate.
    for (int i = 0; i < this->currentCorners.size(); i++) {
        this->currentCorners[i] = glm::vec3(obj.modelMatrix * glm::vec4(this->currentCorners[i], 1.0f));
    }
    glm::vec3 worldMin = this->currentCorners[0];
    glm::vec3 worldMax = this->currentCorners[0];
    for (const auto& currentCorners : this->currentCorners) {
        worldMin = glm::min(worldMin, currentCorners);
        worldMax = glm::max(worldMax, currentCorners);
    }
    for (int i = 0; i < 3; i++) {
        this->min[i] = worldMin[i];
        this->max[i] = worldMax[i];
    }
    this->currentCenter = glm::vec3(obj.modelMatrix * glm::vec4(this->currentCenter, 1.0f));
    std::cout << "update: ";
    printData();
    std::cout << std::endl;
}

CollisionResult AABB::collideWith(const Shape& other) const {
    return other.collideWithAABB(*this);
}

CollisionResult AABB::collideWithAABB(const AABB& other) const {
    CollisionResult result;
    if (std::abs(other.currentCenter.x - this->currentCenter.x) > (other.r[0] + this->r[0])) { 
        return {false, {}};
    }
    if (std::abs(other.currentCenter.y - this->currentCenter.y) > (other.r[1] + this->r[1])) {
        return {false, {}};
    }
    if (std::abs(other.currentCenter.z - this->currentCenter.z) > (other.r[2] + this->r[2])) {
        return {false, {}};
    }
    return {true, {}};
}

CollisionResult AABB::collideWithPlane(const Plane& plane) const {
    float rProj = (std::abs(plane.normal.x) * this->r[0] + std::abs(plane.normal.y) * this->r[1]
                   + std::abs(plane.normal.z) * this->r[2]);
    float distance = glm::dot(plane.normal, this->currentCenter) - plane.offset;
    bool result = std::abs(distance) <= rProj;

    return {result, {}};
}

CollisionResult AABB::intersectRay(const Ray& ray) const {
    glm::vec3 intersectionPoint = glm::vec3(0.0f);
    float tmin = 0.0f; // set to -TRAVEL_MAX to get first hit on line
    float tmax = 100.0f; //TRAVEL_MAX;

    for (int i = 0; i < 3; i++) {
        // Ray is parallel to slab
        if (std::abs(ray.direction[i]) < Config::EPSILON) {  // small value used to handle precision issues in floating-point comparisons.
        // No hit if origin not within slab
            if (ray.origin[i] < this->min[i] || ray.origin[i] > this->max[i]) return {false, {}};
        }
        float ood = 1.0f / ray.direction[i];
        float t1 = (this->min[i] - ray.origin[i]) * ood;
        float t2 = (this->max[i] - ray.origin[i]) * ood;
        // Make t1 be intersection with near plane, t2 with far plane
        if (t1 > t2) std::swap(t1,t2);

        if (t1 > tmin) tmin = t1;
        if (t2 < tmax) tmax = t2;
        // indicates that the ray's intersection interval with the slabs is empty or invalid.
        if (tmin > tmax) return {false, {}};
    }

    intersectionPoint = ray.origin + ray.direction * tmin;
    return {true, intersectionPoint};
}


void AABB::populateContactManifold(const Shape& other, ContactManifold& manifold, const CollisionResult& result) const {
    other.populateContactManifoldWithAABB(*this, manifold, result);
}


void AABB::populateContactManifoldWithAABB(const AABB& aabb, ContactManifold& manifold, const CollisionResult& result) const {
    return;
}

void AABB::populateContactManifoldWithPlane(const Plane& plane, ContactManifold& manifold, const CollisionResult& result) const {
    int maxContact = 4;
    for (const auto& vertex : this->currentCorners) {
        if (maxContact > 0) {
            // Calculate signed distance from vertex to plane
            float distance = glm::dot(plane.normal, vertex) - plane.offset;
            
            if (glm::epsilonEqual(distance, 0.0f, Config::EPSILON)) {
                // Vertex is very close to the plane
                addContactPoint(manifold, vertex, plane.normal, 0.0f);
                maxContact--;
            } else if (distance < 0) {
                // Vertex is on the "wrong" side of the plane
                addContactPoint(manifold, vertex, plane.normal, -distance);
                maxContact--;
            }
        }
    }
}

void AABB::printData() {
    std::cout << "AABB Data:\n";
    std::cout << "Center: (" << currentCenter.x << ", " << currentCenter.y << ", " << currentCenter.z << ")\n";
    std::cout << "Half-extents (r): (" << r[0] << ", " << r[1] << ", " << r[2] << ")\n";
    std::cout << "Min: (" << min[0] << ", " << min[1] << ", " << min[2] << ")\n";
    std::cout << "Max: (" << max[0] << ", " << max[1] << ", " << max[2] << ")\n";
    
    std::cout << "Corners:\n";
    for (int i = 0; i < 8; i++) {
        std::cout << "  Corner " << i << ": (" 
                  << currentCorners[i].x << ", " << currentCorners[i].y << ", " << currentCorners[i].z << ")\n";
    }
    
    std::cout << "Original Corners:\n";
    for (int i = 0; i < 8; i++) {
        std::cout << "  Original Corner " << i << ": (" 
                  << initialCorners[i].x << ", " << initialCorners[i].y << ", " << initialCorners[i].z << ")\n";
    }
    
    std::cout << "\n";
}



void AABB::projectAABBOntoAxis(glm::vec3& axis, float& max, float& min) const {
    min = max = glm::dot(axis, currentCorners[0]);
    for (const auto& corner : currentCorners) {
        float length = glm::dot(axis, corner);
        max = std::max(length, max);
        min = std::min(length, min);
    }
}

bool AABB::containsPoint(const glm::vec3& point) const {
    return (point.x >= min[0] && point.x <= max[0] &&
            point.y >= min[1] && point.y <= max[1] &&
            point.z >= min[2] && point.z <= max[2]);
}

glm::vec3 AABB::calculateIntersectionNormal(const glm::vec3& worldPoint) const {
    if (currentCorners.size() != 8) {
        return glm::vec3(0.0f);
    }
    const float NORMAL_EPSILON = 0.0001f; // should be a little higher just in case compared to Config::EPSILON
    const int faces[6][4] = {
        {0, 1, 2, 3}, // Front
        {4, 5, 6, 7}, // Back
        {0, 1, 5, 4}, // Top
        {2, 3, 7, 6}, // Bottom
        {0, 3, 7, 4}, // Left
        {1, 2, 6, 5}  // Right
    };
    for (int i = 0; i < 6; ++i) {
        glm::vec3 p0 = currentCorners[faces[i][0]];
        glm::vec3 p1 = currentCorners[faces[i][1]];
        glm::vec3 p2 = currentCorners[faces[i][2]];

        glm::vec3 normal = glm::normalize(glm::cross(p1 - p0, p2 - p0));
        float distance = glm::dot(normal, worldPoint - p0);

        if (std::abs(distance) < NORMAL_EPSILON) {
            // This is the face that was hit
            return normal;
        }
    }
    // If we get here, something went wrong
    return glm::vec3(0.0f);
}

std::vector<glm::vec3> AABB::getEdges() const {
    std::vector<glm::vec3> edges;
    edges.reserve(12);

    // Bottom face
    edges.push_back(currentCorners[1] - currentCorners[0]); // Edge 0
    edges.push_back(currentCorners[3] - currentCorners[1]); // Edge 1
    edges.push_back(currentCorners[2] - currentCorners[3]); // Edge 2
    edges.push_back(currentCorners[0] - currentCorners[2]); // Edge 3

    // Top face
    edges.push_back(currentCorners[5] - currentCorners[4]); // Edge 4
    edges.push_back(currentCorners[7] - currentCorners[5]); // Edge 5
    edges.push_back(currentCorners[6] - currentCorners[7]); // Edge 6
    edges.push_back(currentCorners[4] - currentCorners[6]); // Edge 7

    // Vertical edges
    edges.push_back(currentCorners[4] - currentCorners[0]); // Edge 8
    edges.push_back(currentCorners[5] - currentCorners[1]); // Edge 9
    edges.push_back(currentCorners[6] - currentCorners[2]); // Edge 10
    edges.push_back(currentCorners[7] - currentCorners[3]); // Edge 11

    return edges;
}