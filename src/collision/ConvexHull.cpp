#include "ConvexHull.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Mesh.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Model.h"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsObject.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Triangle.h"
#include "/home/kevinshaughnessy89/engine/src/collision/OBB.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Plane.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ContactResolver.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"
#include <deque>

ConvexHull::ConvexHull(PhysicsObject& obj) {
    generateQuickHull(obj);
    calculateCenter(obj);
}

void ConvexHull::generateQuickHull(PhysicsObject& obj) {
        quickhull::QuickHull<float> qh;
        std::vector<quickhull::Vector3<float>> pointCloud;

    for (int i = 0; i < obj.objectModel->meshes.size(); ++i) {
        const auto& mesh = obj.objectModel->meshes[i];
        for (const auto& vertex : mesh.vertices) {
            pointCloud.push_back(quickhull::Vector3(vertex.position.x, vertex.position.y, vertex.position.z));
        }
    }

    this->hull = qh.getConvexHull(pointCloud, true, false);

    const auto& hullVertices = hull.getVertexBuffer();
    const auto& hullIndices = hull.getIndexBuffer();

    for (int i = 0; i < hullVertices.size(); i++) {
        glm::vec3 vertex = glm::vec3(hullVertices[i].x, hullVertices[i].y, hullVertices[i].z);
        this->vertices.push_back(vertex);
    }

    for (const auto& index : hullIndices) {
        this->indices.push_back(index);
    }

    postProcessing();
    buildMeshComponents();

    glm::vec3 min = glm::vec3(1000.0f);    
    glm::vec3 max = glm::vec3(0.0f);
    for (const auto& vertex : vertices) {
        min = glm::min(min, vertex);
        max = glm::max(max, vertex);
    } 
    std::cout << "min: " << glm::to_string(min) << std::endl;
    std::cout << "max: " << glm::to_string(max) << std::endl;
    // for (int i = 0; i < cornerIndices.size(); i++) {
    //     std::cout << "corner index: " << cornerIndices[i] << std::endl;
    // }
}

bool ConvexHull::buildMeshComponents() {
    assert(indices.size() % 3 == 0);

    for (int i = 0; i < indices.size(); i += 3) {
        
        Triangle* face = new Triangle(
            vertices[indices[i]],
            vertices[indices[i+1]],
            vertices[indices[i+2]],
            indices[i],
            indices[i+1],
            indices[i+2]
        );
        initialFaces.push_back(face);
    }
    currentFaces = initialFaces;

    createAdjacencyList();

     for (int i = 0; i < vertices.size(); ++i) {
        if (isCornerVertex(i)) {
            cornerIndices.push_back(i);
        }
    }

    return true;
}

bool ConvexHull::isCornerVertex(int vertexIndex) {
    float totalSolidAngle = 0.0f;
    for (int triangleIndex : adjacencyList[vertexIndex]) {
        float angle = calculateSolidAngle(vertexIndex, initialFaces[triangleIndex]);
        totalSolidAngle += angle;
        // std::cout << "  Triangle " << triangleIndex << ": Solid Angle = " << angle << std::endl;
        if (totalSolidAngle >= 1.9f * glm::pi<float>()) {
            return false;
        }
    }
    // std::cout << "Vertex " << vertexIndex << ": Total Solid Angle = " << totalSolidAngle << std::endl;
    return totalSolidAngle >= 0.1f * glm::pi<float>();
}

float ConvexHull::calculateSolidAngle(int vertexIndex, const Triangle* triangle) {
    glm::vec3 v = vertices[vertexIndex];
    
    std::vector<glm::vec3> edges;
    for (int i = 0; i < 3; ++i) {
        if (triangle->vertexIndices[i] != vertexIndex) {
            edges.push_back(glm::normalize(vertices[triangle->vertexIndices[i]] - v));
        }
    }
    
    if (edges.size() != 2) {
        // std::cout << "Error: Invalid number of edges for vertex " << vertexIndex << std::endl;
        return 0.0f;
    }

    float cosA = glm::dot(edges[0], edges[1]);
    float cosB = glm::dot(edges[0], triangle->normal);
    float cosC = glm::dot(edges[1], triangle->normal);

    // Clamp values to avoid domain errors in acos
    cosA = glm::clamp(cosA, -1.0f, 1.0f);
    cosB = glm::clamp(cosB, -1.0f, 1.0f);
    cosC = glm::clamp(cosC, -1.0f, 1.0f);

    float A = std::acos(cosA);
    float B = std::acos(cosB);
    float C = std::acos(cosC);

    float solidAngle = A + B + C - glm::pi<float>();

    // std::cout << "Vertex " << vertexIndex << " - Solid Angle: " << solidAngle 
    //           << " radians, " << glm::degrees(solidAngle) << " degrees" << std::endl;

    return solidAngle;
}


