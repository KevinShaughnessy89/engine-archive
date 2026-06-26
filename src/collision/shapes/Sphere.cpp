#include "GeometricData.hpp"
#include "core/PrecompiledHeader.hpp"
#include "Sphere.hpp"

#include "collision/ContactManifold.hpp"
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
#include "components/collision/ShapeData.hpp"

Sphere::Sphere() {
}

Sphere::Sphere(glm::vec3 center, float radius) : CollisionShape(center), radius(radius) {
}

void Sphere::defineBoundingVolume(SphereData& sphereData, GeometricData geoData) {
    sphereData.max = geoData.max;
    sphereData.min = geoData.min;

    sphereData.initialCenter = (max + min) / 2.0f;
    sphereData.radius = (max.x - min.x) / 2;
    sphereData.currentCenter = initialCenter;
}

void Sphere::update(Model* model) {
    this->previousCenter = this->currentCenter;
    this->currentCenter = glm::vec3(model->modelMatrix * glm::vec4(this->initialCenter, 1.0f));
}

void Sphere::update(const glm::vec3& newPosition) {
    this->previousCenter = this->currentCenter;
    this->currentCenter = newPosition;
}

void Sphere::render(const ShaderProgram* shader) {
}

CollisionResultPtr Sphere::collideWith(const CollisionShape* other) const {
    return other->collideWithSphere(this);
}

CollisionResultPtr Sphere::collideWithPlane(const PlaneData& plane) const {
    // Implementation
    return new CollisionResult();
}

CollisionResultPtr Sphere::collideWithAABB(const AABBData& aabb) const {
    CollisionResultPtr result = new CollisionResult();

    // find closest point on aabb to sphere
    glm::vec3 closestPoint =
        glm::clamp(this->currentCenter, aabb.currentCenter - aabb.halfExtents,
                   aabb.currentCenter + aabb.halfExtents);

    // Calculate the distance between the sphere center and the closest point on the AABB
    float distance = glm::distance(this->currentCenter, closestPoint);

    // If the distance is less than or equal to the sphere's radius, they intersect
    if (distance < this->radius) {
        result->collided = true;
    }

    return result;
}

CollisionResultPtr Sphere::collideWithTriangle(const Triangle* triangle) const {
    CollisionResultPtr result = new CollisionResult();

    glm::vec3 closestPoint =
        TriangleGeometry::closestPointOnTriangle(triangle, this->currentCenter);
    float distanceSquared = glm::distance2(closestPoint, this->currentCenter);

    if (distanceSquared <= this->radius * this->radius) {
        result->collided = true;
    }

    return result;
}

CollisionResultPtr Sphere::intersectRay(const RayData& ray) const {
    // Implementation
        return new CollisionResult();

}

