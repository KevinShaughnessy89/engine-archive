#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"

struct BoundingSphere{
    glm::vec3 c, // center
    float r;
};

int TestSphereSphere(BoundingSphere a, BoundingSphere b);
void MostSeparatedPointsOnAABB(int &min, int &max, glm::vec3 pt[], int numPts);
void SphereFromDistantPoints(BoundingSphere &s, glm::vec3 pt[], int numPts);
void SphereOfSphereAndPt(BoundingSphere &s, glm::vec3 &p);
void RitterSphere(BoundingSphere &s, glm::vec3 pt[], int numPts);