void ConvexHull::createAdjacencyList() {
    adjacencyList.resize(initialFaces.size(), std::vector<int>(3));
    for (int i = 0; i < initialFaces.size(); i++) {
        for (int j = 0; j < 3; j++) {
            int vertexIndex = initialFaces[i]->vertexIndices[j];
            adjacencyList[vertexIndex].push_back(i);
        }
    }
}

void ConvexHull::postProcessing() {
    float threshold = 0.1f;
    std::cout << "vertices before processing: " << vertices.size() << std::endl;
    weldVerticesAndUpdateIndices(vertices, indices, threshold);
    std::cout << "vertices after processing: " << vertices.size() << std::endl;
}

void ConvexHull::weldVerticesAndUpdateIndices(std::vector<glm::vec3>& vertices, std::vector<int>& indices, float threshold) {
    
    for (size_t i = 0; i < vertices.size(); ++i) {
        for (size_t j = i + 1; j < vertices.size(); ) {
            if (glm::distance(vertices[i], vertices[j]) <= threshold) {
                // Weld vertex j to vertex i
                
                // Update all indices that referred to j
                for (int& index : indices) {
                    if (index == j) {
                        index = i;
                    } else if (index > j) {
                        // Decrement indices that come after j, as we're about to remove j
                        --index;
                    }
                }
                
                // Remove vertex j
                vertices.erase(vertices.begin() + j);
                
                // Don't increment j, as we've removed an element and the next one has shifted into its place
            } else {
                ++j;
            }
        }
    }
    
    // Remove degenerate triangles
    for (size_t i = 0; i < indices.size(); i += 3) {
        if (indices[i] == indices[i+1] || indices[i+1] == indices[i+2] || indices[i+2] == indices[i]) {
            indices.erase(indices.begin() + i, indices.begin() + i + 3);
            i -= 3;  // Adjust for the removed triangle
        }
    }
}

std::vector<int> ConvexHull::getFurthestVertices(const glm::vec3& positon) const {}

CollisionResult* ConvexHull::intersectRay(const Ray* ray) const {

    CollisionResult* result = new CollisionResult();
    // std::cout << "testing ray against convex hull" << std::endl;
    for (const auto& face : currentFaces) {
        result = ray->intersectAABB(face->min, face->max);
        if (result->collided) {
            std::cout << "found a broad phase collision with ray and triangle" << std::endl;
            result = face->intersectRay(ray);
            if (result->collided) {
                std::cout << "found ray intersection" << std::endl;
                return result;
            } else {
                std::cout << "failed narrow phase" << std::endl;
            }
        } else {
            std::cout << "failed broad phase" << std::endl;
        }
    }

    return result;  
}

glm::vec3 ConvexHull::calculateIntersectionNormal(const glm::vec3& point) const {
    for (const auto& face : currentFaces) {
        if (face->isPointInTriangle(point)) {
            return face->normal;
        }
    }
}

void ConvexHull::update(PhysicsObject* obj) {
    
    currentFaces.clear();
    currentFaces.reserve(initialFaces.size());
    // std::cout << "initialFaces.size(): " << initialFaces.size() << std::endl;
    for (int j = 0; j < initialFaces.size(); j++) {
        Triangle* newFace = new Triangle();
        currentFaces.push_back(newFace);
        
        for (int i = 0; i < 3; i++) {
            currentFaces[j]->vertices[i] = glm::vec3( obj->modelMatrix * glm::vec4(initialFaces[j]->vertices[i], 1.0f));
        }
        // std::cout << "face " << j << " new position: " << glm::to_string(currentFaces[j]->vertices[0]) << std::endl;
        currentFaces[j]->calculateTriangleMinMax();
        currentFaces[j]->calculateNormal();
    }

    currentCenter = glm::vec3( obj->modelMatrix * glm::vec4(initialCenter, 1.0f));
}

CollisionResult* ConvexHull::collideWith(const Shape* other) const {
    // return other->collidWithConvexHull(*this);
    CollisionResult* result = new CollisionResult();
    // Implement collision logic here
    return result;
}

