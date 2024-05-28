

// region R = { (x, y, z) | |c.x-x|<=rx, |c.y-y|<=ry, |c.z-z|<=rz } CENTER RADIUS REPRESENTATION
// Center-radius representation can be tested as a bounding sphere as well.
struct BoundingBox {
    glm::vec3 c, // center point
    glm::vec3 u[3]; // local x, y, z axes
    glm::vec3 e // positive half-width extents of OBB along each axis
};

int TestOBBOBB(OBB &a, OBB &b)