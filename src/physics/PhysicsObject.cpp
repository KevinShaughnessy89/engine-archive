// #include "PhysicsObject.hpp"

// #include "collision/shapes/CollisionShape.hpp"
// #include "core/PrecompiledHeader.hpp"
// #include "rendering/Model.hpp"

// PhysicsObject::PhysicsObject() {
//     initPhysicsObject();
// }

// void PhysicsObject::initPhysicsObject() {
//     UID = "null";
//     position = glm::vec3(0.0f, 0.0f, 0.0f);
//     angularPosition = glm::vec3(0.0f, 0.0f, 0.0f);
//     translationMatrix = glm::mat4(1.0f);
//     rotationMatrix = glm::mat3(1.0f);
//     principleAxes = glm::mat3(1.0f);
//     centroid = glm::vec3(0.0f, 0.0f, 0.0f);
//     restitution = 1.0f;
//     friction = 1.0f;
//     isAwake = true;
//     forceApplied = false;
//     sleepTimer = 0.0f;
// }

// GeometricData PhysicsObject::calculateGeometricData() {
//     return model->calculateGeometricData();
// }

// std::vector<UniformData>& PhysicsObject::updateModelUniforms() {
//     latestUniforms.clear();

//     latestUniforms.insert(latestUniforms.end(), {{"model", this->model->modelMatrix}});

//     return latestUniforms;
// }

// PhysicsObject::PhysicsObject(std::string UID, glm::vec3 position, Model* model,
//                              CollisionType boundingVolume)
//     : CollisionObject(boundingVolume) {
//     // Set default fields first
//     initPhysicsObject();
//     // Then overwrite with constructor values
//     this->model = model;
//     this->UID = UID;
//     if (model != nullptr) {
//         GeometricData geoData = model->calculateGeometricData();
//         glm::vec3 center = (geoData.min + geoData.max) * 0.5f;
//         this->position = center;
//         setInitialPosition(position);  // set to initial position
//         initCollisionObject(geoData);
//         updateModelMatrix();
//     }
// }

// void PhysicsObject::translate(glm::vec3 translation) {
//     this->previousPosition = position;
//     this->position += translation;
//     centroid += translation;
//     this->translationMatrix = glm::translate(glm::mat4(1.0f), position);
// }

// void PhysicsObject::rotate(glm::vec3 rotationAngle) {
//     if (glm::length(rotationAngle) < Config::EPSILON) {
//         return;
//     }
//     glm::mat3 deltaRotation = glm::mat3(
//         glm::rotate(glm::mat4(1.0f), glm::length(rotationAngle), glm::normalize(rotationAngle)));
//     this->rotationMatrix = this->rotationMatrix * deltaRotation;
//     rotationMatrix[0] = glm::normalize(glm::vec3(rotationMatrix[0]));
//     rotationMatrix[1] = glm::normalize(glm::vec3(rotationMatrix[1]));
//     this->rotationMatrix[2] = glm::cross(this->rotationMatrix[0], this->rotationMatrix[1]);
//     this->rotationMatrix[1] =
//         glm::cross(glm::vec3(rotationMatrix[2]), glm::vec3(rotationMatrix[0]));
//     this->angularPosition += rotationAngle;
// }

// void PhysicsObject::setInitialPosition(glm::vec3 position) {
//     translationMatrix = glm::translate(translationMatrix, position);
// }

// void PhysicsObject::setPositionXYZ(int axis, float value) {
//     glm::vec3 deltaPosition = this->position;
//     if (axis == 0) this->position.x = value;
//     if (axis == 1) this->position.y = value;
//     if (axis == 2) this->position.z = value;
//     deltaPosition = position - deltaPosition;
//     translationMatrix = glm::translate(translationMatrix, deltaPosition);
// }

// void PhysicsObject::updateModelMatrix() {
//     if (model != nullptr) {
//         model->modelMatrix[0][0] = rotationMatrix[0][0];
//         model->modelMatrix[0][1] = rotationMatrix[0][1];
//         model->modelMatrix[0][2] = rotationMatrix[0][2];
//         model->modelMatrix[1][0] = rotationMatrix[1][0];
//         model->modelMatrix[1][1] = rotationMatrix[1][1];
//         model->modelMatrix[1][2] = rotationMatrix[1][2];
//         model->modelMatrix[2][0] = rotationMatrix[2][0];
//         model->modelMatrix[2][1] = rotationMatrix[2][1];
//         model->modelMatrix[2][2] = rotationMatrix[2][2];

//         model->modelMatrix[3][0] = translationMatrix[3][0];
//         model->modelMatrix[3][1] = translationMatrix[3][1];
//         model->modelMatrix[3][2] = translationMatrix[3][2];
//         model->modelMatrix[3][3] = 1.0f;

//         model->modelMatrix[0][3] = 0.0f;
//         model->modelMatrix[1][3] = 0.0f;
//         model->modelMatrix[2][3] = 0.0f;
//     }
// }

// void PhysicsObject::createRotationMatrix(const glm::mat3& principleAxes) {
//     // Convert mat3 to mat4, adding the fourth row and column for homogeneous coordinates
//     this->rotationMatrix = glm::mat4(
//         principleAxes[0][0], principleAxes[0][1], principleAxes[0][2], 0.0f, principleAxes[1][0],
//         principleAxes[1][1], principleAxes[1][2], 0.0f, principleAxes[2][0], principleAxes[2][1],
//         principleAxes[2][2], 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
// }
