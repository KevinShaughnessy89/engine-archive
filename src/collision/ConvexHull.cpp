#include "ConvexHull.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Mesh.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Model.h"

ConvexHull::ConvexHull(PhysicsObject& obj) {
    for (const auto& mesh : obj.objectModel->meshes) {
        for (const auto& vertex : mesh.vertices) {
            points.push_back(glm::vec3(vertex.position));
        }
    }
    std::sort(points.begin(), points.end());
    points.erase(std::unique(points.begin(), points.end()), points.end());
}


int ConvexHull::findInitialPoint() const {
    if (points.empty()) {
        return -1;
    }

    int lowestIndex = 0;
    float lowestZ = points[0];

    for (auto point : points) {
        if (point.z < lowestZ) {
            lowestZ = point[i].z;
            lowestIndex = i;
        }
        else if (points[i].z == lowestZ) {
            if (points[i].x < points[lowestIndex].x || points[i].x == points[lowestIndex].x
                && points[i].y < points[lowestIndex].y || points[i].y == points[lowestIndex].y) {
                    lowestIndex = i;
            }
        }
    }

    return lowestIndex;
}

int ConvexHull::findSecondPoint(int firstPoint) {
    int secondPoint = (firstPoint + 1) % points.size();
    float maxDistanceSquared = 0.0f;

    for (int i = 0; i < points.size(); i++) {
        if (i != firstPoint) {
            float distanceSquared = glm::length2(points[i] - points[firstPoint]);
            if (distanceSquared > maxDistanceSquared) {
                maxDistanceSquared = distanceSquared;
                secondPoint = i;
            }
        }
    }

    return secondPoint;
}

int ConvexHull::findThirdPoint(int firstPoint, int secondPoint) {
    int thirdPoint = -1;
    float maxArea = 0.0f;

    for (int i = 0; i < points.size(); i++) {
        if (i != firstPoint && i != secondPoint) {
            float area = glm::length(glm::cross(points[secondPoint - points[firstPoint], points[i] - points[firstPoint]]));
            if (area > maxArea) {
                maxArea = area;
                thirdPoint = i;
            }
        }
    }

    return thirdPoint;
}

void ConvexHull::addEdgesToset(std::set<std::pair<int, int>>& edges, const Face& face) {
    for (int i = 0; i < 3; i++) {
        int a = face.vertexIndices[i];
        int b = face.vertexIndices[(i + 1 ) % 3];
        if (a > b) std::swap(a,b);
        edges.insert({a,b});
    }
}

Face ConvexHull::createFace(int a, int b, int c){ 
    Face face(a,b,c);
    face.normal = calculateNormal(a,b,c);
    return face;
}

glm::vec3 ConvexHull::calculateNormal(int a, int b, int c) const {
    glm::vec3 edge1 = points[b] - points[a];
    glm::vec3 edge2 = points[c] - points[a];
    glm::vec3 normal = glm::cross(edge1, edge2);
    return glm::normalize(normal);
}

int ConvexHull::findMostDistantPoint(int a, int b)  {
    int maxDistancePoint = -1;
    float maxAngle = 0.0f;
    glm::vec3 edge = points[b] - points[a];

    for (int i = 0; i < points.size(); i++) {
        if (i != a && i != b) {
            glm::vec3 toPoint = points[i] - points[a];
            float angle = glm::angle(edge, toPoint);
            if (angle > maxAngle) {
                maxDistancePoint = i;
                maxAngle = angle;
            }
        }
    }

    return maxDistancePoint;
}

void ConvexHull::generate() {

    int firstPoint = findInitialPoint();
    int secondPoint = findSecondPoint(firstPoint);
    int thirdPoint = findThirdPoint(firstPoint, secondPoint);

    Face initialFace = createFace(firstPoint, secondPoint, thirdPoint);
    m_faces.push_back(initialFace);

    std::set<std::pair<int,int>> edges;
    addEdgesToset(edges, initialFace);

    

    while (!edges.empty()) {
        auto edge = *edges.begin();
        edges.erase(edges.begin());

        int tempThird = -1;
        for (const auto& point : points) {
            if (point != edges.first && point != edges.second) {
                tempThird = point;
                break;
            }
        }

        if (tempThird = -1) continue;

        Face tempFace = createFace(edge.first, edge.second, tempThird);
        glm::vec3 normal = calculateNormal(edge.first, edge.second, tempThird);


        int newPoint = findMostDistantPoint(tempFace, normal);

        if (newPoint != -1 && newPoint != edge.first && newPoint != edge.second) {
            Face newFace = createFace(edge.first, edge.second, newPoint);
            m_faces.push_back(newFace);
            addEdgesToset(edges, newFace);
        }

    }
}

