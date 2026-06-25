#include "core/PrecompiledHeader.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/ContactManifold.hpp"
#include "collision/ContactResolver.hpp"
#include "collision/shapes/AABB.hpp"
#include "collision/shapes/CollisionShape.hpp"
#include "collision/shapes/ConvexHull.hpp"
#include "collision/shapes/Plane.hpp"
#include "collision/shapes/Ray.hpp"
#include "collision/shapes/Triangle.hpp"
#include "collision/shapes/contact/OBBContactDetails.hpp"
#include "collision/shapes/geometry/BoxGeometry.hpp"
#include "collision/shapes/geometry/OBBGeometry.hpp"
#include "physics/DynamicObject.hpp"
#include "rendering/Model.hpp"
#include "rendering/ShaderProgram.hpp"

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

void OBB::defineBoundingVolume(GeometricData geoData) {
    this->max = geoData.max;
    this->min = geoData.min;

    initialAxes = {
        glm::normalize(glm::vec3(max.x - min.x, 0.0f, 0.0f)),
        glm::normalize(glm::vec3(0.0f, max.y - min.y, 0.0f)),
        glm::normalize(glm::vec3(0.0f, 0.0f, max.z - min.z)),
    };

    // Ensure the axes are orthogonal (they should be, but floating-point errors can occur)
    // initialAxes[2] = glm::cross(axes[0], axes[1]);
    initialAxes[1] = glm::cross(initialAxes[2], initialAxes[0]);

    // Normalize again to ensure unit vectors
    for (auto& axis : initialAxes) {
        axis = glm::normalize(axis);
    }

    // Calculate the range for each axis
    float rangeX = (max.x - min.x);
    float rangeY = (max.y - min.y);
    float rangeZ = (max.z - min.z);

    // Calculate the currentCenter using the actual range
    glm::vec3 initialCenter =
        glm::vec3((max.x + min.x) / 2.0f, (max.y + min.y) / 2.0f, (max.z + min.z) / 2.0f);

    // Calculate half-width obb->halfExtents using the range
    halfExtents = glm::vec3(rangeX / 2.0f, rangeY / 2.0f, rangeZ / 2.0f);

    this->currentCenter = initialCenter;
    this->initialCenter = initialCenter;

    initialCorners[0] = glm::vec3(-halfExtents.x, -halfExtents.y, -halfExtents.z);
    initialCorners[1] = glm::vec3(halfExtents.x, -halfExtents.y, -halfExtents.z);
    initialCorners[2] = glm::vec3(-halfExtents.x, halfExtents.y, -halfExtents.z);
    initialCorners[3] = glm::vec3(halfExtents.x, halfExtents.y, -halfExtents.z);
    initialCorners[4] = glm::vec3(-halfExtents.x, -halfExtents.y, halfExtents.z);
    initialCorners[5] = glm::vec3(halfExtents.x, -halfExtents.y, halfExtents.z);
    initialCorners[6] = glm::vec3(-halfExtents.x, halfExtents.y, halfExtents.z);
    initialCorners[7] = glm::vec3(halfExtents.x, halfExtents.y, halfExtents.z);

    currentCorners = initialCorners;
}

void OBB::update(Model* model) {
    currentCenter = initialCenter;
    currentCorners =
        initialCorners;  // gotta reset so model matrix transformation don't over accumulate.
    for (int i = 0; i < this->currentCorners.size(); i++) {
        this->currentCorners[i] =
            glm::vec3(model->modelMatrix * glm::vec4(this->currentCorners[i], 1.0f));
    }
    glm::vec3 worldMin = this->currentCorners[0];
    glm::vec3 worldMax = this->currentCorners[0];
    for (const auto& currentCorners : this->currentCorners) {
        worldMin = glm::min(worldMin, currentCorners);
        worldMax = glm::max(worldMax, currentCorners);
    }
    this->currentCenter = glm::vec3(model->modelMatrix * glm::vec4(this->currentCenter, 1.0f));

    min = glm::vec3(currentCenter.x - halfExtents.x, currentCenter.y - halfExtents.y,
                    currentCenter.z - halfExtents.z);
    max = glm::vec3(currentCenter.x + halfExtents.x, currentCenter.y + halfExtents.y,
                    currentCenter.z + halfExtents.z);

    glm::mat3 rotationOnly = glm::mat3(model->modelMatrix);  // strips translation
    currentAxes[0] = rotationOnly[0];                        // x-axis
    currentAxes[1] = rotationOnly[1];                        // y-axis
    currentAxes[2] = rotationOnly[2];                        // z-axis
}

