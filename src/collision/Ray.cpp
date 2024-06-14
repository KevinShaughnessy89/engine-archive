#include "Ray.h"

bool isIntersecting(Ray ray, AABB box) {
    // check if position of ray is inside each of the 3 min/max points defined by the box
    if (ray.position.x > box.min[0] && ray.position.x < box.max[0] && ray.position.y > box.min[1] && ray.position.x < box.max[1]
        && ray.position.z > box.min[2] && ray.position.x < box.max[2]) {
        return true; 
    }
        return false;
}