#include "ConvexHull.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Mesh.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Model.h"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsObject.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"
#include "/home/kevinshaughnessy89/engine/src/collision/OBB.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Plane.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ContactResolver.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"
#include <deque>

size_t Face::nextID = 0;
size_t HullVertex::nextID = 0;

ConvexHull::ConvexHull(PhysicsObject& obj) {
    generateQuickHull(obj);
    calculateCenter(obj);
}

void ConvexHull::generateQuickHull(PhysicsObject& obj) {
        quickhull::QuickHull<float> qh;
        std::vector<quickhull::Vector3<float>> pointCloud;

    for (size_t i = 0; i < obj.objectModel->meshes.size(); ++i) {
        const auto& mesh = obj.objectModel->meshes[i];
        for (const auto& vertex : mesh.vertices) {
            pointCloud.push_back(quickhull::Vector3(vertex.position.x, vertex.position.y, vertex.position.z));
        }
    }

    this->hull = qh.getConvexHull(pointCloud, true, false);

    const auto& hullVertices = hull.getVertexBuffer();
    const auto& hullIndices = hull.getIndexBuffer();

    for (size_t i = 0; i < hullVertices.size(); i++) {
        auto vertex = std::make_shared<HullVertex>(glm::vec3(hullVertices[i].x, hullVertices[i].y, hullVertices[i].z), nullptr);
        this->vertices.push_back(vertex);
    }

      for (const auto& index : hullIndices) {
        this->indices.push_back(index);
    }
    std::cout << "Created :" << this->indices.size() / 3 << " faces." << std::endl;
    std::cout << "vertices.size() :" << this->vertices.size() << std::endl;
    
    buildMeshComponents();

}

bool ConvexHull::buildMeshComponents() {
    assert(indices.size() % 3 == 0);

    // Pre-allocate edges
    m_edges.reserve(indices.size());

    for (int i = 0; i < indices.size(); i += 3) {
        
        auto face = std::make_shared<Face>(
            vertices[indices[i]]->position,
            vertices[indices[i+1]]->position,
            vertices[indices[i+2]]->position
        );

        std::array<std::shared_ptr<Edge>, 3> faceEdges;

        for (int j = 0; j < 3; ++j) {
            int startIdx = indices[i + j];
            int endIdx = indices[i + (j + 1) % 3];

            // Find existing edge or create a new one
            auto edgeIt = std::find_if(m_edges.begin(), m_edges.end(),
                [this, startIdx, endIdx](const std::shared_ptr<Edge>& e) {
                    return (e->start->position == vertices[startIdx]->position && e->end->position == vertices[endIdx]->position) ||
                           (e->start->position == vertices[endIdx]->position && e->end->position == vertices[startIdx]->position);
                });

            if (edgeIt == m_edges.end()) {
                // Create new edge
                auto newEdge = std::make_shared<Edge>(vertices[startIdx], vertices[endIdx]);
                m_edges.push_back(newEdge);
                faceEdges[j] = newEdge;

                vertices[startIdx]->edge = newEdge;
                vertices[endIdx]->edge = newEdge;
            } else {
                faceEdges[j] = *edgeIt;
            }
        }

        face->edge = faceEdges[0];
        assert(face != nullptr);
        m_faces.push_back(face);

        // Set up face and winged edge pointers
        for (int j = 0; j < 3; ++j) {
            std::shared_ptr<Edge> current = faceEdges[j];
            std::shared_ptr<Edge> next = faceEdges[(j + 1) % 3];
            std::shared_ptr<Edge> prev = faceEdges[(j + 2) % 3];

            bool isEdgeForward = (current->end == next->start || current->end == next->end);
            if (isEdgeForward) {
                if (!current->left) {
                    current->left = face;
                    current->leftCW = prev;
                    current->leftCCW = next;
                } else {
                    current->right = face;
                    current->rightCW = next;
                    current->rightCCW = prev;
                }
            } else {
                if (!current->right) {
                    current->right = face;
                    current->rightCW = prev;
                    current->rightCCW = next;
                } else {
                    current->left = face;
                    current->leftCW = next;
                    current->leftCCW = prev;
                }
            }
        }
    }   
      
    return true;
}

void ConvexHull::postProcessing() {

}

void ConvexHull::mergeCoplanarFaces() {
}


std::vector<int> ConvexHull::getFurthestVertices(const glm::vec3& positon) const {}


glm::vec3 ConvexHull::calculateNormal(const glm::vec3 a, const glm::vec3 b, const glm::vec3 c) const {
    glm::vec3 edge1 = b - a;
    glm::vec3 edge2 = c - a;
    glm::vec3 normal = glm::cross(edge1, edge2);
    normal = glm::normalize(normal);

    glm::vec3 centerToFace = (a + b + c) / 3.0f - currentCenter;
    if (glm::dot(normal, centerToFace) < 0) {
        normal = -normal;
    }

    return normal;
}

