#include "ConvexHull.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Mesh.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Model.h"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsObject.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"
#include "/home/kevinshaughnessy89/engine/src/collision/AABB.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Plane.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ObjectContact.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"

ConvexHull::ConvexHull(PhysicsObject& obj) {
    for (const auto& mesh : obj.objectModel->meshes) {
        for (const auto& vertex : mesh.vertices) {
            points.push_back(glm::vec3(vertex.position));
        }
    }

    auto compareVec3 = [](const glm::vec3& a, const glm::vec3 b) {
        return std::tie(a.x, a.y, a.z) < std::tie(b.x,b.y,b.z);
    };
    std::sort(points.begin(), points.end(), compareVec3);

    auto equateVec3 = [](const glm::vec3& a, const glm::vec3 b) {
        return a.x == b.x && a.y == b.y && a.z == b.z;
    };
    points.erase(std::unique(points.begin(), points.end(), equateVec3), points.end());

    calculateCenter(obj);
}

int ConvexHull::findInitialPoint() const {
    if (points.empty()) {
        return -1;
    }

    int lowestIndex = 0;
    float lowestZ = points[0].z;

    for (int i = 0; i < points.size(); i++) {
        if (points[i].z < lowestZ) {
            lowestZ = points[i].z;
            lowestIndex = i;
        }
        else if (points[i].z == lowestZ) {
            if (points[i].x < points[lowestIndex].x || 
                (points[i].x == points[lowestIndex].x && points[i].y < points[lowestIndex].y)) {
                lowestIndex = i;
            }
        }
    }

    return lowestIndex;
}

int ConvexHull::findSecondPoint(int firstPoint) {
    int secondPoint = (firstPoint + 1) % static_cast<int>(points.size());
    float maxDistanceSquared = 0.0f;

    for (size_t i = 0; i < points.size(); i++) {
        if (static_cast<int>(i) != firstPoint) {
            float distanceSquared = glm::length2(points[i] - points[firstPoint]);
            if (distanceSquared > maxDistanceSquared) {
                maxDistanceSquared = distanceSquared;
                secondPoint = static_cast<int>(i);
            }
        }
    }
    return secondPoint;
}

int ConvexHull::findMostDistantPoint(int a, int b) const {
    int maxDistancePoint = -1;
    float maxAngle = 0.0f;
    glm::vec3 edge = points[b] - points[a];

    for (size_t i = 0; i < points.size(); i++) {
        if (static_cast<int>(i) != a && static_cast<int>(i) != b) {
            glm::vec3 toPoint = points[i] - points[a];
            float angle = glm::angle(edge, toPoint);
            if (angle > maxAngle) {
                maxDistancePoint = static_cast<int>(i);
                maxAngle = angle;
            }
        }
    }

    return maxDistancePoint;
}

int ConvexHull::findFourthPoint(const Face& initialFace) {
    glm::vec3 faceNormal = calculateNormal(initialFace.a, initialFace.b, initialFace.c);
    float maxDistance = 0;
    int fourthPoint = -1;

    for (size_t i = 0; i < points.size(); ++i) {
        if (static_cast<int>(i) == initialFace.a || static_cast<int>(i) == initialFace.b || static_cast<int>(i) == initialFace.c) 
            continue;

        float distance = std::abs(glm::dot(faceNormal, points[i] - points[initialFace.a]));
        if (distance > maxDistance) {
            maxDistance = distance;
            fourthPoint = static_cast<int>(i);
        }
    }

    return fourthPoint;
}

void ConvexHull::addEdges(const Face& face) {
    std::pair<int, int> edges[3] = {
        {face.a, face.b},
        {face.b, face.c},
        {face.c, face.a}
    };

    for (const auto& edge : edges) {
        int a = edge.first;
        int b = edge.second;
        if (a > b) std::swap(a, b);
        m_edges.insert({a, b});
    }
}

void ConvexHull::removeEdges(const Face& face) {
    std::pair<int, int> edges[3] = {
        {face.a, face.b},
        {face.b, face.c},
        {face.c, face.a}
    };

    for (const auto& edge : edges) {
        int a = edge.first;
        int b = edge.second;
        if (a > b) std::swap(a,b);
        m_edges.erase({a,b});
    }
}

