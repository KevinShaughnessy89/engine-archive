#include "collision/shapes/OBB.hpp"
#include "physics/DynamicObject.hpp"
#include "collision/shapes/Plane.hpp"
#include "collision/shapes/AABB.hpp"
#include "collision/shapes/Ray.hpp"
#include "collision/shapes/Triangle.hpp"
#include "collision/shapes/CollisionShape.hpp"
#include "collision/ContactResolver.hpp"
#include "rendering/Model.hpp"
#include "rendering/ShaderProgram.hpp"
#include "collision/shapes/ConvexHull.hpp"
#include "collision/shapes/geometry/OBBGeometry.hpp"
#include "collision/shapes/contact/OBBContactDetails.hpp"


//     6----7
//    /|   /|
//   2----3 |
//   | 4--|-5
//   |/   |/
//   0----1
OBB::OBB() {
    initialCorners.resize(8);
    currentCorners.resize(8);
    initialCenter = glm::vec3(0.0f);
    currentCenter = glm::vec3(0.0f);
    min = glm::vec3(0.0f);
    max = glm::vec3(0.0f);
    halfExtents = glm::vec3(0.0f);
}

void OBB::defineBoundingVolume(Model* objectModel) {
    // this function creates memory leaks
    if (objectModel != NULL) {
        float* max = objectModel->getMaxCoordinates();
        float* min = objectModel->getMinCoordinates();
        
        this->min = glm::vec3(min[0], min[1], min[2]);
        this->max = glm::vec3(max[0], max[1], max[2]);

        initialAxes = {
            glm::normalize(glm::vec3(max[0] - min[0], 0.0f, 0.0f)),
            glm::normalize(glm::vec3(0.0f, max[1] - min[1], 0.0f)),
            glm::normalize(glm::vec3(0.0f, 0.0f, max[2] - min[2])),
        };
        
        // Ensure the axes are orthogonal (they should be, but floating-point errors can occur)        initialAxes[2] = glm::cross(axes[0], axes[1]);
        initialAxes[1] = glm::cross(initialAxes[2], initialAxes[0]);

        // Normalize again to ensure unit vectors
        for (auto& axis : initialAxes) {
            axis = glm::normalize(axis);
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
        halfExtents = glm::vec3(
            rangeX / 2.0f,
            rangeY / 2.0f,
            rangeZ / 2.0f
        );

        this->currentCenter = initialCenter;
        this->initialCenter = initialCenter;

        initialCorners[0] = glm::vec3(-halfExtents.x, -halfExtents.y, -halfExtents.z);
        initialCorners[1] = glm::vec3( halfExtents.x, -halfExtents.y, -halfExtents.z);
        initialCorners[2] = glm::vec3(-halfExtents.x,  halfExtents.y, -halfExtents.z);
        initialCorners[3] = glm::vec3( halfExtents.x,  halfExtents.y, -halfExtents.z);
        initialCorners[4] = glm::vec3(-halfExtents.x, -halfExtents.y,  halfExtents.z);
        initialCorners[5] = glm::vec3( halfExtents.x, -halfExtents.y,  halfExtents.z);
        initialCorners[6] = glm::vec3(-halfExtents.x,  halfExtents.y,  halfExtents.z);
        initialCorners[7] = glm::vec3( halfExtents.x,  halfExtents.y,  halfExtents.z);

    } else {
        std::cout << "Warning: Object model is NULL. OBB not fully initialized." << std::endl;
    }

    currentCorners = initialCorners;

}

void OBB::update(PhysicsObject* obj) {
    currentCenter = initialCenter;
    currentCorners = initialCorners; // gotta reset so model matrix transformation don't over accumulate.
    for (int i = 0; i < this->currentCorners.size(); i++) {
        this->currentCorners[i] = glm::vec3(obj->modelMatrix * glm::vec4(this->currentCorners[i], 1.0f));
    }
    glm::vec3 worldMin = this->currentCorners[0];
    glm::vec3 worldMax = this->currentCorners[0];
    for  (const auto& currentCorners : this->currentCorners) {
        worldMin = glm::min(worldMin, currentCorners);
        worldMax = glm::max(worldMax, currentCorners);
    }
    this->currentCenter = glm::vec3(obj->modelMatrix * glm::vec4(this->currentCenter, 1.0f));

    min = glm::vec3(currentCenter.x - halfExtents.x, currentCenter.y - halfExtents.y, currentCenter.z - halfExtents.z);
    max = glm::vec3(currentCenter.x + halfExtents.x, currentCenter.y + halfExtents.y, currentCenter.z + halfExtents.z);
}

void OBB::render(const ShaderProgram* shader) {
    
}

CollisionResult* OBB::collideWith(const CollisionShape* other) const {
    return other->collideWithOBB(this);
}

CollisionResult* OBB::collideWithPlane(const Plane* plane) const {
    CollisionResult* result = new CollisionResult();
    float rProj = (std::abs(plane->normal.x) * this->halfExtents.x + std::abs(plane->normal.y) * this->halfExtents.y
                   + std::abs(plane->normal.z) * this->halfExtents.z);
    float distance = glm::dot(plane->normal, this->currentCenter) - plane->offset;
    result->collided = std::abs(distance) <= rProj;

    return result;
}

CollisionResult* OBB::collideWithAABB(const AABB* aabb) const {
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

CollisionResult* OBB::collideWithTriangle(const Triangle* triangle) const {
    CollisionResult* result = new CollisionResult();
    
    // std::cout << "Starting collision test with triangle" << std::endl;

    std::vector<glm::vec3> axes;

    // for (int i = 0; i < 8; i++) {
    //     std::cout << "Corner " << i << ": " << glm::to_string(this->currentCorners[i]) << std::endl;
    // }

    // OBB axes (normalized)
    std::array<glm::vec3, 3> obbAxes = {
        glm::normalize(this->currentCorners[1] - this->currentCorners[0]),
        glm::normalize(this->currentCorners[2] - this->currentCorners[0]),
        glm::normalize(this->currentCorners[4] - this->currentCorners[0])
    };

    // // Ensure axes are outward-pointing
    // for (auto& axis : obbAxes) {
    //     if (glm::dot(axis, this->currentCorners[0] - currentCenter) < 0) {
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
        if (!OBBGeometry::testAxisSeparation( 
            this,
            axis,
            {   triangle->vertices[0],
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

CollisionResult* OBB::collideWithOBB(const OBB* obb) const {
    // Implementation
}

CollisionResult* OBB::collideWithSphere(const Sphere* sphere) const {
    // Implementation
}

CollisionResult* OBB::collideWithConvexHull(const ConvexHull* hull) const {
    // Implementation
}

void OBB::populateContactManifold(const CollisionShape* other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    // Implementation
}

void OBB::populateContactManifoldWithAABB(const AABB* aabb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    // Implementation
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

void OBB::populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    // Implementation
}
