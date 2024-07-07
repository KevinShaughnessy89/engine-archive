#include "Object.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Model.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"

Object::Object() {
    this->UID = "null";
    this->inverseMass = 1.0f;
    this->inertiaTensorLocal = glm::mat3(1.0f);
    this->inverseInertiaTensorLocal = glm::mat3(1.0f);
    this->inverseInertiaTensorWorld = glm::mat3(1.0f);
    this->position = glm::vec3(0.0f, 0.0f, 0.0f);
    this->angularPosition = glm::vec3(0.0f);
    this->velocity = glm::vec3(0.0f, 0.0f, 0.0f);
    this->angularVelocity = glm::vec3(0.0f);
    this->acceleration = glm::vec3(0.0f, 0.0f, 0.0f);
    this->angularAccleration = glm::vec3(0.0f);
    this->forceAcc = glm::vec3(0.0f, 0.0f, 0.0f);
    this->localTorqueAcc = glm::vec3(0.0f);
    this->worldTorqueAcc = glm::vec3(0.0f);
    this->staticFlag = 1;
    this->centroid = glm::vec3(0.0f, 0.0f, 0.0f);
    this->principleAxes = glm::mat3(1.0f);
    this->objectModel = NULL;
    this->linearDamping = 0.75f;
    this->angularDamping = 0.5f;
    this->translationMatrix = glm::mat4(1.0f);
    this->rotationMatrix = glm::mat4(1.0f);
    this->modelMatrix = glm::mat4(1.0f);
}

Object::Object(std::string UID, std::string modelFilePath, int staticFlag, glm::vec3 position, float initialAcceleration) :
    Object() {
    this->UID = UID;
    this->staticFlag = staticFlag;
    if (staticFlag == 1) {
        this->inverseMass = 0.0f;
    } else inverseMass = 1.0f;
    this->position = position;
    if ( modelFilePath.compare("null") == 0) {
        objectModel = NULL;
    } else {
        objectModel = new Model(modelFilePath);
        if (this->staticFlag == 0) {
            initializeAABBs();
            setWorkingAABB();
            calculateCentroid();
            this->inertiaTensorLocal = getInertiaTensorLocal();
            this->inverseInertiaTensorLocal = getInverseInertiaTensorLocal(this->inertiaTensorLocal);
            this->inverseInertiaTensorWorld = getInverseInertiaTensorWorld(this->inertiaTensorLocal);
            setInitialPosition(position); // set to initial position
            updateModelMatrix();
        } else if (this->staticFlag == 1) {
            initializeAABBs();
            setWorkingAABB();
            setInitialPosition(position); // set to initial position
            updateModelMatrix();
        }
    }
}

Object::Object(std::string UID, std::string modelFilePath) : Object() { // helpful for creating objects that are instantiated later
    this->UID = UID;
    if ( modelFilePath.compare("null") == 0) {
        objectModel = NULL;
    } else {
        objectModel = new Model(modelFilePath);
        if (this->staticFlag == 0) {
            initializeAABBs();
            setWorkingAABB();
            calculateCentroid();
            this->inertiaTensorLocal = getInertiaTensorLocal();
            this->inverseInertiaTensorLocal = getInverseInertiaTensorLocal(this->inertiaTensorLocal);
            this->inverseInertiaTensorWorld = getInverseInertiaTensorWorld(this->inertiaTensorLocal);
            setInitialPosition(position); // set to initial position
            updateModelMatrix();
        } else if (this->staticFlag == 1) {
            initializeAABBs();
            setWorkingAABB();
            setInitialPosition(position); // set to initial position
            updateModelMatrix();
        }
    }
}

