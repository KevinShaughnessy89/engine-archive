#include "OBB.h"
#include "/home/kevinshaughnessy89/engine/src/physics/DynamicObject.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Plane.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Triangle.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ContactResolver.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Model.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ConvexHull.h"

const std::vector<std::pair<int, int>> OBB::edgeIndices = {
    {0, 1}, {1, 3}, {3, 2}, {2, 0},  
    {4, 5}, {5, 7}, {7, 6}, {6, 4}, 
    {0, 4}, {1, 5}, {2, 6}, {3, 7} 
};

const std::vector<EdgeSet> OBB::oppositeFaceIndices = {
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

glm::vec3 OBB::calculateLocalCoordinates(const glm::vec3& P) const {
    // Calculate the box's local axes in world space
    glm::vec3 xAxis = glm::normalize(currentCorners[1] - currentCorners[0]);
    glm::vec3 yAxis = glm::normalize(currentCorners[2] - currentCorners[0]);
    glm::vec3 zAxis = glm::normalize(currentCorners[4] - currentCorners[0]);
    
    // Calculate the point relative to the box's minimum corner (corner 0)
    glm::vec3 relativePoint = P - currentCorners[0];
    
    // Project the relative point onto each axis and normalize
    float u = glm::dot(relativePoint, xAxis) / (2 * r[0]);
    float v = glm::dot(relativePoint, yAxis) / (2 * r[1]);
    float w = glm::dot(relativePoint, zAxis) / (2 * r[2]);
    
    return glm::vec3(u, v, w);
}

FeatureID OBB::getFeatureID(const glm::vec3& pointCoordinates) const {
    glm::vec3 localCoords = calculateLocalCoordinates(pointCoordinates);
    const float EPSILON = 1e-5f;
    /*This classifies each coordinate as:
        0 if it's close to 0 (minimum on that axis)
        1 if it's close to 1 (maximum on that axis)
        2 if it's in between
        If no coordinate is 1, it's a vertex.
        If exactly one coordinate is 1, it's on an edge.
        If two or more coordinates are 1, it's on a face.*/
    int x = (localCoords.x < EPSILON) ? 0 : (localCoords.x > 1 - EPSILON) ? 2 : 1;
    int y = (localCoords.y < EPSILON) ? 0 : (localCoords.y > 1 - EPSILON) ? 2 : 1;
    int z = (localCoords.z < EPSILON) ? 0 : (localCoords.z > 1 - EPSILON) ? 2 : 1;
    // create a binary representation of the coordinate to represent specific faces
    // none of the variables are == 1 so they can be represented by either 0 or 2
    if (x != 2 && y != 2 && z != 2) {
        return static_cast<FeatureID>(x * 4 + y * 2 + z); // 
    }
    if (x == 2 && y != 2 && z != 2) return static_cast<FeatureID>(static_cast<int>(FeatureID::AABB_EDGE_X_00) + y * 2 + z);
    if (x != 2 && y == 2 && z != 2) return static_cast<FeatureID>(static_cast<int>(FeatureID::AABB_EDGE_Y_00) + x * 2 + z);
    if (x != 2 && y != 2 && z == 2) return static_cast<FeatureID>(static_cast<int>(FeatureID::AABB_EDGE_Z_00) + x * 2 + y);
    if (x == 1) return FeatureID::AABB_FACE_X_POS;
    if (x == 0) return FeatureID::AABB_FACE_X_NEG;
    if (y == 1) return FeatureID::AABB_FACE_Y_POS;
    if (y == 0) return FeatureID::AABB_FACE_Y_NEG;
    if (z == 1) return FeatureID::AABB_FACE_Z_POS;
    return FeatureID::AABB_FACE_Z_NEG;
}

OBB::OBB() {
    for (int i = 0; i < 8; i++) {
        initialCorners.push_back(glm::vec3(0.0f, 0.0f, 0.0f));
        currentCorners.push_back(glm::vec3(0.0f, 0.0f, 0.0f));
    }
}

//     6----7
//    /|   /|
//   2----3 |
//   | 4--|-5
//   |/   |/
//   0----1
OBB::OBB(PhysicsObject& obj) : OBB() {
    std::cout << "Constructing OBB for object: " << obj.UID << std::endl;

    // this function creates memory leaks
    if (obj.objectModel != NULL) {
        std::cout << "Object model found. Calculating OBB..." << std::endl;
        float* max = obj.objectModel->getMaxCoordinates();
        float* min = obj.objectModel->getMinCoordinates();
        
        std::cout << "Max coordinates: (" << max[0] << ", " << max[1] << ", " << max[2] << ")" << std::endl;
        std::cout << "Min coordinates: (" << min[0] << ", " << min[1] << ", " << min[2] << ")" << std::endl;

        this->min = glm::vec3(min[0], min[1], min[2]);
        this->max = glm::vec3(max[0], max[1], max[2]);

        // Calculate the range for each axis
        float rangeX = (max[0] - min[0]);
        float rangeY = (max[1] - min[1]);
        float rangeZ = (max[2] - min[2]);

        std::cout << "Ranges: X=" << rangeX << ", Y=" << rangeY << ", Z=" << rangeZ << std::endl;

        // Calculate the center using the actual range
        glm::vec3 initialCenter = glm::vec3(
            (max[0] + min[0]) / 2.0f,
            (max[1] + min[1]) / 2.0f,
            (max[2] + min[2]) / 2.0f
        );

        std::cout << "Initial center: " << glm::to_string(initialCenter) << std::endl;

        // Calculate half-width extents using the range
        this->r[0] = rangeX / 2.0f;
        this->r[1] = rangeY / 2.0f;
        this->r[2] = rangeZ / 2.0f;

        std::cout << "Half-width extents: (" << r[0] << ", " << r[1] << ", " << r[2] << ")" << std::endl;

        this->currentCenter = initialCenter;
        this->initialCenter = initialCenter;

        std::cout << "Calculating initial corners..." << std::endl;
        initialCorners[0] = glm::vec3(-r[0], -r[1], -r[2]);
        initialCorners[1] = glm::vec3( r[0], -r[1], -r[2]);
        initialCorners[2] = glm::vec3(-r[0],  r[1], -r[2]);
        initialCorners[3] = glm::vec3( r[0],  r[1], -r[2]);
        initialCorners[4] = glm::vec3(-r[0], -r[1],  r[2]);
        initialCorners[5] = glm::vec3( r[0], -r[1],  r[2]);
        initialCorners[6] = glm::vec3(-r[0],  r[1],  r[2]);
        initialCorners[7] = glm::vec3( r[0],  r[1],  r[2]);

        for (int i = 0; i < 8; i++) {
            std::cout << "Corner " << i << ": " << glm::to_string(initialCorners[i]) << std::endl;
        }
    } else {
        std::cout << "Warning: Object model is NULL. OBB not fully initialized." << std::endl;
    }

    currentCorners = initialCorners;

    std::cout << "OBB construction completed." << std::endl;
}
glm::vec3 OBB::getOppositeEdgeCenter(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& normal) const {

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

glm::vec3 OBB::getVertexAtIndex(const int index) const {
    return currentCorners[index];
}

std::vector<int> OBB::getFurthestVertices(const glm::vec3& point) const {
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

void OBB::update(PhysicsObject* obj) {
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

    min = glm::vec3(currentCenter.x - r[0], currentCenter.y - r[1], currentCenter.z - r[2]);
    max = glm::vec3(currentCenter.x + r[0], currentCenter.y + r[1], currentCenter.z + r[2]);

    // std::cout << "updated min: " << glm::to_string(min) << " max: " << glm::to_string(max) << std::endl;
}

CollisionResult* OBB::collideWith(const Shape* other) const {
    return other->collideWithAABB(this);
}

CollisionResult* OBB::collideWithAABB(const OBB* obb) const {
    CollisionResult* result = new CollisionResult();
    if (std::abs(obb->currentCenter.x - this->currentCenter.x) > (obb->r[0] + this->r[0])) { 
        return result;
    }
    if (std::abs(obb->currentCenter.y - this->currentCenter.y) > (obb->r[1] + this->r[1])) {
        return result;
    }
    if (std::abs(obb->currentCenter.z - this->currentCenter.z) > (obb->r[2] + this->r[2])) {
        return result;
    }
    result->collided = true;
    return result;
}

CollisionResult* OBB::collideWithPlane(const Plane* plane) const {
    CollisionResult* result = new CollisionResult();
    float rProj = (std::abs(plane->normal.x) * this->r[0] + std::abs(plane->normal.y) * this->r[1]
                   + std::abs(plane->normal.z) * this->r[2]);
    float distance = glm::dot(plane->normal, this->currentCenter) - plane->offset;
    result->collided = std::abs(distance) <= rProj;

    return result;
}

CollisionResult* OBB::collideWithTriangle(const Triangle* triangle) const {
    CollisionResult* result = new CollisionResult();
    
    // std::cout << "Starting collision test with triangle" << std::endl;

    std::vector<glm::vec3> axes;

    // for (int i = 0; i < 8; i++) {
    //     std::cout << "Corner " << i << ": " << glm::to_string(currentCorners[i]) << std::endl;
    // }

    // OBB axes (normalized)
    std::array<glm::vec3, 3> obbAxes = {
        glm::normalize(currentCorners[1] - currentCorners[0]),
        glm::normalize(currentCorners[2] - currentCorners[0]),
        glm::normalize(currentCorners[4] - currentCorners[0])
    };

    // // Ensure axes are outward-pointing
    // for (auto& axis : obbAxes) {
    //     if (glm::dot(axis, currentCorners[0] - currentCenter) < 0) {
    //         axis = -axis;
    //         // std::cout << "flipped an axis" << std::endl;
    //     }
    // }

    axes.insert(axes.end(), obbAxes.begin(), obbAxes.end());
    
    // Triangle normal
    axes.push_back(triangle->normal);
    // std::cout << "Triangle normal: " << glm::to_string(-triangle->normal) << std::endl;

    // std::cout << "OBB Edges:" << std::endl;
    // for (int i = 0; i < 3; ++i) {
    //     std::cout << "Edge " << i << ": " << glm::to_string(obbAxes[i]) << std::endl;
    // }

    // Cross products of OBB edges and triangle edges
    std::array<glm::vec3, 3> triEdges = {
        triangle->vertices[1] - triangle->vertices[0],
        triangle->vertices[2] - triangle->vertices[1],
        triangle->vertices[0] - triangle->vertices[2]
    };

    // std::cout << "Triangle Edges:" << std::endl;
    // for (int i = 0; i < 3; ++i) {
    //     std::cout << "Edge " << i << ": " << glm::to_string(triEdges[i]) << std::endl;
    // }

    for (const auto& obbAxis : obbAxes) {
        for (const auto& triEdge : triEdges) {
            glm::vec3 crossProduct = glm::cross(obbAxis, triEdge);
            float length = glm::length(crossProduct);
            if (length > 1e-6f) {
                axes.push_back(crossProduct / length);
            }
        }
    }

    // for (int i = 0; i < axes.size(); i++) {
    //     std::cout << "axis " << i << ": " << glm::to_string(axes[i]) << std::endl;
    // }

    // Test all axes
    // std::cout << "Testing separation axes:" << std::endl;
    for (const auto& axis : axes) {
        // std::cout << "Testing axis: " << glm::to_string(axis) << std::endl;
        if (!testAxisSeparation(axis, triangle)) {
            // std::cout << "Separating axis found, no intersection" << std::endl;
            return result; // Separating axis found, no intersection
        }
    }

    // std::cout << "No separating axis found, objects intersect" << std::endl;
    result->collided = true;
    return result; // No separating axis found, objects intersect
}

bool OBB::testAxisSeparation(const glm::vec3& axis, const Triangle* triangle) const {
    // std::cout << "Testing axis separation with axis: " << glm::to_string(axis) << std::endl;

    // Project OBB
    float obbMin = std::numeric_limits<float>::max();
    float obbMax = -std::numeric_limits<float>::max();;

    for (int i = 0; i < 8; ++i) {
        float p = glm::dot(currentCorners[i], axis);
        obbMin = std::min(obbMin, p);
        obbMax = std::max(obbMax, p);
        // std::cout << "Corner " << i << " projection: " << p << std::endl;
    }

    // std::cout << "Final OBB projection range: [" << obbMin << ", " << obbMax << "]" << std::endl;

    // Project triangle
    float triMin = std::numeric_limits<float>::max();
    float triMax = -std::numeric_limits<float>::max();

    for (int i = 0; i < 3; ++i) {
        float p = glm::dot(triangle->vertices[i], axis);
        triMin = std::min(triMin, p);
        triMax = std::max(triMax, p);
        // std::cout << "Triangle vertex " << i << " projection: " << p << std::endl;
    }

    // std::cout << "Final triangle projection range: [" << triMin << ", " << triMax << "]" << std::endl;

    // Check for overlap
    bool overlap = (obbMin <= triMax && triMin <= obbMax);
    // std::cout << "Overlap: " << (overlap ? "Yes" : "No") << std::endl;

    return overlap;
}

CollisionResult* OBB::intersectRay(const Ray* ray) const {
    glm::vec3 intersectionPoint = glm::vec3(0.0f);
    float tmin = 0.0f; // set to -TRAVEL_MAX to get first hit on line
    float tmax = 100.0f; //TRAVEL_MAX;
    CollisionResult* result = new CollisionResult();

    for (int i = 0; i < 3; i++) {
        // Ray is parallel to slab
        if (std::abs(ray->direction[i]) < Config::EPSILON) {  // small value used to handle precision issues in floating-point comparisons.
        // No hit if origin not within slab
            if (ray->origin[i] < this->min[i] || ray->origin[i] > this->max[i]) return result;
        }
        float ood = 1.0f / ray->direction[i];
        float t1 = (this->min[i] - ray->origin[i]) * ood;
        float t2 = (this->max[i] - ray->origin[i]) * ood;
        // Make t1 be intersection with near plane, t2 with far plane
        if (t1 > t2) std::swap(t1,t2);

        if (t1 > tmin) tmin = t1;
        if (t2 < tmax) tmax = t2;
        // indicates that the ray's intersection interval with the slabs is empty or invalid.
        if (tmin > tmax) return result;
    }
    
    result->collided = true;
    result->intersectionPoint = ray->origin + ray->direction * tmin;
    return result;
}


void OBB::populateContactManifold(const Shape* other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    other->populateContactManifoldWithAABB(this, manifold, result, contactResolver);
}


void OBB::populateContactManifoldWithAABB(const OBB* obb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    return;
}

void OBB::populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {
    int maxContact = 4;
    
    // face-plane detection:

    // vertex-plane detection 
    for (const auto& vertex : this->currentCorners) {
        if (maxContact > 0) {
            // Calculate signed distance from vertex to plane
            float distance = glm::dot(plane->normal, vertex) - plane->offset;
            
            if (glm::epsilonEqual(distance, 0.0f, Config::EPSILON)) {
                // Vertex is very close to the plane
                contactResolver.addContactPoint(manifold, vertex, plane->normal, 0.0f, this, plane);
                maxContact--;
            } else if (distance < 0) {
                // Vertex is on the "wrong" side of the plane
                contactResolver.addContactPoint(manifold, vertex, plane->normal, -distance, this, plane);
                maxContact--;
            }
        }
    }
}

void OBB::printData() {
    std::cout << "OBB Data:\n";
    std::cout << "Center: (" << currentCenter.x << ", " << currentCenter.y << ", " << currentCenter.z << ")\n";
    std::cout << "Half-extents (r): (" << r[0] << ", " << r[1] << ", " << r[2] << ")\n";
    std::cout << "Min: (" << min[0] << ", " << min[1] << ", " << min[2] << ")\n";
    std::cout << "Max: (" << max[0] << ", " << max[1] << ", " << max[2] << ")\n";
    
    std::cout << "Corners:\n";
    for (int i = 0; i < 8; i++) {
        std::cout << "  Corner " << i << ": (" 
                  << currentCorners[i].x << ", " << currentCorners[i].y << ", " << currentCorners[i].z << ")\n";
    }
    
    std::cout << "Original Corners:\n";
    for (int i = 0; i < 8; i++) {
        std::cout << "  Original Corner " << i << ": (" 
                  << initialCorners[i].x << ", " << initialCorners[i].y << ", " << initialCorners[i].z << ")\n";
    }
    
    std::cout << "\n";
}



void OBB::projectAABBOntoAxis(const glm::vec3& axis, float& max, float& min) const {
    min = max = glm::dot(axis, currentCorners[0]);
    for (const auto& corner : currentCorners) {
        float length = glm::dot(axis, corner);
        max = std::max(length, max);
        min = std::min(length, min);
    }
}

bool OBB::containsPoint(const glm::vec3& point) const {
    return (point.x >= min[0] && point.x <= max[0] &&
            point.y >= min[1] && point.y <= max[1] &&
            point.z >= min[2] && point.z <= max[2]);
}

glm::vec3 OBB::calculateIntersectionNormal(const glm::vec3& worldPoint) const {
    if (currentCorners.size() != 8) {
        return glm::vec3(0.0f);
    }
    const float NORMAL_EPSILON = 0.0001f; // should be a little higher just in case compared to Config::EPSILON
    const int faces[6][4] = {
        {0, 1, 2, 3}, // Front
        {4, 5, 6, 7}, // Back
        {0, 1, 5, 4}, // Top
        {2, 3, 7, 6}, // Bottom
        {0, 3, 7, 4}, // Left
        {1, 2, 6, 5}  // Right
    };
    for (int i = 0; i < 6; ++i) {
        glm::vec3 p0 = currentCorners[faces[i][0]];
        glm::vec3 p1 = currentCorners[faces[i][1]];
        glm::vec3 p2 = currentCorners[faces[i][2]];

        glm::vec3 normal = glm::normalize(glm::cross(p1 - p0, p2 - p0));
        float distance = glm::dot(normal, worldPoint - p0);

        if (std::abs(distance) < NORMAL_EPSILON) {
            // This is the face that was hit
            return normal;
        }
    }
    // If we get here, something went wrong
    return glm::vec3(0.0f);
}

std::vector<glm::vec3> OBB::getEdges() const {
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

void OBB::render(const ShaderProgram* shader, AssetType assetType) {
    
}