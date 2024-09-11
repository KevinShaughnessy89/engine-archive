#include "OBB.hpp"
#include "physics/DynamicObject.hpp"
#include "collision/shapes/Plane.hpp"
#include "collision/shapes/CollisionAABB.hpp"
#include "collision/shapes/Ray.hpp"
#include "collision/shapes/Triangle.hpp"
#include "collision/shapes/CollisionShape.hpp"
#include "collision/ContactResolver.hpp"
#include "rendering/Model.hpp"
#include "rendering/ShaderProgram.hpp"
#include "collision/shapes/ConvexHull.hpp"
#include "collision/shapes/contact/OBBContactDetails.hpp"


//     6----7
//    /|   /|
//   2----3 |
//   | 4--|-5
//   |/   |/
//   0----1
OBB::OBB() {

}

CollisionResult* OBB::collideWith(const CollisionShape* other) const {
    return other->collideWithOBB(this);
}

CollisionResult* OBB::collideWithAABB(const CollisionAABB* aabb) const {
    CollisionResult* result = new CollisionResult();
    if (std::abs(aabb->currentCenter.x - this->currentCenter.x) > (aabb->halfExtents.x + this->halfExtents.x)) { 
        return result;
    }
    if (std::abs(aabb->currentCenter.y - this->currentCenter.y) > (aabb->halfExtents.y + this->halfExtents.y)) {
        return result;
    }
    if (std::abs(aabb->currentCenter.z - this->currentCenter.z) > (aabb->halfExtents.z + this->halfExtents.z)) {
        return result;
    }
    result->collided = true;
    return result;
}

CollisionResult* OBB::collideWithPlane(const Plane* plane) const {
    CollisionResult* result = new CollisionResult();
    float rProj = (std::abs(plane->normal.x) * this->halfExtents.x + std::abs(plane->normal.y) * this->halfExtents.y
                   + std::abs(plane->normal.z) * this->halfExtents.z);
    float distance = glm::dot(plane->normal, this->currentCenter) - plane->offset;
    result->collided = std::abs(distance) <= rProj;

    return result;
}

CollisionResult* OBB::collideWithTriangle(const Triangle* triangle) const {
    CollisionResult* result = new CollisionResult();
    
    // std::cout << "Starting collision test with triangle" << std::endl;

    std::vector<glm::vec3> axes;

    // for (int i = 0; i < 8; i++) {
    //     std::cout << "Corner " << i << ": " << glm::to_string(currentCorners[i]) << std::endl;
    // }

    // OBB axes (normalized)
    std::array<glm::vec3, 3> obbAxes = {
        glm::normalize(currentCorners[1] - currentCorners[0]),
        glm::normalize(currentCorners[2] - currentCorners[0]),
        glm::normalize(currentCorners[4] - currentCorners[0])
    };

    // // Ensure axes are outward-pointing
    // for (auto& axis : obbAxes) {
    //     if (glm::dot(axis, currentCorners[0] - currentCenter) < 0) {
    //         axis = -axis;
    //         // std::cout << "flipped an axis" << std::endl;
    //     }
    // }

    axes.insert(axes.end(), obbAxes.begin(), obbAxes.end());
    
    // Triangle normal
    axes.push_back(triangle->normal);
    // std::cout << "Triangle normal: " << glm::to_string(-triangle->normal) << std::endl;

    // std::cout << "OBB Edges:" << std::endl;
    // for (int i = 0; i < 3; ++i) {
    //     std::cout << "Edge " << i << ": " << glm::to_string(obbAxes[i]) << std::endl;
    // }

    // Cross products of OBB edges and triangle edges
    std::array<glm::vec3, 3> triEdges = {
        triangle->vertices[1] - triangle->vertices[0],
        triangle->vertices[2] - triangle->vertices[1],
        triangle->vertices[0] - triangle->vertices[2]
    };

    // std::cout << "Triangle Edges:" << std::endl;
    // for (int i = 0; i < 3; ++i) {
    //     std::cout << "Edge " << i << ": " << glm::to_string(triEdges[i]) << std::endl;
    // }

    for (const auto& obbAxis : obbAxes) {
        for (const auto& triEdge : triEdges) {
            glm::vec3 crossProduct = glm::cross(obbAxis, triEdge);
            float length = glm::length(crossProduct);
            if (length > 1e-6f) {
                axes.push_back(crossProduct / length);
            }
        }
    }

    // for (int i = 0; i < axes.size(); i++) {
    //     std::cout << "axis " << i << ": " << glm::to_string(axes[i]) << std::endl;
    // }

    // Test all axes
    // std::cout << "Testing separation axes:" << std::endl;
    for (const auto& axis : axes) {
        // std::cout << "Testing axis: " << glm::to_string(axis) << std::endl;
        if (!testAxisSeparation(
                axis, {
                    triangle->vertices[0],
                    triangle->vertices[1],
                    triangle->vertices[2]
            })) {
                return result; // Separating axis found, no intersection
        }
    }

    // std::cout << "No separating axis found, objects intersect" << std::endl;
    result->collided = true;
    return result; // No separating axis found, objects intersect
}

