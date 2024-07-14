#include "PhysicsPropertiesCalculator.h"
#include "/home/kevinshaughnessy89/engine/src/physics/DynamicObject.h"
#include "/home/kevinshaughnessy89/engine/src/collision/AABB.h"


template<typename BoundingVolumeType>
PhysicsProperties PhysicsPropertiesCalculator<BoundingVolumeType>::calculateBaseProperties(DynamicObject& obj) {
    throw std::runtime_error("Calculation not implemented for this bounding volume type");
}

template<typename BoundingVolumeType>
glm::vec3 PhysicsPropertiesCalculator<BoundingVolumeType>::calculateIntersectionNormal(DynamicObject& obj, glm::vec3 worldPoint) {
    throw std::runtime_error("Calculation not implemented for this bounding volume type");
}

PhysicsProperties PhysicsPropertiesCalculator<AABB>::calculateBaseProperties(DynamicObject& obj) {
    PhysicsProperties properties;
    properties.inertiaTensor = calculateInertiaTensorLocal(obj);
    properties.principleAxes = calculatePrincipleAxes(obj, properties.inertiaTensor);
    properties.centroid = calculateCentroid(obj);
    return properties;
}

glm::mat3 PhysicsPropertiesCalculator<AABB>::calculateInertiaTensorLocal(DynamicObject& obj) {
    AABB* aabb = dynamic_cast<AABB*>(obj.boundingVolume);
    float height = aabb->max[0] - aabb->min[0];
    float width = aabb->max[1] - aabb->min[1];
    float depth = aabb->max[2] - aabb->min[2];

    float I_h = (1.0f/12.0f) * (1/obj.inverseMass) * (width*width + depth*depth);
    float I_w = (1.0f/12.0f) * (1/obj.inverseMass) * (depth*depth + height*height);
    float I_d = (1.0f/12.0f) * (1/obj.inverseMass) * (width*width + height*height);

    glm::mat itl = glm::mat3(0.0f);
    itl[0][0] = I_h;
    itl[1][1] = I_w;
    itl[2][2] = I_d;

    return itl;   
}


glm::mat3 PhysicsPropertiesCalculator<AABB>::calculatePrincipleAxes(DynamicObject& obj, glm::mat3 inertiaTensor) {
    glm::mat3 principleAxes = glm::mat3(1.0f);

    Eigen::Matrix3f inertiaMatrix = Eigen::Matrix3f::Zero();
    inertiaMatrix(0, 0) = inertiaTensor[0][0];
    inertiaMatrix(1, 1) = inertiaTensor[1][1];
    inertiaMatrix(2, 2) = inertiaTensor[2][2];

    // Perform eigendecomposition
    Eigen::SelfAdjointEigenSolver<Eigen::Matrix3f> eigensolver(inertiaMatrix);

    // Get the eigenvectors (principal axes)
    Eigen::Matrix3f eigenPrincipleAxes = eigensolver.eigenvectors();

    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            // Note: Eigen is column-major by default, same as GLM
            principleAxes[j][i] = static_cast<float>(eigenPrincipleAxes(i, j));
        }
    }
    return principleAxes;
}

glm::vec3 PhysicsPropertiesCalculator<AABB>::calculateCentroid(DynamicObject& obj) {
    AABB* aabb = dynamic_cast<AABB*>(obj.boundingVolume);
    glm::vec3 centroid = glm::vec3(0.0f);
    for (int i = 0; i < 3; i++) {
        centroid[i] = (aabb->max[i] + aabb->min[i]) * 0.5f;
    }
    std::cout << "calculated centroid: " << glm::to_string(centroid) << std::endl;
    return centroid;
}

glm::vec3 PhysicsPropertiesCalculator<AABB>::calculateIntersectionNormal(DynamicObject& obj, glm::vec3 worldPoint) {
    AABB* aabb = dynamic_cast<AABB*>(obj.boundingVolume);
    if (aabb->currentCorners.size() != 8) {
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
        glm::vec3 p0 = aabb->currentCorners[faces[i][0]];
        glm::vec3 p1 = aabb->currentCorners[faces[i][1]];
        glm::vec3 p2 = aabb->currentCorners[faces[i][2]];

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

// Explicit instantiation of the template for types you'll use
template class PhysicsPropertiesCalculator<AABB>;