// Object::Object(const Object& other)
//     : UID(other.UID),
//       inverseMass(other.inverseMass),
//       position(other.position),
//       velocity(other.velocity),
//       centroid(other.centroid),
//       principleAxes(other.principleAxes),
//       inertiaTensorLocal(other.inertiaTensorLocal),
//       inverseInertiaTensorLocal(other.inverseInertiaTensorLocal),
//       inverseInertiaTensorWorld(other.inverseInertiaTensorWorld),
//       angularDamping(other.angularDamping),
//       angularAccleration(other.angularAccleration),
//       angularVelocity(other.angularVelocity),
//       angularPosition(other.angularPosition),
//       translationMatrix(other.translationMatrix),
//       rotationMatrix(other.rotationMatrix),
//       acceleration(other.acceleration),
//       forceAcc(other.forceAcc),
//       localTorqueAcc(other.localTorqueAcc),
//       staticFlag(other.staticFlag),
//       linearDamping(other.linearDamping),
//       modelMatrix(other.modelMatrix),
//       objectModel(other.objectModel),
//       initialAABB(other.initialAABB),
//       workingAABB(other.workingAABB) {
//     // if (other.objectModel) {
//     //     this->objectModel = new Model(*other.objectModel); // Assuming Model has a proper copy constructor
//     // } else {
//     //     this->objectModel = nullptr;
//     // }
// }

void Object::speak() {
        std::cout << "----------------\n";
        std::cout << "UID: " << UID << "\n";
        std::cout << "Inverse Mass: " << inverseMass << "\n";
        std::cout << "Principle Axes:\n" << glm::to_string(principleAxes) << "\n";
        std::cout << "Inertia Tensor Local:\n" << glm::to_string(inertiaTensorLocal) << "\n";
        std::cout << "Inverse Inertia Tensor Local:\n" << glm::to_string(inverseInertiaTensorLocal) << "\n";
        std::cout << "Inverse Inertia Tensor World:\n" << glm::to_string(inverseInertiaTensorWorld) << "\n";
        std::cout << "Position: " << position.x << ", " << position.y << ", " << position.z << "\n";
        std::cout << "Angular Position: " << angularPosition.x << ", " << angularPosition.y << ", " << angularPosition.z << "\n";
        std::cout << "Velocity: " << velocity.x << ", " << velocity.y << ", " << velocity.z << "\n";
        std::cout << "Angular Velocity: " << angularVelocity.x << ", " << angularVelocity.y << ", " << angularVelocity.z << "\n";
        std::cout << "Acceleration: " << acceleration.x << ", " << acceleration.y << ", " << acceleration.z << "\n";
        std::cout << "Angular Acceleration: " << angularAccleration.x << ", " << angularAccleration.y << ", " << angularAccleration.z << "\n";
        std::cout << "Model Matrix:\n" << glm::to_string(modelMatrix) << "\n";
        std::cout << "Translation Matrix:\n" << glm::to_string(translationMatrix) << "\n";
        std::cout << "Rotation Matrix:\n" << glm::to_string(rotationMatrix) << "\n";
        std::cout << "Linear Damping: " << (linearDamping) << "\n";
        std::cout << "Angular Damping: " << (angularDamping) << "\n";
        std::cout << "Force Accumulator: " << forceAcc.x << ", " << forceAcc.y << ", " << forceAcc.z << "\n";
        std::cout << "Torque Accumulator: " << localTorqueAcc.x << ", " << localTorqueAcc.y << ", " << localTorqueAcc.z << "\n";
        std::cout << "Static Flag: " << staticFlag << "\n";
        std::cout << "----------------\n";
}



void Object::initializeAABBs() {
    // this function creates memory leaks
    if (objectModel != NULL) {
        float* max = objectModel->getMaxCoordinates();
        float* min = objectModel->getMinCoordinates();

        for (int i = 0; i < 3; i++) {
            this->initialAABB.max[i] = max[i];
            this->initialAABB.min[i] = min[i];
        }
        // Calculate the range for each axis
        float rangeX = (max[0] - min[0]);
        float rangeY = (max[1] - min[1]);
        float rangeZ = (max[2] - min[2]);

        // Calculate the center using the actual range
        glm::vec3 center = glm::vec3(
            (max[0] + min[0]) / 2.0f,
            (max[1] + min[1]) / 2.0f,
            (max[2] + min[2]) / 2.0f
        );
        
        // Calculate half-width extents using the range
        float r[] = { rangeX / 2.0f, rangeY / 2.0f, rangeZ / 2.0f };

        initialAABB.center = center;

        for (int i = 0; i < 3; ++i) {
            initialAABB.r[i] = r[i];    
        }
    }
    initialAABB.generateCornerVectors();
    setWorkingAABB();
}

