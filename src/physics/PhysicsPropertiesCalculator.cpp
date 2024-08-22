#include "PhysicsPropertiesCalculator.h"
#include "/home/kevinshaughnessy89/engine/src/physics/DynamicObject.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ConvexHull.h"
#include "/home/kevinshaughnessy89/engine/src/collision/OBB.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Model.h"


template<typename BoundingVolumeType>
PhysicsProperties PhysicsPropertiesCalculator<BoundingVolumeType>::calculateBaseProperties(DynamicObject& obj) {
    throw std::runtime_error("Calculation not implemented for this bounding volume type");
}

PhysicsProperties PhysicsPropertiesCalculator<OBB>::calculateBaseProperties(DynamicObject& obj) {
    PhysicsProperties properties;
    properties.inertiaTensor = calculateInertiaTensorLocal(obj);
    properties.principleAxes = calculatePrincipleAxes(obj, properties.inertiaTensor);
    properties.centroid = calculateCentroid(obj);
    return properties;
}

glm::mat3 PhysicsPropertiesCalculator<OBB>::calculateInertiaTensorLocal(DynamicObject& obj) {
    OBB* obb = dynamic_cast<OBB*>(obj.narrowBoundingVolume);
    float height = obb->max[0] - obb->min[0];
    float width = obb->max[1] - obb->min[1];
    float depth = obb->max[2] - obb->min[2];

    float I_h = (1.0f/12.0f) * (1/obj.inverseMass) * (width*width + depth*depth);
    float I_w = (1.0f/12.0f) * (1/obj.inverseMass) * (depth*depth + height*height);
    float I_d = (1.0f/12.0f) * (1/obj.inverseMass) * (width*width + height*height);

    glm::mat itl = glm::mat3(0.0f);
    itl[0][0] = I_h;
    itl[1][1] = I_w;
    itl[2][2] = I_d;

    return itl;   
}


glm::mat3 PhysicsPropertiesCalculator<OBB>::calculatePrincipleAxes(DynamicObject& obj, glm::mat3 inertiaTensor) {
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

glm::vec3 PhysicsPropertiesCalculator<OBB>::calculateCentroid(DynamicObject& obj) {
    OBB* obb = dynamic_cast<OBB*>(obj.narrowBoundingVolume);
    glm::vec3 centroid = glm::vec3(0.0f);
    for (int i = 0; i < 3; i++) {
        centroid[i] = (obb->max[i] + obb->min[i]) * 0.5f;
    }
    std::cout << "calculated centroid: " << glm::to_string(centroid) << std::endl;
    return centroid;
}

PhysicsProperties PhysicsPropertiesCalculator<ConvexHull>::calculateBaseProperties(DynamicObject& obj) {
    PhysicsProperties properties;
    properties.inertiaTensor = calculateInertiaTensorLocal(obj);
    properties.principleAxes = calculatePrincipleAxes(obj, properties.inertiaTensor);
    properties.centroid = calculateCentroid(obj);
    return properties;
}

glm::mat3 PhysicsPropertiesCalculator<ConvexHull>::calculateInertiaTensorLocal(DynamicObject& obj) {
    ConvexHull* hull = dynamic_cast<ConvexHull*>(obj.narrowBoundingVolume);
    float* max = obj.objectModel->getMaxCoordinates();
    float* min = obj.objectModel->getMinCoordinates();
    float height = max[0] - min[0];
    float width = max[1] - min[1];
    float depth = max[2] - min[2];

    float I_h = (1.0f/12.0f) * (1/obj.inverseMass) * (width*width + depth*depth);
    float I_w = (1.0f/12.0f) * (1/obj.inverseMass) * (depth*depth + height*height);
    float I_d = (1.0f/12.0f) * (1/obj.inverseMass) * (width*width + height*height);

    glm::mat itl = glm::mat3(0.0f);
    itl[0][0] = I_h;
    itl[1][1] = I_w;
    itl[2][2] = I_d;

    return itl;   
}


glm::mat3 PhysicsPropertiesCalculator<ConvexHull>::calculatePrincipleAxes(DynamicObject& obj, glm::mat3 inertiaTensor) {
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

glm::vec3 PhysicsPropertiesCalculator<ConvexHull>::calculateCentroid(DynamicObject& obj) {
    ConvexHull* hull = dynamic_cast<ConvexHull*>(obj.narrowBoundingVolume);
    return hull->currentCenter;
}



// Explicit instantiation of the template for types you'll use
template class PhysicsPropertiesCalculator<OBB>;
template class PhysicsPropertiesCalculator<ConvexHull>;