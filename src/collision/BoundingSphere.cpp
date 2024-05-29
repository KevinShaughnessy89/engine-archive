#include "BoundingSphere.h"

int TestSphereSphere(BoundingSphere a, BoundingSphere b) {
    // Calculate squared distance between centers
    glm::vec2 d = glm::vec2(a.c - b.c);
    float dist2 = glm::dot(d, d);
    // Spheres intersect if squared distance is less than squared sum of radii
    float radiusSum = a.r + b.r;
    return dist2 <= radiusSum * radiusSum;
}

// Compute indices to the two most separated points of the (up to) six points
// defining the AABB encompassing the point set. Return these as min and max.
void MostSeparatedPointsOnAABB(int &min, int &max, glm::vec3 pt[], int numPts) {
    
    // First find most extreme points along principal axes
    int minx = 0, maxx = 0, miny = 0, maxy = 0, minz = 0, maxz = 0;
    for (int i = 1; i < numPts; i++) {
        if (pt[i].x < pt[minx].x) minx = i;
        if (pt[i].x > pt[maxx].x) maxx = i;
        if (pt[i].y < pt[miny].y) miny = i;
        if (pt[i].y > pt[maxy].y) maxy = i;
        if (pt[i].z < pt[minz].z) minz = i;
        if (pt[i].z > pt[maxz].z) maxz = i;
    }

    // Compute the squared distances for the three pairs of points
    float dist2x = glm::dot(pt[maxx] - pt[minx], pt[maxx] - pt[minx]);
    float dist2y = glm::dot(pt[maxy] - pt[miny], pt[maxy] - pt[miny]);
    float dist2z = glm::dot(pt[maxz] - pt[minz], pt[maxz] - pt[minz]);
    // Pick the pair (min,max) of points most distant
    min = minx;
    max = maxx;
    if (dist2y > dist2x && dist2y > dist2z) {
        max = maxy;
        min = miny;
    }
    if (dist2z > dist2x && dist2z > dist2y) {
        max = maxz;
        min = minz;
    }
}

void SphereFromDistantPoints(BoundingSphere &s, glm::vec3 pt[], int numPts) {
    // Find the most separated point pair defining the encompassing AABB
    int min, max;
    MostSeparatedPointsOnAABB(min, max, pt, numPts);
    // Set up sphere to just encompass these two points
    s.c = (pt[min] + pt[max]) * 0.5f;
    s.r = glm::dot(pt[max] - s.c, pt[max] - s.c);
    s.r = std::sqrt(s.r);
}

// Given BoundingSphere s and glm::vec3 p, update s (if needed) to just encompass p
void SphereOfSphereAndPt(BoundingSphere &s, glm::vec3 &p) {
    // Compute squared distance between point and sphere center
    glm::vec3 d = p - s.c;
    float dist2 = glm::dot(d, d);
    // Only update s if point p is outside it
    if (dist2 > s.r * s.r) {
        float dist = std::sqrt(dist2);
        float newRadius = (s.r + dist) * 0.5f;
        float k = (newRadius - s.r) / dist;
        s.r = newRadius;
        s.c += d * k;
    }
}

void RitterSphere(BoundingSphere &s, glm::vec3 pt[], int numPts) {
    // Get sphere encompassing two approximately most distant points
    SphereFromDistantPoints(s, pt, numPts);
    // Grow sphere to include all points
    for (int i = 0; i < numPts; i++)
    SphereOfSphereAndPt(s, pt[i]);
}