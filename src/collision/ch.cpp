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

void ConvexHull::render(const ShaderProgram* shader, AssetType assetType) {
    GLuint VAOFaces = 0, VBOFaces = 0, VAONormals = 0, VBONormals = 0;
    // Calculate face centers
    std::vector<glm::vec3> faceCenters;
    for (size_t i = 0; i < initialFaceRender.size(); i += 3) {
        glm::vec3 faceCenter = (initialFaceRender[i] + initialFaceRender[i+1] + initialFaceRender[i+2]) / 3.0f;
        faceCenters.push_back(faceCenter);
    }

    // Calculate tetrahedron center
    glm::vec3 tetraCenter(0);
    for (const auto& fc : faceCenters) {
        tetraCenter += fc;
    }
    tetraCenter /= faceCenters.size();

    // Move faces and normals
    std::vector<glm::vec3> separatedFaces = initialFaceRender;
    std::vector<glm::vec3> separatedNormals = initialNormalRender;
    float separationDistance = 3.0f; // Adjust this value to increase or decrease separation

    for (size_t i = 0, j = 0; i < separatedFaces.size(); i += 3, j += 2) {
        glm::vec3 faceCenter = faceCenters[i/3];
        glm::vec3 moveDirection = glm::normalize(faceCenter - tetraCenter);
        glm::vec3 moveVector = moveDirection * separationDistance;
        
        // Move face vertices
        separatedFaces[i] += moveVector;
        separatedFaces[i+1] += moveVector;
        separatedFaces[i+2] += moveVector;
        
        // Move normal start and end points
        separatedNormals[j] += moveVector;
        separatedNormals[j+1] += moveVector;

      // for (const auto& face : m_faces) {
        //     faceRenderData.push_back(points[face->vertices[0]]);
        //     faceRenderData.push_back(points[face->vertices[1]]);
        //     faceRenderData.push_back(points[face->vertices[2]]);
        // }
        std::cout << "Rendering " << initialFaceRender.size() / 3 << " triangles." << std::endl;
        for (size_t i = 0; i < initialFaceRender.size(); i += 3) {
            std::cout << "Triangle " << i/3 << ": " 
                    << glm::to_string(initialFaceRender[i]) << ", "
                    << glm::to_string(initialFaceRender[i+1]) << ", "
                    << glm::to_string(initialFaceRender[i+2]) << ", Normal: "
                    << "start: " << glm::to_string(initialNormalRender[i])
                    << " end: " << glm::to_string(initialNormalRender[2*i+1]) << std::endl;
        }

        for (size_t i = 0; i < initialFaceRender.size(); i += 3) {
            glm::vec3 center = (initialFaceRender[i] + initialFaceRender[i+1] + initialFaceRender[i+2]) / 3.0f;
            std::cout << "Triangle " << i/3 << " center: " << glm::to_string(center) << "\n";
        }
        
        glGenVertexArrays(1, &VAOFaces);
        glGenBuffers(1, &VBOFaces);

        glBindVertexArray(VAOFaces);
        glBindBuffer(GL_ARRAY_BUFFER, VBOFaces);
        glBufferData(GL_ARRAY_BUFFER, separatedFaces.size()*sizeof(glm::vec3), separatedFaces.data(), GL_STATIC_DRAW);
        
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
    }

        // for (const auto& face : m_faces) {
        //     normalRenderData.push_back(face->normal);
        //     glm::vec3 startLine = points[face->vertices[0]] + points[face->vertices[1]] + points[face->vertices[2]] * 0.333f;
        //     normalRenderData.push_back(startLine);
        // }

        glGenVertexArrays(1, &VAONormals);
        glGenBuffers(1, &VBONormals);

        glBindVertexArray(VAONormals);
        glBindBuffer(GL_ARRAY_BUFFER, VBONormals);
        glBufferData(GL_ARRAY_BUFFER, separatedNormals.size()*sizeof(glm::vec3), separatedNormals.data(), GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);


    glBindVertexArray(VAOFaces);
    glBindBuffer(GL_ARRAY_BUFFER, VBOFaces);
    glDrawArrays(GL_TRIANGLES, 0, initialFaceRender.size());
    
    glBindVertexArray(VAONormals);
    glBindBuffer(GL_ARRAY_BUFFER, VBONormals);
    glLineWidth(5.0f);  // Make lines thicker for visibility
    glDrawArrays(GL_LINES, 0, initialNormalRender.size());
    glLineWidth(1.0f);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

int OctTreeNode::numNodes = 0;

ConvexHull::ConvexHull(PhysicsObject& obj) {
    size_t processedVertices = 0;
    for (size_t i = 0; i < obj.objectModel->meshes.size(); ++i) {
        const auto& mesh = obj.objectModel->meshes[i];
        for (const auto& vertex : mesh.vertices) {
            points.push_back(glm::vec3(vertex.position));
            processedVertices++;
        }
    }

    auto compareVec3 = [](const glm::vec3& a, const glm::vec3 b) {
        return std::tie(a.x, a.y, a.z) < std::tie(b.x,b.y,b.z);
    };

    std::sort(points.begin(), points.end(), compareVec3);
    std::cout << "sorted" << std::endl;
    auto equateVec3 = [](const glm::vec3& a, const glm::vec3 b) {
        return a.x == b.x && a.y == b.y && a.z == b.z;
    };

    points.erase(std::unique(points.begin(), points.end(), equateVec3), points.end());
    std::cout << "Points vector after init: " << points.size() << std::endl;


    for (int i = 0; i < points.size(); i++) {
        pointsIndices.push_back(i);
    }

    float* max = obj.objectModel->getMaxCoordinates();
    float* min = obj.objectModel->getMinCoordinates();

    float range = 0.0f;
    for (int i = 0; i < 3; i++) {
        float seperation = max[i] - min[i];
        if (seperation > range) {
            range = seperation;
        }
    }
    this->octTreeRange = range;

    calculateCenter(obj);
    buildOctTree();
    generate();
}

void ConvexHull::buildOctTree() {
    int previousNumNodes = octTreeRoot->numNodes;
    glm::vec3 rootCenter = glm::vec3(0.0f);
    octTreeRoot = new OctTreeNode(  rootCenter, octTreeRange, points, pointsIndices);
    std::cout << "pointsIndices: " << pointsIndices.size() << " points: " << points.size() << std::endl; 
    for (int i = 0; i < pointsIndices.size(); i++) {
        octTreeRoot->insert(i);
    }

    std::cout << "numNodes after build:" << octTreeRoot->numNodes - previousNumNodes << std::endl;
 //   octTreeRoot->printTree(2);
}

// void OctTreeNode::printTree(int depth) const {
//     std::string indent(depth * 2, ' ');
    
//     // Print node information
//     std::cout << indent << "Node at (" << center.x << ", " << center.y << ", " << center.z 
//               << "), size: " << size << std::endl;
    
//     if (children[0]) {
//         // This is an internal node
//         std::cout << indent << "Internal node with " << numNodes << " descendants" << std::endl;
        
//         // Check consistency of child nodes
//         for (int i = 0; i < 8; ++i) {
//             glm::vec3 expectedCenter = center + glm::vec3(
//                 ((i & 1) ? size/4 : -size/4),
//                 ((i & 2) ? size/4 : -size/4),
//                 ((i & 4) ? size/4 : -size/4)
//             );
            
//             if (children[i]->center != expectedCenter) {
//                 std::cout << indent << "WARNING: Child " << i << " has unexpected center" << std::endl;
//                 std::cout << indent << "  Expected: (" << expectedCenter.x << ", " 
//                           << expectedCenter.y << ", " << expectedCenter.z << ")" << std::endl;
//                 std::cout << indent << "  Actual:   (" << children[i]->center.x << ", " 
//                           << children[i]->center.y << ", " << children[i]->center.z << ")" << std::endl;
//             }
            
//             if (std::abs(children[i]->size - size/2) > 1e-6) {
//                 std::cout << indent << "WARNING: Child " << i << " has unexpected size" << std::endl;
//                 std::cout << indent << "  Expected: " << size/2 << std::endl;
//                 std::cout << indent << "  Actual:   " << children[i]->size << std::endl;
//             }
            
//             // Recursively debug print child nodes
//             children[i]->printTree(depth + 1);
//         }
//     } else {
//         // This is a leaf node
//         std::cout << indent << "Leaf node with " << numPoints << " points:" << std::endl;
//         for (int i = 0; i < numPoints; ++i) {
//             std::cout << indent << "  (" << pointsoctTreePoints[i].x << ", " 
//                       << octTreePoints[i].y << ", " << octTreePoints[i].z << ")";
            
//             // Check if the point is actually inside this node
//         //  //   if (!isPointInside(octTreePoints[i])) {
//         //         std::cout << " WARNING: Point outside node boundaries!";
//         //     }
//             std::cout << std::endl;
//         }
//     }
// }

bool OctTreeNode::isPointInside(int point) {
    glm::vec3 pointVector = points[pointsIndices[point]];
    if (pointVector.x >= center.x - size / 2 && pointVector.x <= center.x + size / 2 &&  
        pointVector.y >= center.y - size / 2 && pointVector.y <= center.y + size / 2 &&  
        pointVector.z >= center.z - size / 2 && pointVector.z <= center.z + size / 2) {
            return true;
    }
    return false;
}

int ConvexHull::getFurthestPoint(Face* face, OctTreeNode* node) {
    glm::vec3 faceCenter = (points[face->vertices[0]] + points[face->vertices[1]] + points[face->vertices[2]]) / 3.0f;
    float maxDistance = -std::numeric_limits<float>::max();
    int furthestPoint = -1;
    bool pointFound = false;
    const float EPSILON = 1e-3;

    std::function<void(OctTreeNode*)> search = [&](OctTreeNode* node) {
        if (!node->children[0] && node->numPoints == 0) {
            return;
        }   
        if (!node->children[0]) {
            // Leaf node
            if (processedPoints.size() != 0) {
                for (int i = 0; i < node->numPoints; i++) {
                    if (std::find(processedPoints.begin(), processedPoints.end(), node->octTreePoints[i]) != processedPoints.end()) {
                        std::cout << "skipped algo for point" << node->octTreePoints[i] << std::endl;
                        return;
                    }
                }
            }
            for (int i = 0; i < node->numPoints; i++) {
                float distance = glm::dot((points[node->octTreePoints[i]]), face->normal);
                if (distance > 0 && distance > maxDistance) {
                        maxDistance = distance;
                        furthestPoint = node->octTreePoints[i];
                        pointFound = true;
                }
            }
        } else {
            // Internal node - decide which children to search
            for (int i = 0; i < 8; i++) {
                glm::vec3 cornerOffset(
                    (i & 1) ? node->size/2 : -node->size/2,
                    (i & 2) ? node->size/2 : -node->size/2,
                    (i & 4) ? node->size/2 : -node->size/2
                );
                glm::vec3 cornerPoint = node->center + cornerOffset;
                float cornerDistance = glm::dot(cornerPoint, face->normal);
                if (cornerDistance > maxDistance) {
                    search(node->children[i]);
                }
            }
        }
    };

    search(octTreeRoot);

    if (!pointFound) {
        std::cout << "falling back to brute force search" << std::endl;
        for (const auto& point : pointsIndices) {
            bool duplicatePoint = false;
            for (int i = 0; i < processedPoints.size(); i++) {
                if (std::find(processedPoints.begin(), processedPoints.end(), point) != processedPoints.end()) {
                    duplicatePoint = true;
                }
            }

            if (!duplicatePoint) {
                float distance = glm::dot(points[point], face->normal);
                if (distance > 0 && distance > maxDistance) {
                    maxDistance = distance;
                    furthestPoint = point;
                    std::cout << "found point " << point << std::endl;
                }
            } else {
                std::cout << "skipped brute force for point " << point << std::endl;
            }
        }
        if (furthestPoint != -1) {
            processedPoints.push_back(furthestPoint);
        }
        
        return furthestPoint;
    } else {
        if (furthestPoint != -1) {
            processedPoints.push_back(furthestPoint);
        }
        
        return furthestPoint;
    }
}


OctTreeNode* OctTreeNode::find(int point) {
    if (!isPointInside(point)) {
        return nullptr;
    }
    else if (children[0]) {
        int index = getOctantIndex(point);
        children[index]->find(point);
    }
    else if (isPointInside(point)) {
        return this;
    }
    else {
        return nullptr;
    }
}

void OctTreeNode::insert(int point) {
    // point is not in this node
    if (!isPointInside(point)) {
        return;
    }
    // if this is an internal node, add point to a child
    else if (children[0]) {
        int index = getOctantIndex(point);
        children[index]->insert(point);
    }
    // if the node isn't full add point
    else if (numPoints < MAX_POINTS && !children[0]) {
        octTreePoints[numPoints++] = point;
    } 
    else if (numPoints == MAX_POINTS && !children[0]) {
        // if the node is full, subdivide and redistribute points
        subdivide();
        for (int i = 0; i < numPoints; i++) {
            int index = getOctantIndex(octTreePoints[i]);
            children[index]->insert(octTreePoints[i]);
        }
        
        int index = getOctantIndex(point);
        children[index]->insert(point);
        numPoints = 0;
    }
}

void OctTreeNode::subdivide() {
    if (children[0]) return;
    float newSize = size / 2;
    float offset = newSize / 2;

    for (int i = 0; i < 8; ++i) {
        float x = ((i & 1) ? offset : -offset);
        float y = ((i & 2) ? offset : -offset);
        float z = ((i & 4) ? offset : -offset);
        glm::vec3 newCenter = center + glm::vec3(x, y, z);
        this->numNodes++;
        children[i] = new OctTreeNode(newCenter, newSize, points, pointsIndices);
    }
}

int OctTreeNode::getOctantIndex(int point) const {
    int index = 0;
    if (points[point].x >= center.x) index |= 1;
    if (points[point].y >= center.y) index |= 2;
    if (points[point].z >= center.z) index |= 4;
    return index;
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


int ConvexHull::findThirdPoint(int firstPoint, int secondPoint) const {
    int maxDistancePoint = -1;
    float maxAngle = 0.0f;
    glm::vec3 edge = points[secondPoint] - points[firstPoint];

    for (int i = 0; i < points.size(); i++) {
        if (i != firstPoint && i != secondPoint) {
            glm::vec3 toPoint = points[i] - points[firstPoint];
            float angle = glm::angle(edge, toPoint);
            if (angle > maxAngle) {
                maxDistancePoint = i;
                maxAngle = angle;
            }
        }
    }

    return maxDistancePoint;
}

std::vector<int> ConvexHull::getFurthestVertices(const glm::vec3& positon) const {}


int ConvexHull::findFourthPoint(const Face& initialFace) {
    const float EPSILON = 1e-4;

    if (points.size() < 4) {
        return -1;
    }

    float maxDistance = EPSILON; // Use a small epsilon instead of 0 to avoid numerical precision issues
    int furthestPoint = -1;

    for (int i = 0; i < points.size(); ++i) {
        if (i == initialFace.vertices[0] || i == initialFace.vertices[1] || i == initialFace.vertices[2]) {
            continue;
        }
        // check if point is on line perpendicular from face
        // line equation y = mx + b
        // m is the normal vector, b is the center of the face
        // if (points[i] == initialFace.normal)
        glm::vec3 vectorToPoint = points[i] - points[initialFace.vertices[0]];
        float distance = glm::dot(initialFace.normal, vectorToPoint);
        if (distance > 0 && distance > maxDistance) {
            maxDistance = distance;
            furthestPoint = i;
        }
    }

    if (maxDistance <= EPSILON) {
        return -1;
    }
    return furthestPoint;
}

glm::vec3 ConvexHull::calculateNormal(int a, int b, int c) const {
    glm::vec3 edge1 = points[b] - points[a];
    glm::vec3 edge2 = points[c] - points[a];
    glm::vec3 normal = glm::cross(edge1, edge2);
    normal = glm::normalize(normal);
    return normal;
}

void ConvexHull::enforceOutwardNormal(Face* face) {
    float scalar = 1.0f / 3.0f;
    glm::vec3 faceCenter = (points[face->vertices[0]] + points[face->vertices[1]] + points[face->vertices[2]]) * scalar;
    glm::vec3 vectorToCenter = this->currentCenter - faceCenter;
    if (glm::dot(face->normal, vectorToCenter) > 0) {
        face->normal = -face->normal;
    }
}

bool ConvexHull::isFaceVisible(const Face& face, const glm::vec3& point) const {
    return glm::dot(face.normal, point - points[face.vertices[0]]) > 0;
}

void ConvexHull::addEdges(const Face& face) {
    std::pair<int, int> edges[3] = {
        {face.vertices[0], face.vertices[1]},
        {face.vertices[1], face.vertices[2]},
        {face.vertices[2], face.vertices[0]}
    };

    for (const auto& edge : edges) {
        int a = edge.first;
        int b = edge.second;
        if (a > b) std::swap(a, b);
        m_edges.insert({a, b});
    }
}

// void ConvexHull::verifyConvexHull() {
//     // V - E + F = 2
//     faces = m_faces;
//     faces.sort(faces.begin(), faces.end());
//     auto last = std::unique(faces.begin(), faces.end());
//     face.erase(last, faces.end());
//     bool firstTest = faces.size()*3 - m_edges.size() + faces.size() == 2;
//     // Each edge should be a part of at least two faces
//     // each vertex should be connected to at least 3 other vertices
// }

#include <iostream>
#include <iomanip>

void ConvexHull::generate() {
    // Have to ensure normal of face is correctly updated after splitting so that it points
    // out of the hull
    std::cout << "Starting Convex Hull generation\n";
    
    int firstPoint = findInitialPoint();
    int secondPoint = findSecondPoint(firstPoint);
    int thirdPoint = findThirdPoint(firstPoint, secondPoint);
    
    // std::cout << "Initial tetrahedron points: " << firstPoint << ", " << secondPoint << ", " << thirdPoint << "\n";
    
    std::vector<int> initialFaceIndices = {firstPoint, secondPoint, thirdPoint};
    Face initialFace = Face(initialFaceIndices[0], initialFaceIndices[1], initialFaceIndices[2]);
    initialFace.normal = calculateNormal(initialFaceIndices[0], initialFaceIndices[1], initialFaceIndices[2]);

    std::cout << "Initial face: " << initialFace.vertices[0] << ", " << initialFace.vertices[1] << ", " << initialFace.vertices[2] << "\n";
    std::cout << "Initial face normal: " << initialFace.normal.x << ", " << initialFace.normal.y << ", " << initialFace.normal.z << "\n";
    
    unprocessedFaces.push_back(initialFace);
    addEdges(initialFace);

    int fourthPoint = findFourthPoint(initialFace);

    // Create three more faces to complete the tetrahedron
    for (int i = 0; i < 3; ++i) {
        Face nextFace = Face(initialFaceIndices[i], initialFaceIndices[(i+1)%3], fourthPoint);
        nextFace.normal = calculateNormal(initialFaceIndices[i], initialFaceIndices[(i+1)%3], fourthPoint);
        std::cout << "Additional tetrahedron face " << i << ": " << nextFace.vertices[0] << ", " << nextFace.vertices[1] << ", " << nextFace.vertices[2] << "\n";
        std::cout << "Face normal: " << nextFace.normal.x << ", " << nextFace.normal.y << ", " << nextFace.normal.z << "\n";
        unprocessedFaces.push_back(nextFace);
        addEdges(nextFace);
    }
    std::cout << "Processing initial faces:\n";
    for (auto& face : unprocessedFaces) {
        processFace(&face);
        std::cout << "Completed processing face: " << face.vertices[0] << ", " << face.vertices[1] << ", " << face. vertices[2] << "\n";
    }

    for (const auto& face : m_faces) {
        std::cout << "Final face: " << face.vertices[0] << ", " << face.vertices[1] << ", " << face.vertices[2] << "\n";
    }
    
    for (const auto& edge : m_edges) {
        std::cout << "Final edge: " << edge.first << ", " << edge.second << "\n";
    }
}

void ConvexHull::cullPoints() {
    std::cout << "points before culling: " << pointsIndices.size() << std::endl;
    std::vector<int> pointsToKeep;
    
    for (const auto& face : unprocessedFaces) {
        for (int i = 0; i < pointsIndices.size(); i++) {
            if (isFaceVisible(*face, points[pointsIndices[i]])) {
                pointsToKeep.push_back(i);
            }        
        }
    }

    pointsIndices = std::move(pointsToKeep);
    std::cout << "points after culling: " << pointsIndices.size() << std::endl;
    buildOctTree();
}

std::vector<Face*> ConvexHull::expandFace(Face* currentFace) {
    std::vector<Face*> newFaces;
    enforceOutwardNormal(currentFace);
    int furthestPoint = getFurthestPoint(currentFace, octTreeRoot);

    if (furthestPoint != -1 && furthestPoint < points.size()) { 
        std::cout << "Creating child faces:\n";
        for (int j = 0; j < 3; ++j) {
            int v1 = node->vertices[j];
            int v2 = node->vertices[(j+1) % 3];
            Face* newFace = new Face(v1, v2, furthestPoint);
            newFace->normal = calculateNormal(v1, v2, furthestPoint);
            std::cout << "  Child face " << j << ": " << v1 << ", " << v2 << ", " << furthestPoint << "\n";
            std::cout << "  Normal: " << newFace->normal.x << ", " << newFace->normal.y << ", " << newFace->normal.z << "\n";
            m_edges.insert(minmax(v1, furthestPoint));
            m_edges.insert(minmax(v2, furthestPoint));
            m_edges.erase(minmax(v1, v2));
            newFaces.push_back(newFace);
        }
    } else {
        std::cout << "Invalid vertex indices, skipping face creation" << std::endl;
    }

    return newFaces;
}

bool ConvexHull::isSurfaceFace(Face* currentFace) {
    for (int i = 0; i < pointsIndices.size(); i++) {
        if (isFaceVisible(*node, points[pointsIndices[i]])) {
            surfaceFace = false;
        }
    }
    if (surfaceFace) {
        std::cout << "found surface face (isFaceVisible condition), no point culling" << std::endl;
        return true;
    } else return false;
}

void ConvexHull::render(const ShaderProgram* shader, AssetType assetType) {
    static GLuint VAOFaces = 0, VBOFaces = 0, VAONormals = 0, VBONormals = 0;

    if (VAOFaces == 0) {
        // for (const auto& face : m_faces) {
        //     faceRenderData.push_back(points[face->vertices[0]]);
        //     faceRenderData.push_back(points[face->vertices[1]]);
        //     faceRenderData.push_back(points[face->vertices[2]]);
        // }

        glGenVertexArrays(1, &VAOFaces);
        glGenBuffers(1, &VBOFaces);

        glBindVertexArray(VAOFaces);
        glBindBuffer(GL_ARRAY_BUFFER, VBOFaces);
        glBufferData(GL_ARRAY_BUFFER, faceRenderData.size()*sizeof(float), faceRenderData.data(), GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(float)*3, (void*)0);
    }

    if (VAONormals == 0)  {
        for (const auto& face : m_faces) {
            normalRenderData.push_back(face->normal);
            glm::vec3 startLine = points[face->vertices[0]] + points[face->vertices[1]] + points[face->vertices[2]] * 0.333f;
            normalRenderData.push_back(startLine);

        }

        glGenVertexArrays(1, &VAONormals);
        glGenBuffers(1, &VBONormals);

        glBindVertexArray(VAONormals);
        glBindBuffer(GL_ARRAY_BUFFER, VBONormals);
        glBufferData(GL_ARRAY_BUFFER, normalRenderData.size()*sizeof(float), normalRenderData.data(), GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(float)*3, (void*)0);
    }

    glBindVertexArray(VAOFaces);
    glBindBuffer(GL_ARRAY_BUFFER, VBOFaces);
    glDrawArrays(GL_TRIANGLES, 0, faceRenderData.size() / 3);

    glBindVertexArray(VAONormals);
    glBindBuffer(GL_ARRAY_BUFFER, VBONormals);
    glDrawArrays(GL_LINES, 0, normalRenderData.size() / 3);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void ConvexHull::processFaces(Face* node) {
    
    std::queue<Face*> unprocessedFaces;

    while (!unprocessedFaces.empty()) {
        Face* currentFace = unprocessedFaces.front();
        unprocessedFaces.pop();

        if (isSurfaceFace(currentFace)) {
            currentFace->status = SURFACE;
        } else {
            std::vector<Face*> newFaces = expandFace(currentFace);
            for (Face* face : newFaces) {
                unprocessedFaces.push_back(face);
            }
            currentFace->status = DISCARDED;
        }

    if (pointsIndices.size() < 2) {
        std::cout << "pointIndices almost empty, adding face and returning..." << std::endl;
         m_faces.push_back(*node);
        return;
    }

    std::cout << "\nProcessing face: " << node->vertices[0] << ", " << node->vertices[1] << ", " << node->vertices[2] << "\n";
    //std::cout << "Face normal before enforcement: " << node->normal.x << ", " << node->normal.y << ", " << node->normal.z << "\n";
    enforceOutwardNormal(node);
    //std::cout << "Face normal after enforcement: " << node->normal.x << ", " << node->normal.y << ", " << node->normal.z << "\n";
    int furthestPoint = getFurthestPoint(node, octTreeRoot);
    std::cout << "furthest point: " << furthestPoint << std::endl;
    if (furthestPoint == -1) {
        std::cout << "furthest point = -1 - SEARCHING:" << std::endl;
        for (int i = 0; i < pointsIndices.size(); i++) {
            if (isFaceVisible(*node, points[pointsIndices[i]])) {
                std::cout << "found visible point: " << i << std::endl;
            }
        }
    }

    std::cout << "points before culling: " << pointsIndices.size() << std::endl;
    std::vector<int> pointsToKeep;
    bool surfaceFace = true;
    for (int i = 0; i < pointsIndices.size(); i++) {
        if (isFaceVisible(*node, points[pointsIndices[i]])) {
            pointsToKeep.push_back(i);
            surfaceFace = false;
        }
    }
        if (surfaceFace) {
            std::cout << "found surface face (isFaceVisible condition), no point culling" << std::endl;
            m_faces.push_back(*node);
            return;
    }
    pointsIndices = std::move(pointsToKeep);
    std::cout << "points after culling: " << pointsIndices.size() << std::endl;
    buildOctTree();

    if (furthestPoint != -1 && furthestPoint < points.size()) { 
        std::cout << "Creating child faces:\n";
        for (int j = 0; j < 3; ++j) {
            int v1 = node->vertices[j];
            int v2 = node->vertices[(j+1) % 3];
            Face* newFace = new Face(v1, v2, furthestPoint);
            newFace->normal = calculateNormal(v1, v2, furthestPoint);
            std::cout << "  Child face " << j << ": " << v1 << ", " << v2 << ", " << furthestPoint << "\n";
            std::cout << "  Normal: " << newFace->normal.x << ", " << newFace->normal.y << ", " << newFace->normal.z << "\n";
            m_edges.insert(minmax(v1, furthestPoint));
            m_edges.insert(minmax(v2, furthestPoint));
            m_edges.erase(minmax(v1, v2));
            unprocessedFaces.push_back(*newFace);
        }
    } else {
        std::cout << "Invalid vertex indices, skipping face creation" << std::endl;
    }
}

std::pair<int, int> ConvexHull::minmax(int a, int b) {
    return a < b ? std::make_pair(a, b) : std::make_pair(b, a);
}

CollisionResult& ConvexHull::intersectRay(const Ray& ray) const {
    CollisionResult* result = new CollisionResult();
    result->collided = false;
    float nearestDistance = std::numeric_limits<float>::max();

    for (const auto& face : m_faces) {
        glm::vec3 normal = face.normal;
        float d = -glm::dot(normal, points[face.vertices[0]]);
        float denom = glm::dot(normal, ray.direction);
        if (std::abs(denom) > 1e-6f) { // Not parallel
            float t = -(glm::dot(normal, ray.origin) + d) / denom;
            if (t >= 0.0f) { // In front of ray origin
                glm::vec3 intersectionPoint = ray.origin + t * ray.direction;

                // Now check if point is inside face boundaries
                if (isPointInsideFace(intersectionPoint, face)) {
                    if (t < nearestDistance) {
                        nearestDistance = t;
                        result->collided = true;
                        result->intersectionPoint = intersectionPoint;
                        result.normal = normal;
                    }
                }
            }
        }
    }
    return result;
}

glm::vec3 ConvexHull::calculateIntersectionNormal(const glm::vec3& point) const {
    for (const auto& face : m_faces) {
        if (isPointInsideFace(point, face)) {
            return calculateNormal(face.vertices[0], face.vertices[1], face.vertices[2]);
        }
    }
}

bool ConvexHull::isPointInsideFace(const glm::vec3& P, const Face& face) const {
    glm::vec3 A = points[face.vertices[0]];
    glm::vec3 B = points[face.vertices[1]];
    glm::vec3 C = points[face.vertices[2]];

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

CollisionResult& ConvexHull::collideWith(const Shape& other) const {
    // return other.collidWithConvexHull(*this);
    CollisionResult* result = new CollisionResult();
    // Implement collision logic here
    return result;
}

CollisionResult& ConvexHull::collideWithPlane(const Plane& plane) const {
    CollisionResult* result = new CollisionResult();
    bool hasPositive = false;
    bool hasNegative = false;
    float closestDistance = std::numeric_limits<float>::max();
    const glm::vec3* closestPoint = nullptr;

    for (const auto& point : points) {
        float distance = glm::dot(plane.normal, point) - plane.offset;
        if (std::abs(distance) < Config::EPSILON) {
            result->collided = true;
            result->intersectionPoint = point;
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
            result->collided = true;
            result->intersectionPoint = *closestPoint - plane.normal * closestDistance;
            result.normal = plane.normal;
            break;
        }
    }
    return result;
}

CollisionResult& ConvexHull::collideWithAABB(const OBB& obb) const {
    CollisionResult* result = new CollisionResult();

    for (const auto& point : points) {
        if (obb.containsPoint(point)) {
            result->collided = true;
            result->intersectionPoint = point;
            result.normal = obb.calculateIntersectionNormal(point);
            return result;
        }
    }
    return result;
}

void ConvexHull::populateContactManifold(const Shape& other, ContactManifold& manifold, const CollisionResult& result, ContactResolver& contactResolver) const {
    // return this.populateContactManifoldWithConvexHull(*this);
    // Implement contact manifold population logic here
}

void ConvexHull::populateContactManifoldWithPlane(const Plane& plane, ContactManifold& manifold, const CollisionResult& result, ContactResolver& contactResolver) const {
    for (const auto& face : m_faces) {
        // might need to negate the dot product here
        if (std::abs(glm::dot(result.normal, face.normal)) > 0.707f) { // exclude faces that are more than 45 degrees away from parallel with contact normal
            int vertices[3] = {face.vertices[0], face.vertices[1], face.vertices[2]};
            for (int i = 0; i < 3; i++) {
                float distance = glm::dot(plane.normal, points[vertices[i]]) - plane.offset;
                if (distance < Config::EPSILON && distance > -Config::EPSILON) {
                    contactResolver.addContactPoint(manifold, points[vertices[i]], plane.normal, 0.0f, this, &plane);
                }
                if (distance < Config::EPSILON) {
                    contactResolver.addContactPoint(manifold, points[vertices[i]], plane.normal, -distance, this, &plane); // this should make penetrationDepth positive
                }
            }
        }
    }
}

void ConvexHull::populateContactManifoldWithAABB(const OBB& obb, ContactManifold& manifold, const CollisionResult& result, ContactResolver& contactResolver) const {
    // 1. Check vertex-face contacts
    for (const auto& face : m_faces) {
        int vertices[3] = {face.vertices[0], face.vertices[1], face.vertices[2]};
        for (int i = 0; i < 3; i++) {
            if (std::abs(glm::dot(result.normal, face.normal)) > 0.707f) {
                const auto& vertex = points[vertices[i]];
                if (obb.containsPoint(vertex)) {
                    contactResolver.addContactPoint(manifold, vertex, obb.calculateIntersectionNormal(vertex), 
                                    getPointPenetrationDepth(obb, vertex, result.normal), this, &obb);
                }
            }
        }
    }
    // 2. Check edge-edge contacts
    for (const auto& edge : m_edges) {
        for (const auto& obbEdge : OBB::edgeIndices) {
            glm::vec3 point;
            glm::vec3 obbCorner1 = obb.currentCorners[obbEdge.first];
            glm::vec3 obbCorner2 = obb.currentCorners[obbEdge.second];
            if (edgeEdgeIntersection(points[edge.first], points[edge.second], obbCorner1, obbCorner2, point)) {
                contactResolver.addContactPoint(manifold, point, calculateEdgeEdgeNormal(points[edge.first], points[edge.second], obbCorner1, obbCorner2), 
                                calculateEdgeEdgePenetrationDepth(point, points[edge.first], points[edge.second], obbCorner1, obbCorner2), this, &obb);
            }
        }
    }
    // 3. Check face-face contacts
    for (const auto& face : m_faces) {
        glm::vec3 point;
        if (faceAABBIntersection(face, obb, point)) {
            contactResolver.addContactPoint(manifold, point, face.normal, getFacePenetrationDepth(point, face), this, &obb);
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
    min = max = glm::dot(points[0], axis);
    for (size_t i = 1; i < points.size(); ++i) {
        float projection = glm::dot(points[i], axis);
        min = std::min(min, projection);
        max = std::max(max, projection);
    }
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

bool ConvexHull::faceAABBIntersection(const Face& face, const OBB& obb, glm::vec3& intersectionPoint) const {
    // Get face vertices
    glm::vec3 v0 = points[face.vertices[0]];
    glm::vec3 v1 = points[face.vertices[1]];
    glm::vec3 v2 = points[face.vertices[2]];

    // Face plane equation: dot(n, X) + d = 0
    glm::vec3 n = face.normal;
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

float ConvexHull::getFacePenetrationDepth(const glm::vec3& point, const Face& face) const {
    // dot(n,X) + d = 0 -> for face dot(face.normal, face.vertices[0]) + d = 0
    float d = glm::dot(face.normal, points[face.vertices[0]]);
    float separation = glm::dot(face.normal, point) - d;
    return std::abs(std::min(0.0f, separation));
}

FeatureID ConvexHull::getFeatureID(const glm::vec3& pointCoordinates) const {
    return FeatureID::DEFAULT;
}