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
        float mass;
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
        Object(std::string UID, std::string modelFilePath, int staticFlag, float xInitial, float yInitial, float zInitial);
        float calculateMass();
        void setMass(float mass) {this->mass = mass; this->inverseMass = 1 / mass;}
        float getMass() { return mass; }
        void setInverseMass(float inverseMass) {this->inverseMass = inverseMass;}
        glm::vec3 getPosition() { return position; }
        void integrate(float duration);
        void Draw(ShaderProgram &shader);
        void clearForceAccumulators();
        void updatePositionInShader();
        void addForce(glm::vec3 force) {forceAcc += force;}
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
        float getInverseMass() { return inverseMass; }
};

#endif