void OBB::render(const ShaderProgram* shader) {
}

CollisionResultPtr OBB::collideWith(const CollisionShape* other) const {
    return other->collideWithOBB(this);
}

CollisionResultPtr OBB::collideWithPlane(const Plane* plane) const {
    CollisionResultPtr result = new CollisionResult();
    float rProj = (std::abs(plane->normal.x) * this->halfExtents.x +
                   std::abs(plane->normal.y) * this->halfExtents.y +
                   std::abs(plane->normal.z) * this->halfExtents.z);
    float distance = glm::dot(plane->normal, this->currentCenter) - plane->offset;
    result->collided = std::abs(distance) <= rProj;

    return result;
}

CollisionResultPtr OBB::collideWithAABB(const AABB* aabb) const {
    CollisionResultPtr result = new CollisionResult();
    if (std::abs(aabb->currentCenter.x - this->currentCenter.x) >
        (aabb->halfExtents.x + this->halfExtents.x)) {
        return result;
    }
    if (std::abs(aabb->currentCenter.y - this->currentCenter.y) >
        (aabb->halfExtents.y + this->halfExtents.y)) {
        return result;
    }
    if (std::abs(aabb->currentCenter.z - this->currentCenter.z) >
        (aabb->halfExtents.z + this->halfExtents.z)) {
        return result;
    }
    result->collided = true;
    return result;
}

CollisionResultPtr OBB::collideWithTriangle(const Triangle* triangle) const {
    CollisionResultPtr result = new CollisionResult();

    // std::cout << "Starting collision test with triangle" << std::endl;

    std::vector<glm::vec3> axes;

    // for (int i = 0; i < 8; i++) {
    //     std::cout << "Corner " << i << ": " << glm::to_string(this->currentCorners[i]) <<
    //     std::endl;
    // }

    // OBB axes (normalized)
    std::array<glm::vec3, 3> obbAxes = {
        glm::normalize(this->currentCorners[1] - this->currentCorners[0]),
        glm::normalize(this->currentCorners[2] - this->currentCorners[0]),
        glm::normalize(this->currentCorners[4] - this->currentCorners[0])};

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
    std::array<glm::vec3, 3> triEdges = {triangle->vertices[1] - triangle->vertices[0],
                                         triangle->vertices[2] - triangle->vertices[1],
                                         triangle->vertices[0] - triangle->vertices[2]};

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
                this, axis,
                {triangle->vertices[0], triangle->vertices[1], triangle->vertices[2]})) {
            return result;  // Separating axis found, no intersection
        }
    }

    // std::cout << "No separating axis found, objects intersect" << std::endl;
    result->collided = true;
    return result;  // No separating axis found, objects intersect
}

CollisionResultPtr OBB::intersectRay(const Ray* ray) const {
    glm::vec3 intersectionPoint = glm::vec3(0.0f);
    float tmin = 0.0f;    // set to -TRAVEL_MAX to get first hit on line
    float tmax = 100.0f;  // TRAVEL_MAX;
    CollisionResultPtr result = new CollisionResult();

    for (int i = 0; i < 3; i++) {
        // Ray is parallel to slab
        if (std::abs(ray->direction[i]) <
            Config::EPSILON) {  // small value used to handle precision issues in floating-point
                                // comparisons.
                                // No hit if origin not within slab
            if (ray->origin[i] < this->min[i] || ray->origin[i] > this->max[i]) return result;
        }
        float ood = 1.0f / ray->direction[i];
        float t1 = (this->min[i] - ray->origin[i]) * ood;
        float t2 = (this->max[i] - ray->origin[i]) * ood;
        // Make t1 be intersection with near plane, t2 with far plane
        if (t1 > t2) std::swap(t1, t2);

        if (t1 > tmin) tmin = t1;
        if (t2 < tmax) tmax = t2;
        // indicates that the ray's intersection interval with the slabs is empty or invalid.
        if (tmin > tmax) return result;
    }

    result->collided = true;
    result->contactPoint.position = ray->origin + ray->direction * tmin;
    return result;
}

CollisionResultPtr OBB::collideWithOBB(const OBB* obb) const {
    // Implementation
        return new CollisionResult();

}

CollisionResultPtr OBB::collideWithSphere(const Sphere* sphere) const {
    // Implementation
        return new CollisionResult();

}

CollisionResultPtr OBB::collideWithConvexHull(const ConvexHull* hull) const {
    // Implementation
        return new CollisionResult();

}