Face ConvexHull::createFace(int a, int b, int c) { 
    Face face{a,b,c};
    face.normal = calculateNormal(a,b,c);
    return face;
}

glm::vec3 ConvexHull::calculateNormal(int a, int b, int c) const {
    glm::vec3 edge1 = points[b] - points[a];
    glm::vec3 edge2 = points[c] - points[a];
    glm::vec3 normal = glm::cross(edge1, edge2);
    return glm::normalize(normal);
}

bool ConvexHull::isFaceVisible(const Face& face, const glm::vec3& point) const {
    return glm::dot(face.normal, point - points[face.a]) > 0;
}

void ConvexHull::generate() {
    int firstPoint = findInitialPoint();
    int secondPoint = findSecondPoint(firstPoint);
    int thirdPoint = findMostDistantPoint(firstPoint, secondPoint);
    std::vector<int> initialFaceIndices = {firstPoint, secondPoint, thirdPoint};

    Face initialFace = createFace(initialFaceIndices[0], initialFaceIndices[1], initialFaceIndices[2]);
    m_faces.push_back(initialFace);
    addEdges(initialFace);
    
    int fourthPoint = findFourthPoint(initialFace);

    // Create three more faces to complete the tetrahedron
    for (int i = 0; i < 3; ++i) {
        Face nextFace = createFace(initialFaceIndices[i], initialFaceIndices[(i+1)%3], fourthPoint);
        m_faces.push_back(nextFace);
        addEdges(nextFace);
    }

    // Process remaining points
    for (size_t i = 0; i < points.size(); ++i) {
        if (std::find(initialFaceIndices.begin(), initialFaceIndices.end(), static_cast<int>(i)) != initialFaceIndices.end() 
            || static_cast<int>(i) == fourthPoint) continue;

        std::vector<Face> visibleFaces;
        std::set<std::pair<int, int>> horizonEdges;
        std::map<std::pair<int, int>, int> edgeCount;
        
        // Find visible faces and count edge occurrences
        for (const auto& face : m_faces) {
            if (isFaceVisible(face, points[i])) {
                visibleFaces.push_back(face);
                
                // Count occurrences of each edge
                std::pair<int, int> edges[3] = {
                    {face.a, face.b},
                    {face.b, face.c},
                    {face.c, face.a}
                };
                
                for (const auto& edge : edges) {
                    auto normalizedEdge = edge.first < edge.second ? edge : std::pair<int, int>(edge.second, edge.first);
                    edgeCount[normalizedEdge]++;
                }
            }
        }

        // Identify horizon edges
        for (const auto& [edge, count] : edgeCount) {
            if (count == 1) {
                horizonEdges.insert(edge);
            }
        }

        // Now remove edges of visible faces
        for (const auto& face : visibleFaces) {
            removeEdges(face);
        }

        // Remove visible faces
        m_faces.erase(
            std::remove_if(m_faces.begin(), m_faces.end(),
                [&visibleFaces](const Face& face) {
                    return std::find(visibleFaces.begin(), visibleFaces.end(), face) != visibleFaces.end();
                }
            ),
            m_faces.end()
        );

        // Create new faces using horizon edges
        for (const auto& edge : horizonEdges) {
            Face tempFace = createFace(edge.first, edge.second, static_cast<int>(i));
            m_faces.push_back(tempFace);
            addEdges(tempFace);
        }
    }
}

CollisionResult ConvexHull::intersectRay(const Ray& ray) const {
    CollisionResult result;
    result.collided = false;
    float nearestDistance = std::numeric_limits<float>::max();

    for (const auto& face : m_faces) {
        glm::vec3 normal = face.normal;
        float d = -glm::dot(normal, points[face.a]);
        float denom = glm::dot(normal, ray.direction);
        if (std::abs(denom) > 1e-6f) { // Not parallel
            float t = -(glm::dot(normal, ray.origin) + d) / denom;
            if (t >= 0.0f) { // In front of ray origin
                glm::vec3 intersectionPoint = ray.origin + t * ray.direction;

                // Now check if point is inside face boundaries
                if (isPointInsideFace(intersectionPoint, face)) {
                    if (t < nearestDistance) {
                        nearestDistance = t;
                        result.collided = true;
                        result.intersectionPoint = intersectionPoint;
                        result.normal = normal;
                    }
                }
            }
        }
    }
    return result;
}

