#include "BoxGeometry.hpp"
#include "rendering/Model.hpp"
#include "physics/PhysicsObject.hpp"

BoxGeometry::BoxGeometry() {
    initialCorners.resize(8);
    currentCorners.resize(8);
    initialCenter = glm::vec3(0.0f);
    currentCenter = glm::vec3(0.0f);
    min = glm::vec3(0.0f);
    max = glm::vec3(0.0f);
    halfExtents = glm::vec3(0.0f);

    oppositeFaceIndices = {
        {std::make_pair(0, 1), std::array<std::pair<int, int>, 2>{std::make_pair(4, 5), std::make_pair(2, 3)}},
        {std::make_pair(2, 3), std::array<std::pair<int, int>, 2>{std::make_pair(0, 1), std::make_pair(6, 7)}},
        {std::make_pair(2, 0), std::array<std::pair<int, int>, 2>{std::make_pair(3, 1), std::make_pair(6, 4)}},
        {std::make_pair(3, 1), std::array<std::pair<int, int>, 2>{std::make_pair(2, 0), std::make_pair(7, 5)}},
        {std::make_pair(2, 6), std::array<std::pair<int, int>, 2>{std::make_pair(4, 0), std::make_pair(3, 7)}},
        {std::make_pair(7, 3), std::array<std::pair<int, int>, 2>{std::make_pair(5, 1), std::make_pair(6, 2)}},
        {std::make_pair(1, 5), std::array<std::pair<int, int>, 2>{std::make_pair(3, 7), std::make_pair(0, 4)}},
        {std::make_pair(4, 0), std::array<std::pair<int, int>, 2>{std::make_pair(1, 5), std::make_pair(2, 6)}},
        {std::make_pair(6, 4), std::array<std::pair<int, int>, 2>{std::make_pair(7, 5), std::make_pair(2, 0)}},
        {std::make_pair(6, 7), std::array<std::pair<int, int>, 2>{std::make_pair(4, 5), std::make_pair(2, 3)}},
        {std::make_pair(7, 5), std::array<std::pair<int, int>, 2>{std::make_pair(6, 4), std::make_pair(3, 1)}},
        {std::make_pair(5, 4), std::array<std::pair<int, int>, 2>{std::make_pair(0, 1), std::make_pair(6, 7)}}
    };

}

void BoxGeometry::defineBoundingVolume(Model* objectModel) {
    // this function creates memory leaks
    if (objectModel != NULL) {
        float* max = objectModel->getMaxCoordinates();
        float* min = objectModel->getMinCoordinates();
        
        this->min = glm::vec3(min[0], min[1], min[2]);
        this->max = glm::vec3(max[0], max[1], max[2]);

        // Calculate the range for each axis
        float rangeX = (max[0] - min[0]);
        float rangeY = (max[1] - min[1]);
        float rangeZ = (max[2] - min[2]);


        // Calculate the center using the actual range
        glm::vec3 initialCenter = glm::vec3(
            (max[0] + min[0]) / 2.0f,
            (max[1] + min[1]) / 2.0f,
            (max[2] + min[2]) / 2.0f
        );

        // Calculate half-width extents using the range
        halfExtents = glm::vec3{ 
            rangeX / 2.0f,
            rangeY / 2.0f,
            rangeZ / 2.0f
        };

        this->currentCenter = initialCenter;
        this->initialCenter = initialCenter;

        initialCorners[0] = glm::vec3(-halfExtents.x, -halfExtents.y, -halfExtents.z);
        initialCorners[1] = glm::vec3( halfExtents.x, -halfExtents.y, -halfExtents.z);
        initialCorners[2] = glm::vec3(-halfExtents.x,  halfExtents.y, -halfExtents.z);
        initialCorners[3] = glm::vec3( halfExtents.x,  halfExtents.y, -halfExtents.z);
        initialCorners[4] = glm::vec3(-halfExtents.x, -halfExtents.y,  halfExtents.z);
        initialCorners[5] = glm::vec3( halfExtents.x, -halfExtents.y,  halfExtents.z);
        initialCorners[6] = glm::vec3(-halfExtents.x,  halfExtents.y,  halfExtents.z);
        initialCorners[7] = glm::vec3( halfExtents.x,  halfExtents.y,  halfExtents.z);

    } else {
        std::cout << "Warning: Object model is NULL. OBB not fully initialized." << std::endl;
    }

    currentCorners = initialCorners;

}