using FaceInfo = std::pair<std::shared_ptr<Face>, glm::vec3>;
CollisionResult* ConvexHull::intersectRay(const Ray& ray) const {
    CollisionResult* result = new CollisionResult();
    result->collided = false;
    std::vector<FaceInfo> candidates;
    // std::cout << "testing ray against convex hull" << std::endl;
    for (const auto& face : m_faces) {
        // std::cout << "testing face with vertex: " << glm::to_string(face->vertices[0]) << std::endl;
        glm::vec3 normal = face->plane->normal;
        float d = -glm::dot(normal, face->vertices[0]);
        float denom = glm::dot(normal, ray.direction);
        if (std::abs(denom) > 1e-6f) { // Not parallel
            float t = -(glm::dot(normal, ray.origin) + d) / denom;
            if (t >= Config::EPSILON) { // In front of ray origin
                // std::cout << "found candidate face" << std::endl;
                glm::vec3 intersectionPoint = ray.origin + t * ray.direction;
                candidates.push_back(std::make_pair(face, intersectionPoint));
            }
        }
    }
        float nearestDistance = std::numeric_limits<float>::max();
        // Now check if point is inside face boundaries
        for (const auto& candidate : candidates) {
            std::shared_ptr<Face> face = candidate.first;
            glm::vec3 intersectionPoint = candidate.second;
            float distanceSq = glm::length2(intersectionPoint - ray.origin);
            if (isPointInsideFace(intersectionPoint, face)) {
                if (distanceSq < nearestDistance) {
                    nearestDistance = distanceSq;
                    result->collided = true;
                    result->intersectionPoint = intersectionPoint;
                    result->normal = face->plane->normal;
                    break;
                }
            } else {
                // std::cout << "not inside this face" << std::endl;
            }
        }

    return result;  
}

glm::vec3 ConvexHull::calculateIntersectionNormal(const glm::vec3& point) const {
    for (const auto& face : m_faces) {
        if (isPointInsideFace(point, face)) {
            return face->plane->normal;
        }
    }
}

bool ConvexHull::isPointInsideFace(const glm::vec3& P, const std::shared_ptr<Face> face) const {
    static int i = 0;
    i++;
    // barycentric coordinates
    glm::vec3 A = face->vertices[0];
    glm::vec3 B = face->vertices[1];
    glm::vec3 C = face->vertices[2];

    glm::vec3 BminusA = B - A;
    glm::vec3 CminusA = C - A;
    glm::vec3 PminusA = P - A;

    float d00 = glm::dot(BminusA, BminusA);
    float d01 = glm::dot(CminusA, BminusA);
    float d11 = glm::dot(CminusA, CminusA);
    float d20 = glm::dot(PminusA, BminusA);
    float d21 = glm::dot(PminusA, CminusA);
    
    float denom = d00 * d11 - d01 * d01;
    assert(denom != 0);

    float v = (d11 * d20 - d01 * d21) / denom;
    float w = (d00 * d21 - d01 * d20) / denom;
    float u = 1.0f - v - w;

    return u > 0.0f && v > 0.0f && w > 0.0f;
}

void ConvexHull::update(PhysicsObject& obj) {}

CollisionResult* ConvexHull::collideWith(const Shape& other) const {
    // return other.collidWithConvexHull(*this);
    CollisionResult* result = new CollisionResult();
    // Implement collision logic here
    return result;
}

CollisionResult* ConvexHull::collideWithPlane(const Plane& plane) const {
    CollisionResult* result = new CollisionResult();
    bool hasPositive = false;
    bool hasNegative = false;
    float closestDistance = std::numeric_limits<float>::max();
    const glm::vec3* closestPoint = nullptr;

    for (const auto& vertex : vertices) {
        float distance = glm::dot(plane.normal, vertex->position) - plane.offset;
        if (std::abs(distance) < Config::EPSILON) {
            result->collided = true;
            result->intersectionPoint = vertex->position;
            result->normal = plane.normal;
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
            closestPoint = &vertex->position;
        }
        if (hasPositive && hasNegative) {
            // Hull intersects the plane
            result->collided = true;
            result->intersectionPoint = *closestPoint - plane.normal * closestDistance;
            result->normal = plane.normal;
            break;
        }
    }
    return result;
}

CollisionResult* ConvexHull::collideWithAABB(const OBB& obb) const {
    CollisionResult* result = new CollisionResult();

    for (const auto& vertex : vertices) {
        if (obb.containsPoint(vertex->position)) {
            result->collided = true;
            result->intersectionPoint = vertex->position;
            result->normal = obb.calculateIntersectionNormal(vertex->position);
            return result;
        }
    }
    return result;
}

