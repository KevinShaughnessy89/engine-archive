#include "Ray.h"
#include "OBB.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ContactResolver.h"

CollisionResult* Ray::intersectRay(const Shape& other) const {
    return other.intersectRay(*this);
}

// CollisionResult* Ray::collideWithPlane(const Plane& other) const {
//     return {false, {}};
// }


// void Ray::update(PhysicsObject& physicsObject) {
//     return;
// }