bool ConvexHull::isPointInsideFace(const glm::vec3& P, const Face& face) const {
    glm::vec3 A = points[face.a];
    glm::vec3 B = points[face.b];
    glm::vec3 C = points[face.c];

    glm::vec3 BminusA = B - A;
    glm::vec3 CminusA = C - A;
    glm::vec3 PminusA = P - A;

    float d00 = glm::dot(BminusA, BminusA);
    float d01 = glm::dot(CminusA, BminusA);
    float d11 = glm::dot(CminusA, CminusA);
    float d20 = glm::dot(PminusA, BminusA);
    float d21 = glm::dot(PminusA, CminusA);

    float denom = d00 * d11 - d01 * d01;

    float v = (d11 * d20 - d01 * d21) / denom;
    float w = (d00 * d21 - d01 * d20) / denom;
    float u = 1.0f - v - w;

    return u > 0.0f && v > 0.0f && w > 0.0f;
}

void ConvexHull::update(PhysicsObject& obj) {}

CollisionResult ConvexHull::collideWith(const Shape& other) const {
    // return other.collidWithConvexHull(*this);
    CollisionResult result;
    // Implement collision logic here
    return result;
}

CollisionResult ConvexHull::collideWithPlane(const Plane& plane) const {
    CollisionResult result;
    bool hasPositive = false;
    bool hasNegative = false;
    float closestDistance = std::numeric_limits<float>::max();
    const glm::vec3* closestPoint = nullptr;

    for (const auto& point : points) {
        float distance = glm::dot(plane.normal, point) - plane.offset;
        if (std::abs(distance) < Config::EPSILON) {
            result.collided = true;
            result.intersectionPoint = point;
            result.normal = plane.normal;
            return result;
        }
        if (distance > 0) {
            hasPositive = true;
        } else if (distance < 0) {
            hasNegative = true;
        }
        // Keep track of the closest point to the plane
        if (std::abs(distance) < std::abs(closestDistance)) {
            closestDistance = distance;
            closestPoint = &point;
        }
        if (hasPositive && hasNegative) {
            // Hull intersects the plane
            result.collided = true;
            result.intersectionPoint = *closestPoint - plane.normal * closestDistance;
            result.normal = plane.normal;
            break;
        }
    }
    return result;
}

CollisionResult ConvexHull::collideWithAABB(const AABB& aabb) const {
    CollisionResult result;

    for (const auto& point : points) {
        if (aabb.containsPoint(point)) {
            result.collided = true;
            result.intersectionPoint = point;
            result.normal = aabb.calculateIntersectionNormal(point);
            return result;
        }
    }
    return result;
}

void ConvexHull::populateContactManifold(const Shape& other, ContactManifold& manifold, const CollisionResult& result) const {
    // return this.populateContactManifoldWithConvexHull(*this);
    // Implement contact manifold population logic here
}

void ConvexHull::populateContactManifoldWithPlane(const Plane& plane, ContactManifold& manifold, const CollisionResult& result) const {
    for (const auto& face : m_faces) {
        // might need to negate the dot product here
        if (std::abs(glm::dot(result.normal, face.normal)) > 0.707f) { // exclude faces that are more than 45 degrees away from parallel with contact normal
            int vertices[3] = {face.a, face.b, face.c};
            for (int i = 0; i < 3; i++) {
                float distance = glm::dot(plane.normal, points[vertices[i]]) - plane.offset;
                if (distance < Config::EPSILON && distance > -Config::EPSILON) {
                    addContactPoint(manifold, points[vertices[i]], plane.normal, 0.0f);
                }
                if (distance < Config::EPSILON) {
                    addContactPoint(manifold, points[vertices[i]], plane.normal, -distance); // this should make penetrationDepth positive
                }
            }
        }
    }
}