void Object::setWorkingAABB() {
    workingAABB = initialAABB; // reset each time, then apply model matrix. Avoids need for delta matrix
    for (int i = 0; i < workingAABB.corners.size(); i++) {
        workingAABB.corners[i] = glm::vec3(modelMatrix * glm::vec4(workingAABB.corners[i], 1.0f));
    }
    // Find new min and max
    glm::vec3 worldMin = workingAABB.corners[0];
    glm::vec3 worldMax = workingAABB.corners[0];
    for (const auto& corners : workingAABB.corners) {
        worldMin = glm::min(worldMin, corners);
        worldMax = glm::max(worldMax, corners);
    }
    for (int i = 0; i < 3; i++) {
        workingAABB.min[i] = worldMin[i];
        workingAABB.max[i] = worldMax[i];
        //std::cout << "new aabb min[i], max[i]: " << workingAABB.min[i] << " " << workingAABB.max[i] << std::endl;
    }
    workingAABB.center = glm::vec3(modelMatrix * glm::vec4(workingAABB.center, 1.0f));
}

glm::vec3 Object::calculateOBBNormal(const glm::vec3& intersectionPoint) {
    if (workingAABB.corners.size() != 8) {
        // Error handling: we need exactly 8 corners for a box
        return glm::vec3(0.0f);
    }

    const float NORMAL_EPSILON = 0.0001f; // should be a little higher just in cass than Config::EPSILON

    // Define the faces using corner indices
    const int faces[6][4] = {
        {0, 1, 2, 3}, // Front
        {4, 5, 6, 7}, // Back
        {0, 1, 5, 4}, // Top
        {2, 3, 7, 6}, // Bottom
        {0, 3, 7, 4}, // Left
        {1, 2, 6, 5}  // Right
    };

    for (int i = 0; i < 6; ++i) {
        glm::vec3 p0 = workingAABB.corners[faces[i][0]];
        glm::vec3 p1 = workingAABB.corners[faces[i][1]];
        glm::vec3 p2 = workingAABB.corners[faces[i][2]];

        glm::vec3 normal = glm::normalize(glm::cross(p1 - p0, p2 - p0));
        float distance = glm::dot(normal, intersectionPoint - p0);

        if (std::abs(distance) < NORMAL_EPSILON) {
            // This is the face that was hit
            return normal;
        }
    }

    // If we get here, something went wrong
    return glm::vec3(0.0f);
}

void Object::updateIitw() {
    this->inverseInertiaTensorWorld = rotationMatrix * this->inverseInertiaTensorLocal * glm::transpose(rotationMatrix);
}

glm::vec3 Object::localToWorldPoint(glm::vec3 localPoint) {
    return glm::vec3(modelMatrix * glm::vec4(localPoint, 1.0f));
}

glm::vec3 Object::localToWorldVector(glm::vec3 localVector) {
    return rotationMatrix * localVector;
}

glm::vec3 Object::worldToLocalPoint(glm::vec3 worldPoint) {
    return glm::vec3(glm::inverse(modelMatrix) * glm::vec4(worldPoint, 1.0f));
}

glm::vec3 Object::worldToLocalVector(glm::vec3 worldVector) {
    return glm::transpose(rotationMatrix) * worldVector;
}

void Object::addForceAtPoint(glm::vec3 worldPoint, glm::vec3 worldForce) {
    //forceAcc += force;
    glm::vec3 point = worldPoint - position;
    glm::vec3 worldTorque = glm::cross(point, worldForce);
    localTorqueAcc += worldToLocalVector(worldTorque);
}

