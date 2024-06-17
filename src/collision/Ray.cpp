#include "Ray.h"
#include <algorithm>

const float TRAVEL_MAX = 1000.0f;
const float EPSILON = 1 / 1e6;

// Plane computePlane(glm::vec3 a, glm::vec3 b, glm::vec3 c) { 
//     Plane p;
//     p.normal = glm::normalize(glm::dot(b-a, c-a));
//     p.point = glm::dot(p.normal, a);
//     return p;
// }

// tmin: intersection distance, q: point of intersection
bool intersectRayAABB(Ray ray, AABB box, float& tmin, glm::vec3& q) {
    tmin = -TRAVEL_MAX; // set to -TRAVEL_MAX to get first hit on line
    float tmax = TRAVEL_MAX;

    for (int i = 0; i < 3; i++) {
        // Ray is parallel to slab
        if (std::abs(ray.direction[i]) < EPSILON) {  // small value used to handle precision issues in floating-point comparisons.
        // No hit if origin not within slab
            if (ray.origin[i] < box.min[i] || ray.origin[i] > box.max[i]) return false;
        }
        float ood = 1.0f / ray.direction[i];
        float t1 = (box.min[i] - ray.origin[i]) * ood;
        float t2 = (box.max[i] - ray.origin[i]) * ood;
        // Make t1 be intersection with near plane, t2 with far plane
        if (t1 > t2) std::swap(t1,t2);

        if (t1 > tmin) tmin = t1;
        if (t2 < tmax) tmax = t2;
        // indicates that the ray's intersection interval with the slabs is empty or invalid.
        if (tmin > tmax) return false;
    }

    q = ray.origin + ray.direction * tmin;
    return true;
}