void ConvexHull::populateContactManifoldWithAABB(const AABB& aabb, ContactManifold& manifold, const CollisionResult& result) const {
    // 1. Check vertex-face contacts
    for (const auto& face : m_faces) {
        int vertices[3] = {face.a, face.b, face.c};
        for (int i = 0; i < 3; i++) {
            if (std::abs(glm::dot(result.normal, face.normal)) > 0.707f) {
                const auto& vertex = points[vertices[i]];
                if (aabb.containsPoint(vertex)) {
                    addContactPoint(manifold, vertex, aabb.calculateIntersectionNormal(vertex), 
                                    getPointPenetrationDepth(aabb, vertex, result.normal));
                }
            }
        }
    }
    // 2. Check edge-edge contacts
    for (const auto& edge : m_edges) {
        for (const auto& aabbEdge : AABB::edgeIndices) {
            glm::vec3 point;
            glm::vec3 aabbCorner1 = aabb.currentCorners[aabbEdge.first];
            glm::vec3 aabbCorner2 = aabb.currentCorners[aabbEdge.second];
            if (edgeEdgeIntersection(points[edge.first], points[edge.second], aabbCorner1, aabbCorner2, point)) {
                addContactPoint(manifold, point, calculateEdgeEdgeNormal(points[edge.first], points[edge.second], aabbCorner1, aabbCorner2), 
                                calculateEdgeEdgePenetrationDepth(point, points[edge.first], points[edge.second], aabbCorner1, aabbCorner2));
            }
        }
    }
    // 3. Check face-face contacts
    for (const auto& face : m_faces) {
        glm::vec3 point;
        if (faceAABBIntersection(face, aabb, point)) {
            addContactPoint(manifold, point, face.normal, getFacePenetrationDepth(point, face));
        }
    }
    // Remove duplicate points from manifold
    // HERE HERE HERE HERE 
}

float ConvexHull::getPointPenetrationDepth(const AABB& aabb, const glm::vec3& point, const glm::vec3& collisionNormal) const {
    float min, max;
    float hullProjection = glm::dot(point, collisionNormal);
    aabb.projectAABBOntoAxis(collisionNormal, min, max);

    float penetrationMax = max - hullProjection;
    float penetrationMin = hullProjection - min;

    return std::max({0.0f, penetrationMax, penetrationMin});
}

void ConvexHull::projectHullOntoAxis(const glm::vec3& axis, float& min, float& max) const {
    min = max = glm::dot(points[0], axis);
    for (size_t i = 1; i < points.size(); ++i) {
        float projection = glm::dot(points[i], axis);
        min = std::min(min, projection);
        max = std::max(max, projection);
    }
}

float ConvexHull::getHullPenetrationDepth(const glm::vec3& axis, const AABB& aabb) const {
    float minA = 0, maxA = 0, minB = 0, maxB = 0;
    projectHullOntoAxis(axis, minA, maxA);
    aabb.projectAABBOntoAxis(axis, minB, maxB);

    return std::min(maxA - minB, maxB - minA);
}

void ConvexHull::calculateCenter(PhysicsObject& obj) {
    float* max = obj.objectModel->getMaxCoordinates();
    float* min = obj.objectModel->getMinCoordinates();

    // Calculate the range for each axis
    float rangeX = (max[0] - min[0]);
    float rangeY = (max[1] - min[1]);
    float rangeZ = (max[2] - min[2]);

    // Calculate the center using the actual range
    initialCenter = glm::vec3(
        (max[0] + min[0]) / 2.0f,
        (max[1] + min[1]) / 2.0f,
        (max[2] + min[2]) / 2.0f
    );
    currentCenter = initialCenter;
}

bool ConvexHull::edgeEdgeIntersection(const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3, const glm::vec3& p4, glm::vec3& intersectionPoint) const {
    // create parametric equations of edges. P(t) = v1 + t(v2-v1) (offset and direction vectors)
    // were looking for t and u values that minimize the distance between the two lines -> that's the point of contact
    glm::vec3 d1 = p2 - p1; // Direction vector of edge1
    glm::vec3 d2 = p4 - p3; // Direction vector of edge2

    // Check if edges are parallel
    glm::vec3 n = glm::cross(d1, d2);
    if (glm::length2(n) < 1e-6f) return false; // Edges are parallel

    // Set the constraint that the vector between the closet points should be perpendicular to both lines (minimize distance between lines):
    // (P(t)-(Q(t))).d1 = 0 and (P(t)-(Q(t))).d2 = 0 (P(t) - Q(t) -> generalized vector from point on one line to point on the other)
    //substitute and solve using Cramer's Rule (and vector triple product identity)
    // in simplified form:
    glm::vec3 p13 = p1 - p3;
    float t = glm::dot(glm::cross(p13, d2), n) / glm::length2(n);
    float u = glm::dot(glm::cross(p13, d1), n) / glm::length2(n);

    // Check if intersection point is within both edge segments
    if (t >= 0 && t <= 1 && u >= 0 && u <= 1) {
        intersectionPoint = p1 + t * d1;
        return true;
    }

    return false;
}