void BoxGeometry::update(PhysicsObject* obj) {
    currentCenter = initialCenter;
    currentCorners = initialCorners; // gotta reset so model matrix transformation don't over accumulate.
    for (int i = 0; i < this->currentCorners.size(); i++) {
        this->currentCorners[i] = glm::vec3(obj->modelMatrix * glm::vec4(this->currentCorners[i], 1.0f));
    }
    glm::vec3 worldMin = this->currentCorners[0];
    glm::vec3 worldMax = this->currentCorners[0];
    for  (const auto& currentCorners : this->currentCorners) {
        worldMin = glm::min(worldMin, currentCorners);
        worldMax = glm::max(worldMax, currentCorners);
    }
    this->currentCenter = glm::vec3(obj->modelMatrix * glm::vec4(this->currentCenter, 1.0f));

    min = glm::vec3(currentCenter.x - halfExtents.x, currentCenter.y - halfExtents.y, currentCenter.z - halfExtents.z);
    max = glm::vec3(currentCenter.x + halfExtents.x, currentCenter.y + halfExtents.y, currentCenter.z + halfExtents.z);
}

std::vector<glm::vec3> BoxGeometry::getEdges() const {
    std::vector<glm::vec3> edges;
    edges.reserve(12);

    // Bottom face
    edges.push_back(currentCorners[1] - currentCorners[0]); // Edge 0
    edges.push_back(currentCorners[3] - currentCorners[1]); // Edge 1
    edges.push_back(currentCorners[2] - currentCorners[3]); // Edge 2
    edges.push_back(currentCorners[0] - currentCorners[2]); // Edge 3

    // Top face
    edges.push_back(currentCorners[5] - currentCorners[4]); // Edge 4
    edges.push_back(currentCorners[7] - currentCorners[5]); // Edge 5
    edges.push_back(currentCorners[6] - currentCorners[7]); // Edge 6
    edges.push_back(currentCorners[4] - currentCorners[6]); // Edge 7

    // Vertical edges
    edges.push_back(currentCorners[4] - currentCorners[0]); // Edge 8
    edges.push_back(currentCorners[5] - currentCorners[1]); // Edge 9
    edges.push_back(currentCorners[6] - currentCorners[2]); // Edge 10
    edges.push_back(currentCorners[7] - currentCorners[3]); // Edge 11

    return edges;
}


void BoxGeometry::projectBoxOntoAxis(const glm::vec3& axis, float& max, float& min) const {
    min = max = glm::dot(axis, currentCorners[0]);
    for (const auto& corner : currentCorners) {
        float length = glm::dot(axis, corner);
        max = std::max(length, max);
        min = std::min(length, min);
    }
}

bool BoxGeometry::containsPoint(const glm::vec3& point) const {
    return (point.x >= min[0] && point.x <= max[0] &&
            point.y >= min[1] && point.y <= max[1] &&
            point.z >= min[2] && point.z <= max[2]);
}

bool BoxGeometry::testAxisSeparation(const glm::vec3& axis, const std::vector<glm::vec3>& points) const {

    // Project OBB
    float boxMin = std::numeric_limits<float>::max();
    float boxMax = -std::numeric_limits<float>::max();;

    for (int i = 0; i < 8; ++i) {
        float p = glm::dot(currentCorners[i], axis);
        boxMin = std::min(boxMin, p);
        boxMax = std::max(boxMax, p);
    }

    // Project points
    float pointsMin = std::numeric_limits<float>::max();
    float pointsMax = -std::numeric_limits<float>::max();

    for (const auto& point : points) {
        float p = glm::dot(point, axis);
        pointsMin = std::min(pointsMin, p);
        pointsMax = std::max(pointsMax, p);
    }

    // Check for overlap
    bool overlap = (boxMin <= pointsMax && pointsMin <= boxMax);

    return overlap;
}

