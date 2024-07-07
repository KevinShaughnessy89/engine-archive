#include "BoundingBox.h"

bool isColliding(AABB a, AABB b) {
    if (std::abs(a.center.x - b.center.x) > (a.r[0] + b.r[0])) { 
        return false;
    }
    if (std::abs(a.center.y - b.center.y) > (a.r[1] + b.r[1])) {
        return false;
    }
    if (std::abs(a.center.z - b.center.z) > (a.r[2] + b.r[2])) {
        return false;
    }
    return 1;
}

//     6----7
//    /|   /|
//   2----3 |
//   | 4--|-5
//   |/   |/
//   0----1
  void AABB::generateCornerVectors() {
        corners[0] = glm::vec3(-r[0], -r[1], -r[2]);
        corners[1] = glm::vec3( r[0], -r[1], -r[2]);
        corners[2] = glm::vec3(-r[0],  r[1], -r[2]);
        corners[3] = glm::vec3( r[0],  r[1], -r[2]);
        corners[4] = glm::vec3(-r[0], -r[1],  r[2]);
        corners[5] = glm::vec3( r[0], -r[1],  r[2]);
        corners[6] = glm::vec3(-r[0],  r[1],  r[2]);
        corners[7] = glm::vec3( r[0],  r[1],  r[2]);
}

/*
// Given point p, return point q on (or in) OBB b, closest to p
void ClosestPtPointOBB(glm::vec3 p, OBB b, glm::vec3 &q) {
    glm::vec3 d = p - b.c;
    // Start result at center of box; make steps from there
    q = b.c;
    // For each OBB axis...
    
    for (int i = 0; i < 3; i++) {
    // ...project d onto that axis to get the distance
    // along the axis of d from the box center
    float dist = glm::dot(d, b.u[i]);
    // If distance farther than the box extents, clamp to the box
    if (dist > b.e[i]) dist = b.e[i];
    if (dist < -b.e[i]) dist = -b.e[i];
    // Step that distance along the axis to get world coordinate
    q += dist * b.u[i];
    }
}

// Returns true if sphere s intersects OBB b, false otherwise.
// The point p on the OBB closest to the sphere center is also returned
int TestSphereOBB(Sphere s, OBB b, glm::vec3 &p) {
    // Find point p on OBB closest to sphere center
    ClosestPtPointOBB(s.c, b, p);
    // Sphere and OBB intersect if the (squared) distance from sphere
    // center to point p is less than the (squared) sphere radius
    Vector v = p - s.c;
    return glm::dot(v, v) <= s.r * s.r;
}

int TestOBBOBB(OBB &a, OBB &b) {
    float ra, rb;
    Matrix33 R, AbsR;
    // Compute rotation matrix expressing b in a’s coordinate frame
    for (int i = 0; i < 3; i++)
    for (int j = 0; j < 3; j++)
    R[i][j] = Dot(a.u[i], b.u[j]);
    // Compute translation vector t
    Vector t = b.c - a.c;
    // Bring translation into a’s coordinate frame
    t = Vector(Dot(t, a.u[0]), Dot(t, a.u[2]), Dot(t, a.u[2]));
    // Compute common subexpressions. Add in an epsilon term to
    // counteract arithmetic errors when two edges are parallel and
    // their cross product is (near) null (see text for details)
    for (int i = 0; i < 3; i++)
    for (int j = 0; j < 3; j++)
    AbsR[i][j] = Abs(R[i][j]) + EPSILON;
    // Test axes L = A0, L = A1, L = A2
    for (int i = 0; i < 3; i++) {
    ra = a.e[i];
    rb = b.e[0] * AbsR[i][0] + b.e[1] * AbsR[i][1] + b.e[2] * AbsR[i][2];
    if (Abs(t[i]) > ra + rb) return 0;
    }
    // Test axes L = B0, L = B1, L = B2
    for (int i = 0; i < 3; i++) {
    ra = a.e[0] * AbsR[0][i] + a.e[1] * AbsR[1][i] + a.e[2] * AbsR[2][i];
    rb = b.e[i];
    if (Abs(t[0] * R[0][i] + t[1] * R[1][i] + t[2] * R[2][i]) > ra + rb) return 0;
    }
    // Test axis L = A0 x B0
    ra = a.e[1] * AbsR[2][0] + a.e[2] * AbsR[1][0];
    rb = b.e[1] * AbsR[0][2] + b.e[2] * AbsR[0][1];
    if (Abs(t[2] * R[1][0] - t[1] * R[2][0]) > ra + rb) return 0;
    // Test axis L = A0 x B1
    ra = a.e[1] * AbsR[2][1] + a.e[2] * AbsR[1][1];
    rb = b.e[0] * AbsR[0][2] + b.e[2] * AbsR[0][0];
    if (Abs(t[2] * R[1][1] - t[1] * R[2][1]) > ra + rb) return 0;
    // Test axis L = A0 x B2
    ra = a.e[1] * AbsR[2][2] + a.e[2] * AbsR[1][2];
    rb = b.e[0] * AbsR[0][1] + b.e[1] * AbsR[0][0];
    if (Abs(t[2] * R[1][2] - t[1] * R[2][2]) > ra + rb) return 0;
    // Test axis L = A1 x B0
    ra = a.e[0] * AbsR[2][0] + a.e[2] * AbsR[0][0];
    rb = b.e[1] * AbsR[1][2] + b.e[2] * AbsR[1][1];
    if (Abs(t[0] * R[2][0] - t[2] * R[0][0]) > ra + rb) return 0;
    // Test axis L = A1 x B1
    ra = a.e[0] * AbsR[2][1] + a.e[2] * AbsR[0][1];
    rb = b.e[0] * AbsR[1][2] + b.e[2] * AbsR[1][0];
    if (Abs(t[0] * R[2][1] - t[2] * R[0][1]) > ra + rb) return 0;
    // Test axis L = A1 x B2
    ra = a.e[0] * AbsR[2][2] + a.e[2] * AbsR[0][2];
    rb = b.e[0] * AbsR[1][1] + b.e[1] * AbsR[1][0];
    if (Abs(t[0] * R[2][2] - t[2] * R[0][2]) > ra + rb) return 0;
    // Test axis L = A2 x B0
    ra = a.e[0] * AbsR[1][0] + a.e[1] * AbsR[0][0];
    rb = b.e[1] * AbsR[2][2] + b.e[2] * AbsR[2][1];
    if (Abs(t[1] * R[0][0] - t[0] * R[1][0]) > ra + rb) return 0;
    // Test axis L = A2 x B1
    ra = a.e[0] * AbsR[1][1] + a.e[1] * AbsR[0][1];
    rb = b.e[0] * AbsR[2][2] + b.e[2] * AbsR[2][0];
    if (Abs(t[1] * R[0][1] - t[0] * R[1][1]) > ra + rb) return 0;
    // Test axis L = A2 x B2
    ra = a.e[0] * AbsR[1][2] + a.e[1] * AbsR[0][2];
    rb = b.e[0] * AbsR[2][1] + b.e[1] * AbsR[2][0];
    if (Abs(t[1] * R[0][2] - t[0] * R[1][2]) > ra + rb) return 0;
    // Since no separating axis is found, the OBBs must be intersecting
    return 1;
}
*/