#include "Sphere.hpp"

#include "collision/ContactResolver.hpp"
#include "collision/shapes/AABB.hpp"
#include "collision/shapes/ConvexHull.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/shapes/Plane.hpp"
#include "collision/shapes/Ray.hpp"
#include "collision/shapes/Triangle.hpp"
#include "collision/shapes/contact/SphereContactDetails.hpp"
#include "collision/shapes/geometry/GeometryObject.hpp"
#include "collision/shapes/geometry/PlaneGeometry.hpp"
#include "collision/shapes/geometry/SphereGeometry.hpp"
#include "collision/shapes/geometry/TriangleGeometry.hpp"
#include "physics/PhysicsObject.hpp"
#include "rendering/Model.hpp"
#include "rendering/ShaderProgram.hpp"

Sphere::Sphere() {
}

Sphere::Sphere(glm::vec3 center, float radius) : CollisionShape(center), radius(radius) {
}

void Sphere::defineBoundingVolume(GeometricData geoData) {
    this->max = geoData.max;
    this->min = geoData.min;

    initialCenter = glm::vec3{(max.x + min.x) / 2, (max.y + min.y) / 2, (max.z + min.z / 2)};

    currentCenter = initialCenter;
}

void Sphere::update(Model* model) {
    this->currentCenter = glm::vec3(model->modelMatrix * glm::vec4(this->initialCenter, 1.0f));
}

void Sphere::update(const glm::vec3& newPosition) {
    this->currentCenter = newPosition;
}

void Sphere::render(const ShaderProgram* shader) {
}

CollisionResult* Sphere::collideWith(const CollisionShape* other) const {
    return other->collideWithSphere(this);
}

CollisionResult* Sphere::collideWithPlane(const Plane* plane) const {
    // Implementation
}

CollisionResult* Sphere::collideWithAABB(const AABB* aabb) const {
    CollisionResult* result = new CollisionResult();

    // find closest point on aabb to sphere
    glm::vec3 closestPoint =
        glm::clamp(this->currentCenter, aabb->currentCenter - aabb->halfExtents,
                   aabb->currentCenter + aabb->halfExtents);

    // Calculate the distance between the sphere center and the closest point on the AABB
    float distance = glm::distance(this->currentCenter, closestPoint);

    // If the distance is less than or equal to the sphere's radius, they intersect
    if (distance < this->radius) {
        result->collided = true;
    }

    return result;
}

CollisionResult* Sphere::collideWithTriangle(const Triangle* triangle) const {
    CollisionResult* result = new CollisionResult();

    glm::vec3 closestPoint =
        TriangleGeometry::findClosestPointOnTriangle(triangle, this->currentCenter);
    float distanceSquared = glm::distance2(closestPoint, this->currentCenter);

    if (distanceSquared <= this->radius * this->radius) {
        result->collided = true;
    }

    return result;
}

CollisionResult* Sphere::intersectRay(const Ray* ray) const {
    // Implementation
}

CollisionResult* Sphere::collideWithOBB(const OBB* obb) const {
    CollisionResult* result = new CollisionResult();

    glm::vec3 closestPoint = obb->currentCorners[0];
    float minDistSq = std::numeric_limits<float>::max();

    // Check vertices
    for (const auto& corner : obb->currentCorners) {
        float distSq = glm::distance2(this->currentCenter, corner);
        if (distSq < minDistSq) {
            minDistSq = distSq;
            closestPoint = corner;
        }
    }

    // Check edges
    for (int i = 0; i < 4; ++i) {
        glm::vec3 edgePoint = GeometryObject::closestPointOnLine(
            this->currentCenter, obb->currentCorners[i], obb->currentCorners[(i + 1) % 4]);
        float distSq = glm::distance2(this->currentCenter, edgePoint);
        if (distSq < minDistSq) {
            minDistSq = distSq;
            closestPoint = edgePoint;
        }

        edgePoint = GeometryObject::closestPointOnLine(this->currentCenter, obb->currentCorners[i],
                                                       obb->currentCorners[i + 4]);
        distSq = glm::distance2(this->currentCenter, edgePoint);
        if (distSq < minDistSq) {
            minDistSq = distSq;
            closestPoint = edgePoint;
        }

        edgePoint =
            GeometryObject::closestPointOnLine(this->currentCenter, obb->currentCorners[i + 4],
                                               obb->currentCorners[((i + 1) % 4) + 4]);
        distSq = glm::distance2(this->currentCenter, edgePoint);
        if (distSq < minDistSq) {
            minDistSq = distSq;
            closestPoint = edgePoint;
        }
    }

    if (minDistSq <= this->radius * this->radius) {
        result->collided = true;
    }

    return result;
}