std::unordered_set<std:: string> outputHistoryObj_;
    void Object::integrate(float duration) {

        if (inverseMass == 0) return;

        glm::vec3 lastFrameAcceleration = acceleration;
        lastFrameAcceleration += forceAcc * inverseMass;

        glm::vec3 lastFrameAngularAcceleration = this->angularAccleration;
        lastFrameAngularAcceleration += inverseInertiaTensorLocal * localTorqueAcc;

        velocity += lastFrameAcceleration * duration;
        angularVelocity += lastFrameAngularAcceleration * duration;

        velocity *= pow(linearDamping, duration);
        angularVelocity *= pow(angularDamping, duration);
        
        glm::vec3 deltaPosition = velocity * duration;
        glm::vec3 deltaAngularPosition = angularVelocity * duration;

        translate(deltaPosition);
        rotate(deltaAngularPosition);
        updateModelMatrix();

        position += deltaPosition;
        angularPosition += deltaAngularPosition;
        if (localTorqueAcc.x != 0.0f && localTorqueAcc.y != 0.0f && localTorqueAcc.z != 0.0f) {
            std::cout << "applied " << glm::to_string(localTorqueAcc) << " of torque for angular acceleration: " << glm::to_string(lastFrameAngularAcceleration) << "and deltaAngular position: " << glm::to_string(deltaAngularPosition) << std::endl;
        }
        setWorkingAABB();

        forceAcc = glm::vec3(0.0f);
        worldTorqueAcc = glm::vec3(0.0f);
        localTorqueAcc = glm::vec3(0.0f);
    }

void Object::Draw(ShaderProgram &shader) {
    if (objectModel == NULL) return;
    updatePositionInShader();
    shader.setMat3("inverseTranspose", calculateInverseTranspose());
    drawAxes();
    objectModel->Draw(shader);
}

int Object::getModelLoc() {
    GLint prog = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &prog);
    return glGetUniformLocation(prog, "model");
}

void Object::updatePositionInShader() {
    glUniformMatrix4fv(getModelLoc(), 1, GL_FALSE, glm::value_ptr(this->modelMatrix));
}

void Object::setInitialPosition(glm::vec3 position) {
    translationMatrix = glm::translate(translationMatrix, position);
}

void Object::setPosition(glm::vec3 position) {
    glm::vec3 deltaPosition = position - this->position;
    this->position = position;
    translationMatrix = glm::translate(translationMatrix,deltaPosition);
}

void Object::translate(glm::vec3 translation) {
    this->translationMatrix = glm::translate(this->translationMatrix, translation);
    centroid = glm::vec3(this->translationMatrix * glm::vec4(centroid, 1.0f));
}

void Object::rotate(glm::vec3 rotationAngle) {
    if (glm::length(rotationAngle) < Config::EPSILON) {
        return;
    }
    glm::mat3 deltaRotation = glm::mat3(glm::rotate(glm::mat4(1.0f), glm::length(rotationAngle), glm::normalize(rotationAngle)));
    this->rotationMatrix = this->rotationMatrix * deltaRotation;
    // float angle = glm::length(rotationAngle);
    // glm::vec3 rotationAxis = glm::normalize(rotationAngle);
    // glm::quat rotationQuat = glm::angleAxis(angle, rotationAxis);
    // glm::mat3 deltaRotationMatrix = glm::mat3_cast(rotationQuat);
    // this->rotationMatrix = this->rotationMatrix * deltaRotationMatrix;
    rotationMatrix[0] = glm::normalize(glm::vec3(rotationMatrix[0]));
    rotationMatrix[1] = glm::normalize(glm::vec3(rotationMatrix[1]));
    this->rotationMatrix[2] = glm::cross(this->rotationMatrix[0], this->rotationMatrix[1]);
    this->rotationMatrix[1] = glm::cross(glm::vec3(rotationMatrix[2]), glm::vec3(rotationMatrix[0]));
    updateIitw();
}

