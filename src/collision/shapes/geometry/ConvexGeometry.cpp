#include "ConvexGeometry.h"

ConvexGeometry::ConvexHull() {
    
}

void ConvexGeometry::defineBoundingVolume(Model* objectModel) {
        quickhull::QuickHull<float> qh;
        std::vector<quickhull::Vector3<float>> pointCloud;

    for (int i = 0; i < objectModel->meshes.size(); ++i) {
        const auto& mesh = objectModel->meshes[i];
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
}

bool ConvexGeometry::buildMeshComponents() {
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


bool ConvexGeometry::isCornerVertex(int vertexIndex) {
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

float ConvexGeometry::calculateSolidAngle(int vertexIndex, const Triangle* triangle) {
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


void ConvexGeometry::createAdjacencyList() {
    adjacencyList.resize(initialFaces.size(), std::vector<int>(3));
    for (int i = 0; i < initialFaces.size(); i++) {
        for (int j = 0; j < 3; j++) {
            int vertexIndex = initialFaces[i]->vertexIndices[j];
            adjacencyList[vertexIndex].push_back(i);
        }
    }
}

void ConvexGeometry::postProcessing() {
    float threshold = 0.1f;
    weldVerticesAndUpdateIndices(vertices, indices, threshold);
}

void ConvexGeometry::weldVerticesAndUpdateIndices(std::vector<glm::vec3>& vertices, std::vector<int>& indices, float threshold) {
    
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

void ConvexGeometry::update(PhysicsObject* obj) {
    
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

void ConvexGeometry::calculateCenter(Model* objectModel) {
    float* max = objectModel->getMaxCoordinates();
    float* min = objectModel->getMinCoordinates();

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


glm::vec3 ConvexGeometry::calculateEdgeEdgeNormal(const glm::vec3& edge1Start, const glm::vec3& edge1End,
                                  const glm::vec3& edge2Start, const glm::vec3& edge2End) const {
    glm::vec3 edge1Dir = glm::normalize(edge1End - edge1Start);
    glm::vec3 edge2Dir = glm::normalize(edge2End - edge2Start);
    return glm::normalize(glm::cross(edge1Dir, edge2Dir));
}