CollisionResult* Sphere::collideWithSphere(const Sphere* other) const {
    CollisionResult* result = new CollisionResult();

    // Calculate the square of the distance between the centers
    float distanceSquared = glm::distance2(other->currentCenter, this->currentCenter);

    // Calculate the square of the sum of the radii
    float radiusSquared = (other->radius + this->radius) * (other->radius + this->radius);

    // If the squared distance is less than or equal to the squared sum of radii, the spheres
    // intersect
    if (distanceSquared <= radiusSquared) {
        result->collided = true;
    }

    return result;
}

CollisionResult* Sphere::collideWithConvexHull(const ConvexHull* hull) const {
    CollisionResult* result = new CollisionResult();

    // Test face normals
    for (const auto& face : hull->currentFaces) {
        glm::vec3 normal = face->normal;
        float sphereProjection = glm::dot(this->currentCenter, normal) + this->radius;
        float hullMin = std::numeric_limits<float>::max();
        float hullMax = std::numeric_limits<float>::lowest();

        for (const auto& vertex : hull->vertices) {
            float projection = glm::dot(vertex, normal);
            hullMin = std::min(hullMin, projection);
            hullMax = std::max(hullMax, projection);
        }

        if (sphereProjection < hullMin || sphereProjection > hullMax) {
            return result;  // Separating axis found
        }
    }

    // Test sphere center to hull vertex axes
    for (const auto& vertex : hull->vertices) {
        glm::vec3 axis = vertex - this->currentCenter;
        float distance = glm::length(axis);
        if (distance > this->radius) {
            axis /= distance;  // Normalize
            float sphereProjection = this->radius;
            float hullProjection = 0.0f;

            for (const auto& v : hull->vertices) {
                hullProjection = std::max(hullProjection, glm::dot(v - this->currentCenter, axis));
            }

            if (sphereProjection < hullProjection) {
                return result;  // Separating axis found
            }
        }
    }
    result->collided = true;
    return result;
}

void Sphere::populateContactManifold(const CollisionShape* other, ContactManifold& manifold,
                                     const CollisionResult* result,
                                     ContactResolver& contactResolver) const {
    // Implementation
}

void Sphere::populateContactManifoldWithAABB(const AABB* aabb, ContactManifold& manifold,
                                             const CollisionResult* result,
                                             ContactResolver& contactResolver) const {
    // Implementation
}

void Sphere::populateContactManifoldWithTriangle(const Triangle& triangle,
                                                 ContactManifold& manifold,
                                                 const CollisionResult* result,
                                                 ContactResolver& contactResolver) const {
    std::vector<ContactPoint> candidates;
    // Vertex inside sphere
    for (int i = 0; i < 3; i++) {
        float dist = glm::distance(triangle.vertices[i], currentCenter);
        if (dist <= radius) {
            glm::vec3 contactNormal = glm::normalize(triangle.vertices[i] - currentCenter);
            candidates.push_back(ContactPoint(triangle.vertices[i], contactNormal, dist));
        }

        glm::vec3 closestEdgePoint =
            TriangleGeometry::closestPointOnEdge(&triangle, currentCenter, i);

        if (glm::distance(closestEdgePoint, currentCenter) < radius) {
            candidates.push_back(ContactPoint(closestEdgePoint], contactNormal, dist));
        }
    }

    glm::vec3 centerProjection =
        PlaneGeometry::projectPointOntoPlane(currentCenter, triangle.normal, triangle.planeOffset);

    if (TriangleGeometry::isPointInTriangle(triangle, centerProjection)) {
        float dist = glm::dot(triangle.normal, centerProjection) - triangle.planeOffset;
        if (dist < radius) {
            candidates.push_back(ContactPoint(
                centerProjection,
                glm::dot(contactNormal, sphereCenter - contactPoint) < 0.0f ? -triangle.normal
                                                                            : triangle.normal,
                radius - dist));
        }
    }
}

void Sphere::populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold,
                                              const CollisionResult* result,
                                              ContactResolver& contactResolver) const {
    // Implementation
}

void Sphere::populateContactManifoldWithConvexHull(const ConvexHull& convexHull,
                                                   ContactManifold& manifold,
                                                   const CollisionResult* result,
                                                   ContactResolver& contactResolver) const {
    // Implementation
}