CollisionResult* OBB::intersectRay(const Ray* ray) const {
    glm::vec3 intersectionPoint = glm::vec3(0.0f);
    float tmin = 0.0f; // set to -TRAVEL_MAX to get first hit on line
    float tmax = 100.0f; //TRAVEL_MAX;
    CollisionResult* result = new CollisionResult();

    for (int i = 0; i < 3; i++) {
        // Ray is parallel to slab
        if (std::abs(ray->direction[i]) < Config::EPSILON) {  // small value used to handle precision issues in floating-point comparisons.
        // No hit if origin not within slab
            if (ray->origin[i] < this->min[i] || ray->origin[i] > this->max[i]) return result;
        }
        float ood = 1.0f / ray->direction[i];
        float t1 = (this->min[i] - ray->origin[i]) * ood;
        float t2 = (this->max[i] - ray->origin[i]) * ood;
        // Make t1 be intersection with near plane, t2 with far plane
        if (t1 > t2) std::swap(t1,t2);

        if (t1 > tmin) tmin = t1;
        if (t2 < tmax) tmax = t2;
        // indicates that the ray's intersection interval with the slabs is empty or invalid.
        if (tmin > tmax) return result;
    }
    
    result->collided = true;
    result->intersectionPoint = ray->origin + ray->direction * tmin;
    return result;
}


void OBB::populateContactManifold(const CollisionShape* other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    // other->populateContactManifoldWithOBB(this, manifold, result, contactResolver);
}


void OBB::populateContactManifoldWithAABB(const CollisionAABB* aabb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    return;
}

void OBB::populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    int maxContact = 4;
    
    // face-plane detection:

    // vertex-plane detection 
    for (const auto& vertex : this->currentCorners) {
        if (maxContact > 0) {
            // Calculate signed distance from vertex to plane
            float distance = glm::dot(plane->normal, vertex) - plane->offset;
            
            if (glm::epsilonEqual(distance, 0.0f, Config::EPSILON)) {
                // Vertex is very close to the plane
                contactResolver.addContactPoint(manifold, vertex, plane->normal, 0.0f, this, plane);
                maxContact--;
            } else if (distance < 0) {
                // Vertex is on the "wrong" side of the plane
                contactResolver.addContactPoint(manifold, vertex, plane->normal, -distance, this, plane);
                maxContact--;
            }
        }
    }
}

void OBB::printData() {
    std::cout << "OBB Data:\n";
    std::cout << "Center: (" << currentCenter.x << ", " << currentCenter.y << ", " << currentCenter.z << ")\n";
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

const ContactDetails& OBB::Calculator() const { 
    return *calculator;
}  