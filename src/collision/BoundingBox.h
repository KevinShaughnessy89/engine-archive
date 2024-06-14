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
    
};

bool isColliding(AABB a, AABB b);

/*
void ClosestPtPointOBB(glm::vec3 p, OBB b, glm::vec3 &q);
int TestOBBOBB(OBB &a, OBB &b)
*/

#endif