void ConvexHull::populateContactManifold(const Shape& other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    // return this.populateContactManifoldWithConvexHull(*this);
    // Implement contact manifold population logic here
}

void ConvexHull::populateContactManifoldWithPlane(const Plane& plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    for (const auto& face : m_faces) {
        // might need to negate the dot product here
        if (std::abs(glm::dot(result->normal, face->plane->normal)) > 0.707f) { // exclude faces that are more than 45 degrees away from parallel with contact normal
            glm::vec3 vertices[3] = {face->vertices[0], face->vertices[1], face->vertices[2]};
            for (int i = 0; i < 3; i++) {
                float distance = glm::dot(plane.normal, vertices[i]) - plane.offset;
                if (distance < Config::EPSILON && distance > -Config::EPSILON) {
                    contactResolver.addContactPoint(manifold, vertices[i], plane.normal, 0.0f, this, &plane);
                }
                if (distance < Config::EPSILON) {
                    contactResolver.addContactPoint(manifold, vertices[i], plane.normal, -distance, this, &plane); // this should make penetrationDepth positive
                }
            }
        }
    }
}

void ConvexHull::populateContactManifoldWithAABB(const OBB& obb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    // 1. Check vertex-face contacts
    for (const auto& face : m_faces) {
        glm::vec3 vertices[3] = {face->vertices[0], face->vertices[1], face->vertices[2]};
        for (int i = 0; i < 3; i++) {
            if (std::abs(glm::dot(result->normal, face->plane->normal)) > 0.707f) {
                const auto& vertex = vertices[i];
                if (obb.containsPoint(vertex)) {
                    contactResolver.addContactPoint(manifold, vertex, obb.calculateIntersectionNormal(vertex), 
                                    getPointPenetrationDepth(obb, vertex, result->normal), this, &obb);
                }
            }
        }
    }
    // // 2. Check edge-edge contacts
    // for (const auto& edge : m_edges) {
    //     for (const auto& obbEdge : OBB::edgeIndices) {
    //         glm::vec3 point;
    //         glm::vec3 obbCorner1 = obb.currentCorners[obbEdge.first];
    //         glm::vec3 obbCorner2 = obb.currentCorners[obbEdge.second];
    //         if (edgeEdgeIntersection(edge.first, edge.second, obbCorner1, obbCorner2, point)) {
    //             contactResolver.addContactPoint(manifold, point, calculateEdgeEdgeNormal(edge.first, edge.second, obbCorner1, obbCorner2), 
    //                             calculateEdgeEdgePenetrationDepth(point, edge.first, edge.second, obbCorner1, obbCorner2), this, &obb);
    //         }
    //     }
    // }
    // 3. Check face-face contacts
    for (const auto& face : m_faces) {
        glm::vec3 point;
        if (faceAABBIntersection(face, obb, point)) {
            contactResolver.addContactPoint(manifold, point, face->plane->normal, getFacePenetrationDepth(point, face), this, &obb);
        }
    }
}

float ConvexHull::getPointPenetrationDepth(const OBB& obb, const glm::vec3& point, const glm::vec3& collisionNormal) const {
    float min, max;
    float hullProjection = glm::dot(point, collisionNormal);
    obb.projectAABBOntoAxis(collisionNormal, min, max);

    float penetrationMax = max - hullProjection;
    float penetrationMin = hullProjection - min;

    return std::max({0.0f, penetrationMax, penetrationMin});
}

void ConvexHull::projectHullOntoAxis(const glm::vec3& axis, float& min, float& max) const {

}