std::vector<int> BoxGeometry::getFurthestVertices(const glm::vec3& point) const {
    float maxDistance = -std::numeric_limits<float>::max();
    std::vector<int> furthestCorners;

    // First pass: find the maximum distance
    for (int i = 0; i < currentCorners.size(); i++) {
        float distance = glm::distance2(currentCorners[i], point);  // Using distance squared for efficiency
        if (distance > maxDistance) {
            maxDistance = distance;
        }
    }

    // Second pass: collect all corners at the maximum distance
    for (int i = 0; i < currentCorners.size(); i++) {
        float distance = glm::distance2(currentCorners[i], point);
        if (std::abs(distance - maxDistance) < Config::EPSILON) {  // Use EPSILON for float comparison
            furthestCorners.push_back(i);
        }
    }

    return furthestCorners;
}

glm::vec3 BoxGeometry::getOppositeEdgeCenter(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& normal) const {

    int index1 = -1, index2 = -1;
    for (int i = 0; i < 8; ++i) {
        if (currentCorners[i] == vertexA) index1 = i;
        if (currentCorners[i] == vertexB) index2 = i;
        if (index1 != -1 && index2 != -1) break;
    }

    std::pair<int,int> currentEdge = {std::min(index1, index2), std::max(index1, index2)};    
    std::array<std::pair<int, int>, 2> oppositeEdgeSet;
    for (const auto& edgeSet : oppositeFaceIndices) {
        if (edgeSet.first == currentEdge) {
            oppositeEdgeSet = edgeSet.second;
            break;
        }
    }
    glm::vec3 pointC1 = currentCorners[oppositeEdgeSet[0].first];
    glm::vec3 pointC2 = currentCorners[oppositeEdgeSet[1].first];
    glm::vec3 pointA = currentCorners[index1];
    glm::vec3 pointB = currentCorners[index2];
    glm::vec3 normalFace1 = glm::normalize(glm::cross( (pointC1 - pointA), (pointB - pointA)));
    glm::vec3 normalFace2 = glm::normalize(glm::cross( (pointC2 - pointA), (pointB - pointA)));

    if (glm::dot(normalFace1, normal) < glm::dot(normalFace2, normal)) {
        return (currentCorners[oppositeEdgeSet[1].first] + currentCorners[oppositeEdgeSet[1].second]) * 0.5f;
    } else {
        return (currentCorners[oppositeEdgeSet[0].first] + currentCorners[oppositeEdgeSet[0].second]) * 0.5f;
    }
}

glm::vec3 BoxGeometry::calculateLocalCoordinates(const glm::vec3& P) const {
    // Calculate the box's local axes in world space
    glm::vec3 xAxis = glm::normalize(currentCorners[1] - currentCorners[0]);
    glm::vec3 yAxis = glm::normalize(currentCorners[2] - currentCorners[0]);
    glm::vec3 zAxis = glm::normalize(currentCorners[4] - currentCorners[0]);
    
    // Calculate the point relative to the box's minimum corner (corner 0)
    glm::vec3 relativePoint = P - currentCorners[0];
    
    // Project the relative point onto each axis and normalize
    float u = glm::dot(relativePoint, xAxis) / (2 * halfExtents.x);
    float v = glm::dot(relativePoint, yAxis) / (2 * halfExtents.y);
    float w = glm::dot(relativePoint, zAxis) / (2 * halfExtents.z);
    
    return glm::vec3(u, v, w);
}

const std::vector<std::pair<int, int>> BoxGeometry::edgeIndices = {
    {0, 1}, {1, 3}, {3, 2}, {2, 0},  
    {4, 5}, {5, 7}, {7, 6}, {6, 4}, 
    {0, 4}, {1, 5}, {2, 6}, {3, 7} 
};