void Object::updateModelMatrix() {
    modelMatrix[0][0] = rotationMatrix[0][0]; 
    modelMatrix[0][1] = rotationMatrix[0][1];
    modelMatrix[0][2] = rotationMatrix[0][2];
    modelMatrix[1][0] = rotationMatrix[1][0];
    modelMatrix[1][1] = rotationMatrix[1][1];
    modelMatrix[1][2] = rotationMatrix[1][2];
    modelMatrix[2][0] = rotationMatrix[2][0];
    modelMatrix[2][1] = rotationMatrix[2][1];
    modelMatrix[2][2] = rotationMatrix[2][2];

    modelMatrix[3][0] = translationMatrix[3][0];  
    modelMatrix[3][1] = translationMatrix[3][1];
    modelMatrix[3][2] = translationMatrix[3][2];
    modelMatrix[3][3] = 1.0f;  

    modelMatrix[0][3] = 0.0f;
    modelMatrix[1][3] = 0.0f; 
    modelMatrix[2][3] = 0.0f;

}

void Object::createRotationMatrix(const glm::mat3& principleAxes) {
    // Convert mat3 to mat4, adding the fourth row and column for homogeneous coordinates
    this->rotationMatrix = glm::mat4(
        principleAxes[0][0], principleAxes[0][1], principleAxes[0][2], 0.0f,
        principleAxes[1][0], principleAxes[1][1], principleAxes[1][2], 0.0f,
        principleAxes[2][0], principleAxes[2][1], principleAxes[2][2], 0.0f,
        0.0f,               0.0f,               0.0f,               1.0f
    );
}

glm::mat3 Object::getInertiaTensorLocal() {
    float height = workingAABB.max[0] - workingAABB.min[0];
    float width = workingAABB.max[1] - workingAABB.min[1];
    float depth = workingAABB.max[2] - workingAABB.min[2];

    float I_h = (1.0f/12.0f) * (1/inverseMass) * (width*width + depth*depth);
    float I_w = (1.0f/12.0f) * (1/inverseMass) * (depth*depth + height*height);
    float I_d = (1.0f/12.0f) * (1/inverseMass) * (width*width + height*height);

    glm::mat itl = glm::mat3(0.0f);
    itl[0][0] = I_h;
    itl[1][1] = I_w;
    itl[2][2] = I_d;

    //std::cout << "in gitl for " << this->UID << " " << glm::to_string(itl) << std::endl;
    Eigen::Matrix3f inertiaMatrix = Eigen::Matrix3f::Zero();
    inertiaMatrix(0, 0) = I_h;
    inertiaMatrix(1, 1) = I_w;
    inertiaMatrix(2, 2) = I_d;

    // Perform eigendecomposition
    Eigen::SelfAdjointEigenSolver<Eigen::Matrix3f> eigensolver(inertiaMatrix);

    // Get the eigenvectors (principal axes)
    Eigen::Matrix3f eigenPrincipleAxes = eigensolver.eigenvectors();
    
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            // Note: Eigen is column-major by default, same as GLM
            this->principleAxes[j][i] = static_cast<float>(eigenPrincipleAxes(i, j));
        }
    }
    return itl;
}

glm::mat3 Object::getInverseInertiaTensorLocal(glm::mat3 inertiaTensor) {
    return glm::inverse(inertiaTensor);
}

glm::mat3 Object::getInverseInertiaTensorWorld(glm::mat3 inertiaTensor) {
    float det = glm::determinant(inertiaTensor);

    if (std::abs(det) < 1e-6) {
        std::cout << "Warning: inertiaTensor is close to singular!" << std::endl;
    }
    
    glm::mat3 iitw = glm::inverse(inertiaTensor);

    iitw = this->rotationMatrix * iitw * glm::transpose(this->rotationMatrix);
    
    return iitw;
}

