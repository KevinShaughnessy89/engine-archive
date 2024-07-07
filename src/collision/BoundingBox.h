#ifndef _BOUNDINGBOX
#define _BOUNDINGBOX

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"

// region R = { (x, y, z) | |c.x-x|<=rx, |c.y-y|<=ry, |c.z-z|<=rz } CENTER RADIUS REPRESENTATION
// Center-radius representation can be tested as a bounding sphere as well.
struct OBB {
    glm::vec3 c; // center point
    glm::vec3 u[3]; // local x, y, z axes
    glm::vec3 e; // positive half-width extents of OBB along each axis
};

struct AABB {
    glm::vec3 center;
    float r[3]; // halfwidth extents rx ry rz

    float min[3];
    float max[3];
    std::vector<glm::vec3> corners;
    
    void generateCornerVectors();

    AABB() {
        for (int i = 0; i < 7; i++) {
            corners.push_back(glm::vec3(0.0f, 0.0f, 0.0f));
        }
    }
};

bool isColliding(AABB a, AABB b);

inline std::ostream& operator<<(std::ostream& os, const AABB& aabb) {
    os << std::fixed << std::setprecision(2); // Set float precision to 2 decimal places
    
    os << "AABB {\n"
       << "  center: (" << aabb.center.x << ", " << aabb.center.y << ", " << aabb.center.z << ")\n"
       << "  halfwidth extents (r): [" << aabb.r[0] << ", " << aabb.r[1] << ", " << aabb.r[2] << "]\n"
       << "  min: [" << aabb.min[0] << ", " << aabb.min[1] << ", " << aabb.min[2] << "]\n"
       << "  max: [" << aabb.max[0] << ", " << aabb.max[1] << ", " << aabb.max[2] << "]\n"
       << "}";
    
    return os;
}

/*
void ClosestPtPointOBB(glm::vec3 p, OBB b, glm::vec3 &q);
int TestOBBOBB(OBB &a, OBB &b)
*/

#endif