float ConvexHull::getHullPenetrationDepth(const glm::vec3& axis, const OBB& obb) const {
    float minA = 0, maxA = 0, minB = 0, maxB = 0;
    projectHullOntoAxis(axis, minA, maxA);
    obb.projectAABBOntoAxis(axis, minB, maxB);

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

bool ConvexHull::faceAABBIntersection(const std::shared_ptr<Face> face, const OBB& obb, glm::vec3& intersectionPoint) const {
    // Get face vertices
    glm::vec3 v0 = face->vertices[0];
    glm::vec3 v1 = face->vertices[1];
    glm::vec3 v2 = face->vertices[2];

    // Face plane equation: dot(n, X) + d = 0
    glm::vec3 n = face->plane->normal;
    float d = -glm::dot(n, v0);

    // Project OBB onto face normal - radius of obb projection on plane
    float r = obb.r[0] * std::abs(n.x) +
              obb.r[1] * std::abs(n.y) +
              obb.r[2] * std::abs(n.z);

    // Compute distance of OBB center to face plane
    float s = glm::dot(n, obb.currentCenter) + d;

    // No intersection if OBB is too far from face plane
    if (std::abs(s) > r) return false;

    // Compute intersection point
    intersectionPoint = obb.currentCenter - s * n;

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

float ConvexHull::getFacePenetrationDepth(const glm::vec3& point, const std::shared_ptr<Face> face) const {
    // dot(n,X) + d = 0 -> for face dot(face->plane->normal, face->vertices[0]) + d = 0
    float d = glm::dot(face->plane->normal, face->vertices[0]);
    float separation = glm::dot(face->plane->normal, point) - d;
    return std::abs(std::min(0.0f, separation));
}

FeatureID ConvexHull::getFeatureID(const glm::vec3& pointCoordinates) const {
    return FeatureID::DEFAULT;
}

void ConvexHull::render(const ShaderProgram* shader, AssetType assetType) {
    GLuint VAOFaces = 0, VBOFaces = 0, VAONormals = 0, VBONormals = 0;

    // m_expansionCounter++;
    // if (m_expansionCounter >= EXPANSION_INTERVAL && !m_hullComplete) {
    //     stepExpansion();
    //     m_expansionCounter = 0;
    // }
    glGenVertexArrays(1, &VAOFaces);
    glGenBuffers(1, &VBOFaces);

    // glGenVertexArrays(1, &VAONormals);
    // glGenBuffers(1, &VBONormals);

    std::vector<glm::vec3> currentFaces;

    for (const auto& face : m_faces) {
        currentFaces.push_back(face->vertices[0]);
        currentFaces.push_back(face->vertices[1]);
        currentFaces.push_back(face->vertices[2]);
    }

    glBindVertexArray(VAOFaces);
    glBindBuffer(GL_ARRAY_BUFFER, VBOFaces);
    
    glBufferData(GL_ARRAY_BUFFER, currentFaces.size()*sizeof(glm::vec3), currentFaces.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);    
    
    // std::vector<glm::vec3> currentNormals;
    // //     for (const auto& face : m_openFaces) {
    // //     glm::vec3 startLine = (face->vertices[0]] + face->vertices[1]] + face->vertices[2]]) * 0.333f;
    // //     currentNormals.push_back(startLine);
    // //     currentNormals.push_back(face->plane->normal * 5.0f);
    // // }
    // for (const auto& face : m_faces) {
    //     glm::vec3 startLine = (face->vertices[0] + face->vertices[1] + face->vertices[2]) * 0.333f;
    //     currentNormals.push_back(startLine);
    //     currentNormals.push_back(face->plane->normal * 5.0f);
    // }

    // glBindVertexArray(VAONormals);
    // glBindBuffer(GL_ARRAY_BUFFER, VBONormals);
    
    // glBufferData(GL_ARRAY_BUFFER, currentNormals.size()*sizeof(glm::vec3), currentNormals.data(), GL_STATIC_DRAW);
    // glEnableVertexAttribArray(0);
    // glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);    

    glBindVertexArray(VAOFaces);
    glBindBuffer(GL_ARRAY_BUFFER, VBOFaces);
    glDrawArrays(GL_TRIANGLES, 0, currentFaces.size());

    // glBindVertexArray(VAONormals);
    // glBindBuffer(GL_ARRAY_BUFFER, VBONormals);
    // glLineWidth(5.0f);  // Make lines thicker for visibility
    // glDrawArrays(GL_LINES, 0, currentNormals.size());
    // glLineWidth(1.0f);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    //     std::cout << "Rendering " << initialFaceRender.size() << " faces:" << std::endl;
    // for (size_t i = 0; i < initialFaceRender.size(); ++i) {
    //     const std::shared_ptr<Face> face = initialFaceRender[i];
    //     std::cout << "Face " << i << ": "
    //               << "(" << face->vertices[0]].x << ", " << face->vertices[0]].y << ", " << face->vertices[0]].z << ") "
    //               << "(" << face->vertices[1]].x << ", " << face->vertices[1]].y << ", " << face->vertices[1]].z << ") "
    //               << "(" << face->vertices[2]].x << ", " << face->vertices[2]].y << ", " << face->vertices[2]].z << ")"
    //               << std::endl;
        
    //     std::cout << "   Normal: "
    //               << "(" << face->plane->normal.x << ", " << face->plane->normal.y << ", " << face->plane->normal.z << ")"
    //               << std::endl;
    // }
    // std::cout << std::endl;  // Add an extra line for readability between frames

}

void Face::createFacePlane(glm::vec3 a, glm::vec3 b, glm::vec3 c) {
    plane = std::make_shared<Plane>(a, b, c);
}