#ifndef _OBJECT
#define _OBJECT

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Model.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"
#include "/home/kevinshaughnessy89/engine/src/collision/BoundingBox.h"
#include <numeric>

class Object {


    public:
        std::string UID;
        float inverseMass;
        glm::vec3 position;
        glm::vec3 velocity;
        glm::vec3 acceleration;
        glm::vec3 angularAcceleration;
        glm::quat orientation;
        glm::vec3 angularVelocity;
        glm::mat4 modelMatrix;
        glm::mat3x3 inverseInertiaTensor;
        glm::mat3x3 inverseInertiaTensorWorld;
        float linearDamping;
        float angularDamping;
        glm::vec3 forceAcc;
        glm::vec3 torqueAcc;
        
        Model* objectModel;
        AABB aabb;
        void setAABB();

        int staticFlag;

    public:
        void speak() { std::cout << "in object " << UID << std::endl; }
        void printAABB() {
            std::cout << "c, r1, r2, r3" << glm::to_string(aabb.center) << " " << aabb.r[0] << " " << aabb.r[1] << " " << aabb.r[2] << "\n";
        }
        Object(std::string UID, std::string modelFilePath, int staticFlag, float xInitial, float yInitial, float zInitial);
        float calculateMass();
        void setInverseMass(float inverseMass) {this->inverseMass = inverseMass;}
        glm::vec3 getPosition() { return position; }
        void integrate(float duration);
        void Draw(ShaderProgram &shader);
        void updatePositionInShader();
        void addForce(glm::vec3 force) {forceAcc += force;}
        glm::vec3 getForceAcc() { return forceAcc; }
        void calculateDerivedData();
        void setInverseInertiaTensor(glm::mat3x3 inertiaTensor);
        void addForceAtPoint(const glm::vec3 &force, const glm::vec4 &point);
        //void addForceAtBodyPoint(const glm::vec3 &force, const glm::vec4 &point);
        void linearMove(glm::vec3 target);
        void rotate(float degrees, glm::vec3 axis);
        int getModelLoc();
        void setPosition(glm::vec4 position) { this->position = position;}
        AABB getObjectAABB() { return aabb; }

        glm::vec3 getVelocity() { return velocity; }
        void setVelocity(glm::vec3 velocity) { this->velocity = glm::vec3(velocity); }
        float getInverseMass() { return inverseMass; }
};

#endif