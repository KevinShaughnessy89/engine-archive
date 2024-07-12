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
    this->linearDamping = 0.5f;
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
            updateAABB();
            calculateCentroid();
            this->inertiaTensorLocal = getInertiaTensorLocal();
            this->inverseInertiaTensorLocal = getInverseInertiaTensorLocal(this->inertiaTensorLocal);
            this->inverseInertiaTensorWorld = getInverseInertiaTensorWorld(this->inertiaTensorLocal);
            setInitialPosition(position); // set to initial position
            updateModelMatrix();
        } else if (this->staticFlag == 1) {
            initializeAABBs();
            updateAABB();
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
  ]
        } else if (this->staticFlag == 1) {
            initializeAABBs();
            updateAABB();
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