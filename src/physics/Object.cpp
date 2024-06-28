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
    this->torqueAcc = glm::vec3(0.0f);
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
        this->centroid = objectModel->getCentroid();
        this->principleAxes = objectModel->getPrincipleAxes();
        if (this->staticFlag == 0) {
            this->inertiaTensorLocal = getInertiaTensorLocal();
            this->inverseInertiaTensorLocal = getInverseInertiaTensorLocal(this->inertiaTensorLocal);
            this->inverseInertiaTensorWorld = getInverseInertiaTensorWorld(this->inertiaTensorLocal);
        }
        //createTranslationMatrix(centroid);
        //createRotationMatrix(principleAxes);
        setInitialPosition(position); // set to initial position
        updateModelMatrix();
        setAABB();
    }
}

Object::Object(std::string UID, std::string modelFilePath) : Object() { // helpful for creating objects that are instantiated later
    this->UID = UID;
    if ( modelFilePath.compare("null") == 0) {
        objectModel = NULL;
    } else {
        objectModel = new Model(modelFilePath);
        this->centroid = objectModel->getCentroid();
        this->principleAxes = objectModel->getPrincipleAxes();
        if (this->staticFlag == 0) {
            this->inertiaTensorLocal = getInertiaTensorLocal();
            this->inverseInertiaTensorLocal = getInverseInertiaTensorLocal(this->inertiaTensorLocal);
            this->inverseInertiaTensorWorld = getInverseInertiaTensorWorld(this->inertiaTensorLocal);
        }
        //createTranslationMatrix(centroid);
        //createRotationMatrix(principleAxes);
        updateModelMatrix();
        setAABB();
    }
}

Object::Object(const Object& other)
    : UID(other.UID),
      inverseMass(other.inverseMass),
      position(other.position),
      velocity(other.velocity),
      centroid(other.centroid),
      principleAxes(other.principleAxes),
      inertiaTensorLocal(other.inertiaTensorLocal),
      inverseInertiaTensorLocal(other.inverseInertiaTensorLocal),
      inverseInertiaTensorWorld(other.inverseInertiaTensorWorld),
      angularDamping(other.angularDamping),
      angularAccleration(other.angularAccleration),
      angularVelocity(other.angularVelocity),
      angularPosition(other.angularPosition),
      translationMatrix(other.translationMatrix),
      rotationMatrix(other.rotationMatrix),
      acceleration(other.acceleration),
      forceAcc(other.forceAcc),
      torqueAcc(other.torqueAcc),
      staticFlag(other.staticFlag),
      linearDamping(other.linearDamping),
      modelMatrix(other.modelMatrix),
      objectModel(other.objectModel),
      aabb(other.aabb) {
    // if (other.objectModel) {
    //     this->objectModel = new Model(*other.objectModel); // Assuming Model has a proper copy constructor
    // } else {
    //     this->objectModel = nullptr;
    // }
}