bool ConvexHull::faceAABBIntersection(const Face& face, const AABB& aabb, glm::vec3& intersectionPoint) const {
    // Get face vertices
    glm::vec3 v0 = points[face.a];
    glm::vec3 v1 = points[face.b];
    glm::vec3 v2 = points[face.c];

    // Face plane equation: dot(n, X) + d = 0
    glm::vec3 n = face.normal;
    float d = -glm::dot(n, v0);

    // Project AABB onto face normal - radius of aabb projection on plane
    float r = aabb.r[0] * std::abs(n.x) +
              aabb.r[1] * std::abs(n.y) +
              aabb.r[2] * std::abs(n.z);

    // Compute distance of AABB center to face plane
    float s = glm::dot(n, aabb.currentCenter) + d;

    // No intersection if AABB is too far from face plane
    if (std::abs(s) > r) return false;

    // Compute intersection point
    intersectionPoint = aabb.currentCenter - s * n;

    // Check if intersection point is inside the face
    glm::vec3 edge0 = v1 - v0;
    glm::vec3 edge1 = v2 - v1;
    glm::vec3 edge2 = v0 - v2;

    glm::vec3 c0 = intersectionPoint - v0;
    glm::vec3 c1 = intersectionPoint - v1;
    glm::vec3 c2 = intersectionPoint - v2;
    //Perform inside-outside test. 
    // checks if the intersection point is on the same side of all three edges. If it is, the point is inside the triangle.
    if (glm::dot(n, glm::cross(edge0, c0)) > 0 &&
        glm::dot(n, glm::cross(edge1, c1)) > 0 &&
        glm::dot(n, glm::cross(edge2, c2)) > 0) {
        return true;
    }

    return false;
}

glm::vec3 ConvexHull::calculateEdgeEdgeNormal(const glm::vec3& edge1Start, const glm::vec3& edge1End,
                                  const glm::vec3& edge2Start, const glm::vec3& edge2End) const {
    glm::vec3 edge1Dir = glm::normalize(edge1End - edge1Start);
    glm::vec3 edge2Dir = glm::normalize(edge2End - edge2Start);
    return glm::normalize(glm::cross(edge1Dir, edge2Dir));
}

float ConvexHull::calculateEdgeEdgePenetrationDepth(const glm::vec3& intersectionPoint,
                                        const glm::vec3& edge1Start, const glm::vec3& edge1End,
                                        const glm::vec3& edge2Start, const glm::vec3& edge2End) const {
    float dist1 = glm::distance(intersectionPoint, closestPointOnLineSegment(intersectionPoint, edge1Start, edge1End));
    float dist2 = glm::distance(intersectionPoint, closestPointOnLineSegment(intersectionPoint, edge2Start, edge2End));
    return std::min(dist1, dist2);
}

glm::vec3 ConvexHull::closestPointOnLineSegment(const glm::vec3& point, const glm::vec3& lineStart, const glm::vec3& lineEnd) const {
    // It's derived from the vector projection formula: proj_v(u) = (u · v) / (v · v) * v
    glm::vec3 line = lineEnd - lineStart; // line direction
    float t = glm::dot(point - lineStart, line) / glm::dot(line, line);
    t = glm::clamp(t, 0.0f, 1.0f);
    return lineStart + t * line;
}

float ConvexHull::getFacePenetrationDepth(const glm::vec3& point, const Face& face) const {
    // dot(n,X) + d = 0 -> for face dot(face.normal, face.a) + d = 0
    float d = glm::dot(face.normal, points[face.a]);
    float separation = glm::dot(face.normal, point) - d;
    return std::abs(std::min(0.0f, separation));
}