CollisionResultPtr Sphere::collideWithOBB(const OBBData& obb) const {
    CollisionResultPtr result = new CollisionResult();

    glm::vec3 closestPoint = obb.currentCorners[0];
    float minDistSq = std::numeric_limits<float>::max();

    // Check vertices
    for (const auto& corner : obb.currentCorners) {
        float distSq = glm::distance2(this->currentCenter, corner);
        if (distSq < minDistSq) {
            minDistSq = distSq;
            closestPoint = corner;
        }
    }

    // Check edges
    for (int i = 0; i < 4; ++i) {
        glm::vec3 edgePoint = GeometryObject::closestPointOnLine(
            this->currentCenter, obb.currentCorners[i], obb.currentCorners[(i + 1) % 4]);
        float distSq = glm::distance2(this->currentCenter, edgePoint);
        if (distSq < minDistSq) {
            minDistSq = distSq;
            closestPoint = edgePoint;
        }

        edgePoint = GeometryObject::closestPointOnLine(this->currentCenter, obb.currentCorners[i],
                                                       obb.currentCorners[i + 4]);
        distSq = glm::distance2(this->currentCenter, edgePoint);
        if (distSq < minDistSq) {
            minDistSq = distSq;
            closestPoint = edgePoint;
        }

        edgePoint =
            GeometryObject::closestPointOnLine(this->currentCenter, obb.currentCorners[i + 4],
                                               obb.currentCorners[((i + 1) % 4) + 4]);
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

CollisionResultPtr Sphere::collideWithSphere(const Sphere* other) const {
    CollisionResultPtr result = new CollisionResult();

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

CollisionResultPtr Sphere::collideWithConvexHull(const ConvexHullData& hull) const {
    CollisionResultPtr result = new CollisionResult();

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
                                     const CollisionResultPtr result,
                                     ContactResolver& contactResolver) const {
    other->populateContactManifoldWithSphere(this, manifold, result, contactResolver);
}

void Sphere::populateContactManifoldWithAABB(const AABBData& aabb, ContactManifold& manifold,
                                             const CollisionResultPtr result,
                                             ContactResolver& contactResolver) const {
    // Implementation
}

void Sphere::populateContactManifoldWithSphere(const Sphere* sphere, ContactManifold& manifold,
                                               const CollisionResultPtr result,
                                               ContactResolver& contactResolver) const {
    glm::vec3 delta = sphere->currentCenter - this->currentCenter;
    float distance = glm::length(delta);
    if (distance == 0.0f) return;  // Prevent division by zero

    float penetration = sphere->radius + this->radius - distance;
    if (penetration <= 0.0f) return;  // no contact

    glm::vec3 normal = distance > 0 ? delta / distance : glm::vec3(1, 0, 0);
    glm::vec3 contactOnSphere = this->currentCenter + normal * (this->radius - 0.5f * penetration);

    contactResolver.addContactPoint(manifold, contactOnSphere, normal, penetration, this, sphere);
}

void Sphere::populateContactManifoldWithTriangle(const Triangle& triangle,
                                                 ContactManifold& manifold,
                                                 const CollisionResultPtr result,
                                                 ContactResolver& contactResolver) const {
    // Closest point on triangle to sphere center
    glm::vec3 closest = TriangleGeometry::closestPointOnTriangle(&triangle, currentCenter);

    // Use the triangle normal for physics response
    glm::vec3 normal = triangle.normal;

    // Compute penetration along the triangle normal
    float penetration = radius - glm::dot(currentCenter - closest, normal);
    if (penetration <= 0.0f) return;  // no contact

    // Contact point on the sphere
    glm::vec3 contactOnSphere = currentCenter - normal * radius;

    // Add to manifold
    contactResolver.addContactPoint(manifold, contactOnSphere, normal, penetration, this,
                                    &triangle);
}

void Sphere::populateContactManifoldWithPlane(const PlaneData& plane, ContactManifold& manifold,
                                              const CollisionResultPtr result,
                                              ContactResolver& contactResolver) const {
    // Implementation
}

void Sphere::populateContactManifoldWithConvexHull(const ConvexHull& convexHull,
                                                   ContactManifold& manifold,
                                                   const CollisionResultPtr result,
                                                   ContactResolver& contactResolver) const {
    // Implementation
}

float sweepSpherePoint(const glm::vec3& start, const glm::vec3& dir, const glm::vec3& point,
                       float radius) {
    glm::vec3 m = start - point;
    float b = glm::dot(m, dir);
    float c = glm::dot(m, m) - radius * radius;

    if (c < 0.0f) return 0.0f;  // starting inside sphere
    if (b > 0.0f) return 1.0f;  // moving away

    float discr = b * b - c;
    if (discr < 0.0f) return 1.0f;  // no hit

    return -b - sqrt(discr);  // TOI
}

float sweepSphereEdge(const glm::vec3& start, const glm::vec3& dir, const glm::vec3& A,
                      const glm::vec3& B, float radius) {
    glm::vec3 AB = B - A;
    glm::vec3 AO = start - A;
    glm::vec3 dirCross = glm::cross(dir, AB);
    float len2 = glm::dot(dirCross, dirCross);

    if (len2 < 1e-8f) return 1.0f;  // parallel
    // approximate: project motion onto closest approach (simplified for clarity)
    float t = -glm::dot(glm::cross(AO, AB), dirCross) / len2;
    return glm::clamp(t, 0.0f, 1.0f);
}

CollisionResultPtr Sphere::sphereSweepAgainstTriangle(const Triangle* triangle) const {
    glm::vec3 dir = currentCenter - previousCenter;  // movement vector
    float radius = this->radius;

    CollisionResultPtr result = new CollisionResult();

    // --- Plane test ---
    glm::vec3 planeNormal = triangle->normal;
    glm::vec3 planePoint = triangle->vertices[0];

    float denom = glm::dot(dir, planeNormal);
    if (fabs(denom) > 1e-6f) {
        float dist = glm::dot(planePoint - previousCenter, planeNormal) - radius;
        float toi = dist / denom;

        if (toi >= 0.0f && toi <= 1.0f) {
            glm::vec3 contact = previousCenter + dir * toi - planeNormal * radius;
            if (TriangleGeometry::isPointInTriangle(triangle, contact)) {
                result->collided = true;
                result->t = toi;
                result->contactPoint.position = contact;
                result->contactPoint.normal = planeNormal;
            }
        }
    }

    // --- Edge and vertex tests ---
    for (int i = 0; i < 3; ++i) {
        glm::vec3 A = triangle->vertices[i];
        glm::vec3 B = triangle->vertices[(i + 1) % 3];

        // Edge sweep
        float tEdge = sweepSphereEdge(previousCenter, dir, A, B, radius);
        if (tEdge < result->t) {
            result->t = tEdge;
            result->collided = true;
            result->contactPoint.position = previousCenter + dir * tEdge;  // approximate
            result->contactPoint.normal = glm::normalize((previousCenter + dir * tEdge) - (A + B) * 0.5f);
        }

        // Vertex sweep
        float tVertex = sweepSpherePoint(previousCenter, dir, A, radius);
        if (tVertex < result->t) {
            result->t = tVertex;
            result->collided = true;
            result->contactPoint.position = previousCenter + dir * tVertex;
            result->contactPoint.normal = glm::normalize(result->contactPoint.position - A);
        }
    }

    return result;
}