CollisionResult* ConvexHull::collideWithPlane(const Plane* plane) const {
    CollisionResult* result = new CollisionResult();
    bool hasPositive = false;
    bool hasNegative = false;
    float closestDistance = std::numeric_limits<float>::max();
    const glm::vec3* closestPoint = nullptr;

    for (const auto& vertex : vertices) {
        float distance = glm::dot(plane->normal, vertex) - plane->offset;
        if (std::abs(distance) < Config::EPSILON) {
            result->collided = true;
            result->intersectionPoint = vertex;
            result->normal = plane->normal;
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
            closestPoint = &vertex;
        }
        if (hasPositive && hasNegative) {
            // Hull intersects the plane
            result->collided = true;
            result->intersectionPoint = *closestPoint - plane->normal * closestDistance;
            result->normal = plane->normal;
            break;
        }
    }
    return result;
}

CollisionResult* ConvexHull::collideWithAABB(const OBB* obb) const {
    CollisionResult* result = new CollisionResult();

    for (const auto& vertex : vertices) {
        if (obb->containsPoint(vertex)) {
            result->collided = true;
            result->intersectionPoint = vertex;
            result->normal = obb->calculateIntersectionNormal(vertex);
            return result;
        }
    }
    return result;
}

CollisionResult* ConvexHull::collideWithTriangle(const Triangle* triangle) const {
    CollisionResult* result = new CollisionResult();
    
    // std::cout << "Triangle min: " << triangle->min.x << ", " << triangle->min.y << ", " << triangle->min.z << std::endl;
    // std::cout << "Triangle max: " << triangle->max.x << ", " << triangle->max.y << ", " << triangle->max.z << std::endl;
    // std::cout << "hull position: " << glm::to_string(currentCenter) << std::endl;
    // Function to test if there's a separating axis
    auto test_axis = [&](const glm::vec3& axis) {
        // std::cout << "Testing axis against hull: " << axis.x << ", " << axis.y << ", " << axis.z << std::endl;
        float min1 = std::numeric_limits<float>::max(), max1 = -std::numeric_limits<float>::max();
        float min2 = std::numeric_limits<float>::max(), max2 = -std::numeric_limits<float>::max();

        // Project hull onto axis
        for (const auto& face : currentFaces) {
            for (int i = 0; i < 3; i++) {
                float proj = glm::dot(face->vertices[i], axis);
                // std::cout << "Hull point projection: " << proj << std::endl;
                min1 = glm::min(min1, proj);
                max1 = glm::max(max1, proj);
            }
        }
        // std::cout << "Hull projection range: " << min1 << " to " << max1 << std::endl;

        // Project triangle onto axis
        for (const auto& vertex : {triangle->vertices[0], triangle->vertices[1], triangle->vertices[2]}) {
            float proj = glm::dot(vertex, axis);
            // std::cout << "Triangle vertex projection: " << proj << std::endl;
            min2 = glm::min(min2, proj);
            max2 = glm::max(max2, proj);
        }
        // std::cout << "Triangle projection range: " << min2 << " to " << max2 << std::endl;

        // Check for overlap
        return !(max1 < min2 || max2 < min1);
    };

    // Test face normals of the hull
    for (const auto& face : currentFaces) {
        // std::cout << "Testing hull face normal: " << face->normal.x << ", " << face->normal.y << ", " << face->normal.z << std::endl;
        if (!test_axis(face->normal)) {
            // std::cout << "found a non-intersecting seperating axis on face normal" << std::endl;
            return result;
        }
    }

    // Test normal of the triangle
    // std::cout << "Testing triangle normal: " << triangle->normal.x << ", " << triangle->normal.y << ", " << triangle->normal.z << std::endl;
    if (!test_axis(triangle->normal)) {
        // std::cout << "found a non-intersecting seperating axis on triangle normal" << std::endl;
        return result;
    }

    // Test cross product of edges
    for (const auto& face : currentFaces) {
        for (int i = 0; i < 3; i++) {
            glm::vec3 edge1 = face->vertices[(i + 1) % 3] - face->vertices[i];
            // std::cout << "Hull edge: " << edge1.x << ", " << edge1.y << ", " << edge1.z << std::endl;
            for (const auto& edge2 : {triangle->vertices[1] - triangle->vertices[0], triangle->vertices[2] - triangle->vertices[1], triangle->vertices[0] - triangle->vertices[2]}) {
                // std::cout << "Triangle edge: " << edge2.x << ", " << edge2.y << ", " << edge2.z << std::endl;
                glm::vec3 axis = glm::cross(edge1, edge2);
                // std::cout << "Cross product axis: " << axis.x << ", " << axis.y << ", " << axis.z << std::endl;
                if (glm::length2(axis) > 0.0001f && !test_axis(glm::normalize(axis))) {
                    // std::cout << "found a non-intersecting seperating axis on edges" << std::endl;
                    return result;
                }
            }
        }
    }

    // No separating axis found, shapes intersect
    // std::cout << "No separating axis found. Shapes intersect." << std::endl;
    result->collided = true;
    return result;
}

