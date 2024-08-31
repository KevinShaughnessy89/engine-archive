#include "CollisionObject.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"

CollisionObject::CollisionObject(VolumeType narrowBV, VolumeType broadBV) : narrowBV(narrowBV), broadBV(broadBV) {
    switch (narrowBV) {
        case VolumeType::ConvexHull:
            setNarrowBV(new ConvexHull());
            break;
        case VolumeType::OBB:
            setNarrowBV(new OBB());
            break;
        case VolumeType::Plane:
            setNarrowBV(new Plane(
                    glm::vec3(position.x, 0.0f, position.z),          // Point on the plane
                    glm::vec3(position.x + 1.0f, 0.0f, position.z),   // Another point on the X-axis
                    glm::vec3(position.x, 0.0f, position.z + 1.0f)    // A third point towards the Z-axis
                ));
        default:
            std::cout << "invalid narrow volume type" << std::endl;
    }
    switch (broadBV) {
    case VolumeType::ConvexHull:
        setBroadBV(new ConvexHull());
        break;
    case VolumeType::OBB:
        setBroadBV(new OBB());
        break;
    case VolumeType::Plane:
        setBroadBV(new Plane(
                glm::vec3(position.x, 0.0f, position.z),          // Point on the plane
                glm::vec3(position.x + 1.0f, 0.0f, position.z),   // Another point on the X-axis
                glm::vec3(position.x, 0.0f, position.z + 1.0f)    // A third point towards the Z-axis
            ));
    default:
        std::cout << "invalid broad volume type" << std::endl;
    }
}