void Object::setAABB() {
    // this function creates memory leaks
    if (objectModel != NULL) {
        float* max = objectModel->getMaxCoordinates();
        float* min = objectModel->getMinCoordinates();
        for (int i = 0; i < 3; i++) {
            this->aabb.max[i] = max[i];
            this->aabb.min[i] = min[i];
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
        center += position;
        aabb.center = center;
        for (int i = 0; i < 3; ++i) {
            aabb.r[i] = r[i];
        }
    }
}

void Object::updateIitw() {
    this->inverseInertiaTensorWorld = this->inverseInertiaTensorWorld * rotationMatrix;
}

glm::vec3 Object::localToWorld(glm::vec3 point) {
    glm::vec4 pt = glm::vec4(point, 1.0f);
    glm::vec3 result = modelMatrix * pt;
    return glm::vec3(result);
}

void Object::addForceAtBodyPoint(glm::vec3 point, glm::vec3 force) {
    glm::vec pt = localToWorld(point);
    addForceAtPoint(pt, force);
}

void Object::addForceAtPoint(glm::vec3 point, glm::vec3 force) {
    glm::vec3 pt = point;
    pt -= position;

    forceAcc += force;
    torqueAcc += glm::cross(force, pt);
}

std::unordered_set<std:: string> outputHistoryObj_;
void Object::integrate(float duration) {
    //printAABB();

    if (inverseMass == 0) return;

    glm::vec3 lastFrameAcceleration = acceleration;
    lastFrameAcceleration += forceAcc * inverseMass;

    updateIitw();
    angularAccleration = inverseInertiaTensorWorld * torqueAcc;

    velocity += lastFrameAcceleration * duration;
    angularVelocity += angularAccleration * duration;

    velocity *= pow(linearDamping, duration);
    angularVelocity *= pow(angularDamping, duration);
    
    glm::vec3 deltaPosition = velocity * duration;
    glm::vec3 deltaAngularPosition = angularVelocity * duration;

    translate(deltaPosition);
    rotate(deltaAngularPosition);
    updateModelMatrix();

    position += deltaPosition;
    angularPosition += deltaAngularPosition;
    
    aabb.center += deltaPosition;

    forceAcc = glm::vec3(0.0f);
    torqueAcc = glm::vec3(0.0f);
}

void Object::updateAABB(glm::vec3 delta) {
    aabb.center += delta;
}

void Object::Draw(ShaderProgram &shader) {
    if (objectModel == NULL) return;
    //printMemberVariables();
    updatePositionInShader();
    shader.setMat3("lightingNormal", calculateInverseTranspose());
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
    updateAABB(deltaPosition);
}

void Object::setPositionFL(float x, float y, float z) {
    glm::vec3 deltaPosition = glm::vec3(x,y,x) - this->position;
    this->position = glm::vec3(x,y,z);
    translationMatrix = glm::translate(translationMatrix, deltaPosition);
    updateAABB(deltaPosition);
}

void Object::setPositionXYZ(int axis, float value) {
    glm::vec3 deltaPosition = this->position;
    if (axis == 0) this->position.x = value;
    if (axis == 1) this->position.y = value;
    if (axis == 2) this->position.z = value;
    deltaPosition = position - deltaPosition;
    translationMatrix = glm::translate(translationMatrix, deltaPosition);
    updateAABB(deltaPosition);
}

void Object::createTranslationMatrix(const glm::vec3& centroid) {
    this->translationMatrix = glm::translate(this->translationMatrix, centroid);
}

void Object::translate(glm::vec3 translation) {
    glm::mat4 test = glm::translate(this->translationMatrix, translation);
    std::cout << "translation() result: " << glm::to_string(test) << std::endl;
    this->translationMatrix = glm::translate(this->translationMatrix, translation);
}

void Object::rotate(glm::vec3 rotationAngle) {
    glm::quat x = glm::angleAxis(rotationAngle.x, glm::normalize(principleAxes[0]));
    glm::quat y = glm::angleAxis(rotationAngle.y, glm::normalize(principleAxes[1]));
    glm::quat z = glm::angleAxis(rotationAngle.z, glm::normalize(principleAxes[2]));

    glm::quat combined = x * y * z;

    glm::mat3 newRotation = glm::toMat3(combined);

    this->rotationMatrix = this->rotationMatrix * newRotation;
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
    float height = aabb.max[0] - aabb.min[0];
    float width = aabb.max[1] - aabb.min[1];
    float depth = aabb.max[2] - aabb.min[2];

    float I_h = (1.0f/12.0f) * (1/inverseMass) * (width*width + depth*depth);
    float I_w = (1.0f/12.0f) * (1/inverseMass) * (depth*depth + height*height);
    float I_d = (1.0f/12.0f) * (1/inverseMass) * (width*width + height*height);

    glm::mat itl = glm::mat3(0.0f);
    itl[0][0] = I_h;
    itl[1][1] = I_w;
    itl[2][2] = I_d;

    std::cout << "in gitl for " << this->UID << " " << glm::to_string(itl) << std::endl;

    return itl;
}

glm::mat3 Object::getInverseInertiaTensorLocal(glm::mat3 inertiaTensor) {
    return glm::inverse(inertiaTensor);
}

glm::mat3 Object::getInverseInertiaTensorWorld(glm::mat3 inertiaTensor) {
    std::cout << "in getIITW for object " << this->UID << std::endl;
    std::cout << "Input inertiaTensor: " << glm::to_string(inertiaTensor) << std::endl;

    // Calculate determinant
    float det = glm::determinant(inertiaTensor);
    std::cout << "Determinant of inertiaTensor: " << det << std::endl;

    if (std::abs(det) < 1e-6) {
        std::cout << "Warning: inertiaTensor is close to singular!" << std::endl;
    }
    
    glm::mat3 I_world = inertiaTensor;  // R is identity, so this multiplication is unnecessary

    std::cout << "I_world: " << glm::to_string(I_world) << std::endl;

    glm::mat3 iitw;
    try {
        iitw = glm::inverse(I_world);
    } catch (...) {
        std::cout << "Error: Failed to compute inverse of I_world" << std::endl;
        return glm::mat3(0.0f);  // Return zero matrix instead of NaN
    }

    std::cout << "iitw: " << glm::to_string(iitw);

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
        std::cout << "torqueAcc: " << glm::to_string(torqueAcc) << std::endl;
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