void OBB::populateContactManifoldWithTriangle(const Triangle& triangle, ContactManifold& manifold,
                                              const CollisionResultPtr result,
                                              ContactResolver& contactResolver) const {
    std::cout << "Populating contact manifold for OBB-Triangle collision" << std::endl;
    // Compute triangle normal and edges
    glm::vec3 edge1 = triangle.vertices[1] - triangle.vertices[0];
    glm::vec3 edge2 = triangle.vertices[2] - triangle.vertices[0];
    glm::vec3 triangleNormal = glm::normalize(glm::cross(edge1, edge2));

    // Test all potential separating axes using SAT (Separated Axis Theorem)
    std::vector<glm::vec3> testAxes;

    // Add OBB face normals
    testAxes.push_back(currentAxes[0]);
    testAxes.push_back(currentAxes[1]);
    testAxes.push_back(currentAxes[2]);

    // Add triangle normal
    testAxes.push_back(triangleNormal);

    // Add cross products of OBB edges with triangle edges
    glm::vec3 triangleEdges[3] = {edge1, edge2, triangle.vertices[0] - triangle.vertices[2]};
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            glm::vec3 crossProduct = glm::cross(currentAxes[i], triangleEdges[j]);
            if (glm::length(crossProduct) > 1e-6f) {  // Avoid near-zero vectors
                testAxes.push_back(glm::normalize(crossProduct));
            }
        }
    }

    // Find the axis with minimum overlap (MTV - Minimum Translation Vector)
    float minOverlap = std::numeric_limits<float>::max();
    glm::vec3 separatingAxis;
    bool separated = false;

    for (const glm::vec3& axis : testAxes) {
        float obbMin, obbMax, triMin, triMax, overlap;

        BoxGeometry::projectOBBOntoAxis(this, axis, obbMin, obbMax);
        BoxGeometry::projectTriangleOntoAxis(triangle.vertices[0], triangle.vertices[1],
                                             triangle.vertices[2], axis, triMin, triMax);

        if (!BoxGeometry::projectionsOverlap(obbMin, obbMax, triMin, triMax, overlap)) {
            separated = true;
            break;
        }

        if (overlap < minOverlap) {
            minOverlap = overlap;
            separatingAxis = axis;

            // Ensure normal points from OBB to triangle
            glm::vec3 triangleCenter =
                (triangle.vertices[0] + triangle.vertices[1] + triangle.vertices[2]) / 3.0f;
            glm::vec3 obbToTri = triangleCenter - currentCenter;
            if (glm::dot(separatingAxis, obbToTri) < 0) {
                separatingAxis = -separatingAxis;
            }
        }
    }

    if (separated) {
        return;  // No collision
    }

    // Generate contact points
    // Strategy: Find triangle vertices inside OBB, then find OBB vertices inside triangle,
    // then find edge-edge intersection points

    // 1. Check triangle vertices inside OBB
    glm::vec3 triangleVerts[3] = {triangle.vertices[0], triangle.vertices[1], triangle.vertices[2]};
    for (int i = 0; i < 3; i++) {
        if (BoxGeometry::isPointInside(this, triangleVerts[i])) {
            glm::vec3 normal;
            float penetration;
            BoxGeometry::getPointPenetration(this, triangleVerts[i], normal, penetration);
            std::cout << "added triangle vertex to contact manifold" << std::endl;
            contactResolver.addContactPoint(manifold, triangleVerts[i], normal, penetration, this,
                                            &triangle);
        }
    }

    for (int i = 0; i < 8; i++) {
        // Check if OBB vertex is inside triangle using barycentric coordinates
        glm::vec3 v = currentCorners[i];
        glm::vec3 v0v1 = triangle.vertices[1] - triangle.vertices[0];
        glm::vec3 v0v2 = triangle.vertices[2] - triangle.vertices[0];
        glm::vec3 v0v = v - triangle.vertices[0];

        float dot00 = glm::dot(v0v2, v0v2);
        float dot01 = glm::dot(v0v2, v0v1);
        float dot02 = glm::dot(v0v2, v0v);
        float dot11 = glm::dot(v0v1, v0v1);
        float dot12 = glm::dot(v0v1, v0v);

        float invDenom = 1.0f / (dot00 * dot11 - dot01 * dot01);
        float u = (dot11 * dot02 - dot01 * dot12) * invDenom;
        float w = (dot00 * dot12 - dot01 * dot02) * invDenom;

        if (u >= 0 && w >= 0 && u + w <= 1) {
            std::cout << "barycentric test passed" << std::endl;
            // Point is inside triangle, check if it's on the correct side
            glm::vec3 pointToTrianglePlane = v - triangle.vertices[0];
            float distanceToPlane = glm::dot(pointToTrianglePlane, triangleNormal);

            if (std::abs(distanceToPlane) < minOverlap) {
                std::cout << "Added OBB vertex to contact manifold" << std::endl;
                contactResolver.addContactPoint(manifold, v, triangleNormal,
                                                std::abs(distanceToPlane), this, &triangle);
            }
        }
    }

    // 3. If we have few contact points, try edge-edge intersections
    if (manifold.contacts.size() < 2) {
        // Find the closest point on triangle to OBB currentCenter
        glm::vec3 closestOnTriangle = triangle.vertices[0];  // Start with first vertex
        float minDistSq =
            glm::dot(triangle.vertices[0] - currentCenter, triangle.vertices[0] - currentCenter);

        // Check other vertices
        float dist1 =
            glm::dot(triangle.vertices[1] - currentCenter, triangle.vertices[1] - currentCenter);
        float dist2 =
            glm::dot(triangle.vertices[2] - currentCenter, triangle.vertices[2] - currentCenter);

        if (dist1 < minDistSq) {
            closestOnTriangle = triangle.vertices[1];
            minDistSq = dist1;
        }
        if (dist2 < minDistSq) {
            closestOnTriangle = triangle.vertices[2];
            minDistSq = dist2;
        }

        // Check closest points on edges
        glm::vec3 edges[3] = {triangle.vertices[1] - triangle.vertices[0],
                              triangle.vertices[2] - triangle.vertices[1],
                              triangle.vertices[0] - triangle.vertices[2]};
        glm::vec3 edgeStarts[3] = {triangle.vertices[0], triangle.vertices[1],
                                   triangle.vertices[2]};

        for (int i = 0; i < 3; i++) {
            glm::vec3 toCenter = currentCenter - edgeStarts[i];
            float t = glm::dot(toCenter, edges[i]) / glm::dot(edges[i], edges[i]);
            t = std::max(0.0f, std::min(1.0f, t));

            glm::vec3 pointOnEdge = edgeStarts[i] + edges[i] * t;
            float distSq = glm::dot(pointOnEdge - currentCenter, pointOnEdge - currentCenter);

            if (distSq < minDistSq) {
                closestOnTriangle = pointOnEdge;
                minDistSq = distSq;
            }
        }

        // Get closest point on OBB to the closest triangle point
        glm::vec3 closestOnOBB = BoxGeometry::getClosestPointOnOBB(this, closestOnTriangle);
        glm::vec3 contactVector = closestOnTriangle - closestOnOBB;
        float contactDistance = glm::length(contactVector);

        if (contactDistance > 1e-6f && contactDistance < minOverlap && manifold.contacts.empty()) {
            glm::vec3 contactNormal = glm::normalize(contactVector);
            glm::vec3 contactPoint = (closestOnOBB + closestOnTriangle) * 0.5f;
            std::cout << "Added edge-edge contact to manifold" << std::endl;
            contactResolver.addContactPoint(manifold, contactPoint, contactNormal, contactDistance,
                                            this, &triangle);
        }
    }

    // Ensure we don't have too many contact points (limit to 4 for stability)
    if (manifold.contacts.size() > 4) {
        // Keep the 4 points with maximum penetration
        std::sort(manifold.contacts.begin(), manifold.contacts.end(),
                  [](const ContactPoint* a, const ContactPoint* b) {
                      return a->penetrationDepth > b->penetrationDepth;
                  });
        manifold.contacts.resize(4);
    }
}

void OBB::populateContactManifold(const CollisionShape* other, ContactManifold& manifold,
                                  const CollisionResultPtr result,
                                  ContactResolver& contactResolver) const {
    return other->populateContactManifoldWithOBB(this, manifold, result, contactResolver);
}

void OBB::populateContactManifoldWithAABB(const AABB* aabb, ContactManifold& manifold,
                                          const CollisionResultPtr result,
                                          ContactResolver& contactResolver) const {
    // Implementation
}

void OBB::populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold,
                                           const CollisionResultPtr result,
                                           ContactResolver& contactResolver) const {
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
                contactResolver.addContactPoint(manifold, vertex, plane->normal, -distance, this,
                                                plane);
                maxContact--;
            }
        }
    }
}

void OBB::populateContactManifoldWithConvexHull(const ConvexHull& convexHull,
                                                ContactManifold& manifold,
                                                const CollisionResultPtr result,
                                                ContactResolver& contactResolver) const {
    // Implementation
}