void ConvexHull::populateContactManifold(const Shape* other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    // return this.populateContactManifoldWithConvexHull(*this);
    // Implement contact manifold population logic here
}

void ConvexHull::populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    for (const auto& face : currentFaces) {
        // might need to negate the dot product here
        if (std::abs(glm::dot(result->normal, face->normal)) > 0.707f) { // exclude currentFaces that are more than 45 degrees away from parallel with contact normal
            glm::vec3 vertices[3] = {face->vertices[0], face->vertices[1], face->vertices[2]};
            for (int i = 0; i < 3; i++) {
                float distance = glm::dot(plane->normal, vertices[i]) - plane->offset;
                if (distance < Config::EPSILON && distance > -Config::EPSILON) {
                    contactResolver.addContactPoint(manifold, vertices[i], plane->normal, 0.0f, this, plane);
                }
                if (distance < Config::EPSILON) {
                    contactResolver.addContactPoint(manifold, vertices[i], plane->normal, -distance, this, plane); // this should make penetrationDepth positive
                }
            }
        }
    }
}

void ConvexHull::populateContactManifoldWithAABB(const OBB* obb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    // 1. Check vertex-face contacts
    for (const auto& face : currentFaces) {
        glm::vec3 vertices[3] = {face->vertices[0], face->vertices[1], face->vertices[2]};
        for (int i = 0; i < 3; i++) {
            if (std::abs(glm::dot(result->normal, face->normal)) > 0.707f) {
                const auto& vertex = vertices[i];
                if (obb->containsPoint(vertex)) {
                    contactResolver.addContactPoint(manifold, vertex, obb->calculateIntersectionNormal(vertex), 
                                    getPointPenetrationDepth(obb, vertex, result->normal), this, obb);
                }
            }
        }
    }
    // // 2. Check edge-edge contacts
    // for (const auto& edge : m_edges) {
    //     for (const auto& obbEdge : OBB::edgeIndices) {
    //         glm::vec3 point;
    //         glm::vec3 obbCorner1 = obb->currentCorners[obbEdge.first];
    //         glm::vec3 obbCorner2 = obb->currentCorners[obbEdge.second];
    //         if (edgeEdgeIntersection(edge.first, edge.second, obbCorner1, obbCorner2, point)) {
    //             contactResolver.addContactPoint(manifold, point, calculateEdgeEdgeNormal(edge.first, edge.second, obbCorner1, obbCorner2), 
    //                             calculateEdgeEdgePenetrationDepth(point, edge.first, edge.second, obbCorner1, obbCorner2), this, &obb);
    //         }
    //     }
    // }
    // 3. Check face-face contacts
    for (const auto& face : currentFaces) {
        glm::vec3 point;
        if (faceAABBIntersection(face, obb, point)) {
            contactResolver.addContactPoint(manifold, point, face->normal, getFacePenetrationDepth(point, face), this, obb);
        }
    }
}