glm::mat3 Object::calculateInverseTranspose() {
    glm::mat3 mat3Model = glm::mat3(modelMatrix);

    float determinant = glm::determinant(mat3Model);

    if (std::abs(determinant) < 1e-6) {
        std::cerr << "Error: Determinant is zero, matrix is not invertible! (calculateInverseTranspose() on object " <<
        this->UID << ".)" << std::endl;
        return glm::mat3(1.0f);
    }

    glm::mat3 inverseMat = glm::inverse(mat3Model);

    return glm::transpose(inverseMat);

}

void Object::setPositionXYZ(int axis, float value) {
    glm::vec3 deltaPosition = this->position;
    if (axis == 0) this->position.x = value;
    if (axis == 1) this->position.y = value;
    if (axis == 2) this->position.z = value;
    deltaPosition = position - deltaPosition;
    translationMatrix = glm::translate(translationMatrix, deltaPosition);
}

void Object::printMemberVariables() const {
    if (staticFlag == 0) {
        std::cout << "UID: " << UID << std::endl;
        std::cout << "inverseMass: " << inverseMass << std::endl;
        std::cout << "inertiaTensorLocal: " << glm::to_string(inertiaTensorLocal) << std::endl;
        std::cout << "inverseInertiaTensorLocal: " << glm::to_string(inverseInertiaTensorLocal) << std::endl;
        std::cout << "inverseInertiaTensorWorld: " << glm::to_string(inverseInertiaTensorWorld) << std::endl;
        std::cout << "position: " << glm::to_string(position) << std::endl;
        std::cout << "angularPosition: " << glm::to_string(angularPosition) << std::endl;
        std::cout << "velocity: " << glm::to_string(velocity) << std::endl;
        std::cout << "angularVelocity: " << glm::to_string(angularVelocity) << std::endl;
        std::cout << "acceleration: " << glm::to_string(acceleration) << std::endl;
        std::cout << "angularAccleration: " << glm::to_string(angularAccleration) << std::endl;
        std::cout << "forceAcc: " << glm::to_string(forceAcc) << std::endl;
        std::cout << "torqueAcc: " << glm::to_string(localTorqueAcc) << std::endl;
        std::cout << "staticFlag: " << staticFlag << std::endl;
        std::cout << "centroid: " << glm::to_string(centroid) << std::endl;
        std::cout << "principleAxes: " << glm::to_string(principleAxes) << std::endl;
        if (objectModel != nullptr) {
            std::cout << "objectModel: exists" << std::endl;
        } else {
            std::cout << "objectModel: nullptr" << std::endl;
        }
        std::cout << "linearDamping: " << linearDamping << std::endl;
        std::cout << "angularDamping: " << angularDamping << std::endl;
        std::cout << "translationMatrix: " << glm::to_string(translationMatrix) << std::endl;
        std::cout << "rotationMatrix: " << glm::to_string(rotationMatrix) << std::endl;
        std::cout << "modelMatrix: " << glm::to_string(modelMatrix) << std::endl;
    }
}

 void Object::drawAxes() {

    std::vector<glm::vec3> principleAxesVector;
    for (int i = 0; i < 3; i++) {
        principleAxesVector.push_back(-principleAxes[i]);
        principleAxesVector.push_back(principleAxes[i]);
    }
    GLuint VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(glm::vec3) * principleAxesVector.size(), principleAxesVector.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);

    // glEnableVertexAttribArray(1);
    // glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(glm::vec3), (void*)(3 * sizeof(float)));

    // glEnableVertexAttribArray(2);
    // glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(5 * sizeof(float)));
    // //printCrosshairDebugInfo(modelMatrix, perspectiveMatrix, VAO, VBO, crosshairVertices);

    glDrawArrays(GL_LINES, 0, principleAxesVector.size());

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
}

void Object::calculateCentroid() {
    for (int i = 0; i < 3; i++) {
        this->centroid[i] = (initialAABB.max[i] + initialAABB.min[i]) * 0.5f;
    }
}