void ConvexHull::intersectRay(const Ray& ray) {
    CollisionResult result;
    result.collided = false;
    float nearestDistance = std::numeric_limits<float>::max();

    for (const& auto face : m_faces) {
        glm::vec3 = face.normal;
        float d = -glm::dot(normal, face.vertexIndices[0]);
        // Check if ray intersect infinite plane created by vertices
        float denom = glm::dot(normal, ray.direction);
        if (std::abs(denom) > 1e-6) { // Not parallel
            float t = -(glm::dot(normal, ray.origin) + d) / denom;
            if (t >= 0) { // In front of ray origin
                glm::vec3 intersectionPoint = ray.origin + t * ray.direction;

                // Now check if point is inside face boundaries
                if (isPointInsideFace(intersectionPoint, face)) {
                    if (t < nearestDistance) {
                        nearestDistance = t;
                        result.intersects = true;
                        result.intersectionPoint = intersectionPoint;
                        result.normal = normal;
                    }
                }
            }
        }
    }
}

bool ConvexHull::isPointInsideFace(const glm::vec3& P, const Face& face) {
    // P = uA + vB + wC (barycentric coordinates) if u, v, and w are positive P is within the triangle/simplex
    // 1. Get the vertices of the face
    glm::vec3 A = points[face.vertexIndices[0]];
    glm::vec3 B = points[face.vertexIndices[1]];
    glm::vec3 C = points[face.vertexIndices[2]];

    // 2. Calculate vectors from B to A, C to A, and A to the point
    // substitute u + v + w -> u = 1 - v - w to remove u and subtract A from both sides to get
    // P - A = v(B - A) + w(C - A)
    glm::vec3 BminusA = B - A;
    glm::vec3 CminusA = C - A;
    glm::vec3 PminusA = P - A;

    // 3. Take dot products of equation (P - A).(B - A) = v(B-A).(B-A) + w(C-A).(B-A) and (P-A).(C-A) = v(B-A).(C-A) + w(C-A).(C-A)
    float d00 = glm::dot(BminusA, BminusA);
    float d01 = glm::dot(CminusA, BminusA); // twice (commutative)
    float d11 = glm::dot(CminusA, CminusA);
    float d20 = glm::dot(PminusA, BminusA);
    float d21 = glm::dot(PminusA, CminusA);

    // 4. Calculate the denominator for barycentric coordinate calculation
    // Cramer's rule with   [ d00, d01] [v] = [d20] -> v = Det(V) / Det(A) w = Det(W) / Det(A)
    //                      [ d01, d11] [w]   [d21]
    // Det(A)
    float denom = d00 * d11 - d01 * d01;

    // Det(V) and Det(w)
    float v = (d11 * d20 - d01 * d21) / denom;
    float w = (d00 * d21 - d01 * d20) / denom;

    // from earlier equation
    float u = 1.0f - v - w;

    // if u + v + w = 1 is satisfied return true
    return u > 0 && v > 0 && w > 0;
}

bool ConvexHull::collideWithPlane(const Plane& plane) const {
    bool hasPositive = false;
    bool hasNegative = false;
z
    for (const auto& point : points) {
        float distance = glm::dot(plane.normal, point) - plane.distance;
        
        if (std::abs(distance) < Config::EPSILON) {
            return true;
        }
        if (distance > 0) {
            hasPositive = true;
        } else if (distance < 0) {
            hasNegative = true;
        }

        if (hasPositive && hasNegative) {
            return true;
        }
    }

    return false;
}

void ConvexHull::update(PhysicsObject& obj) {}

CollisionResult ConvexHull::collideWith(const Shape& other) const {
    return other.collidWithConvexHull(*this);
}

CollisionResult ConvexHull::collideWithAABB(const AABB& aabb) const {}

void ConvexHull::populateContactManifold(const Shape& other, ContactManifold& manifold) const {}

void ConvexHull::populateContactManifoldWithAABB(const AABB& aabb, ContactManifold& manifold) const {}

void ConvexHull::populateContactManifoldWithPlane(const Plane& plane, ContactManifold& manifold) const {}