void ConvexHull::populateContactManifoldWithTraingle(const Triangle* triangle, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {

    // edges
    // vertices
    // faces


}


float ConvexHull::getPointPenetrationDepth(const OBB* obb, const glm::vec3& point, const glm::vec3& collisionNormal) const {
    float min, max;
    float hullProjection = glm::dot(point, collisionNormal);
    obb->projectAABBOntoAxis(collisionNormal, min, max);

    float penetrationMax = max - hullProjection;
    float penetrationMin = hullProjection - min;

    return std::max({0.0f, penetrationMax, penetrationMin});
}

void ConvexHull::projectHullOntoAxis(const glm::vec3& axis, float& min, float& max) const {

}

float ConvexHull::getHullPenetrationDepth(const glm::vec3& axis, const OBB* obb) const {
    float minA = 0, maxA = 0, minB = 0, maxB = 0;
    projectHullOntoAxis(axis, minA, maxA);
    obb->projectAABBOntoAxis(axis, minB, maxB);

    return std::min(maxA - minB, maxB - minA);
}

void ConvexHull::calculateCenter(PhysicsObject& obj) {
    float* max = obj.objectModel->getMaxCoordinates();
    float* min = obj.objectModel->getMinCoordinates();

    // Calculate the center
    initialCenter = glm::vec3(
        (max[0] + min[0]) / 2.0f,
        (max[1] + min[1]) / 2.0f,
        (max[2] + min[2]) / 2.0f
    );
    currentCenter = initialCenter;
    this->max = glm::vec3(max[0], max[1], max[2]);
    this->min = glm::vec3(min[0], min[1], min[2]);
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

bool ConvexHull::faceAABBIntersection(Triangle* face, const OBB* obb, glm::vec3& intersectionPoint) const {
    // Get face vertices
    glm::vec3 v0 = face->vertices[0];
    glm::vec3 v1 = face->vertices[1];
    glm::vec3 v2 = face->vertices[2];

    // Face plane equation: dot(n, X) + d = 0
    glm::vec3 n = face->normal;
    float d = -glm::dot(n, v0);

    // Project OBB onto face normal - radius of obb projection on plane
    float r = obb->r[0] * std::abs(n.x) +
              obb->r[1] * std::abs(n.y) +
              obb->r[2] * std::abs(n.z);

    // Compute distance of OBB center to face plane
    float s = glm::dot(n, obb->currentCenter) + d;

    // No intersection if OBB is too far from face plane
    if (std::abs(s) > r) return false;

    // Compute intersection point
    intersectionPoint = obb->currentCenter - s * n;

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

float ConvexHull::getFacePenetrationDepth(const glm::vec3& point, Triangle* face) const {
    // dot(n,X) + d = 0 -> for face dot(face->normal, face->vertices[0]) + d = 0
    float d = glm::dot(face->normal, face->vertices[0]);
    float separation = glm::dot(face->normal, point) - d;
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

    std::vector<glm::vec3> renderFaces;

    for (const auto& face : initialFaces) {
        renderFaces.push_back(face->vertices[0]);
        renderFaces.push_back(face->vertices[1]);
        renderFaces.push_back(face->vertices[2]);
    }

    glBindVertexArray(VAOFaces);
    glBindBuffer(GL_ARRAY_BUFFER, VBOFaces);
    
    glBufferData(GL_ARRAY_BUFFER, renderFaces.size()*sizeof(glm::vec3), renderFaces.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);    
    
    // std::vector<glm::vec3> currentNormals;
    // //     for (const auto& face : m_openFaces) {
    // //     glm::vec3 startLine = (face->vertices[0]] + face->vertices[1]] + face->vertices[2]]) * 0.333f;
    // //     currentNormals.push_back(startLine);
    // //     currentNormals.push_back(face->normal * 5.0f);
    // // }
    // for (const auto& face : currentFaces) {
    //     glm::vec3 startLine = (face->vertices[0] + face->vertices[1] + face->vertices[2]) * 0.333f;
    //     currentNormals.push_back(startLine);
    //     currentNormals.push_back(face->normal * 5.0f);
    // }

    // glBindVertexArray(VAONormals);
    // glBindBuffer(GL_ARRAY_BUFFER, VBONormals);
    
    // glBufferData(GL_ARRAY_BUFFER, currentNormals.size()*sizeof(glm::vec3), currentNormals.data(), GL_STATIC_DRAW);
    // glEnableVertexAttribArray(0);
    // glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);    

    glBindVertexArray(VAOFaces);
    glBindBuffer(GL_ARRAY_BUFFER, VBOFaces);
    glDrawArrays(GL_TRIANGLES, 0, renderFaces.size());

    // glBindVertexArray(VAONormals);
    // glBindBuffer(GL_ARRAY_BUFFER, VBONormals);
    // glLineWidth(5.0f);  // Make lines thicker for visibility
    // glDrawArrays(GL_LINES, 0, currentNormals.size());
    // glLineWidth(1.0f);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    //     std::cout << "Rendering " << initialFaceRender.size() << " currentFaces:" << std::endl;
    // for (size_t i = 0; i < initialFaceRender.size(); ++i) {
    //     const std::shared_ptr<Face> face = initialFaceRender[i];
    //     std::cout << "Face " << i << ": "
    //               << "(" << face->vertices[0]].x << ", " << face->vertices[0]].y << ", " << face->vertices[0]].z << ") "
    //               << "(" << face->vertices[1]].x << ", " << face->vertices[1]].y << ", " << face->vertices[1]].z << ") "
    //               << "(" << face->vertices[2]].x << ", " << face->vertices[2]].y << ", " << face->vertices[2]].z << ")"
    //               << std::endl;
        
    //     std::cout << "   Normal: "
    //               << "(" << face->normal.x << ", " << face->normal.y << ", " << face->normal.z << ")"
    //               << std::endl;
    // }
    // std::cout << std::endl;  // Add an extra line for readability between frames

}