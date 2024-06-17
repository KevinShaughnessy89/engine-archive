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
        glm::quat orientation;
        glm::mat4 modelMatrix;
        float linearDamping;
        glm::vec3 forceAcc;
        int staticFlag;
        Model* objectModel;
        AABB aabb;

        void setAABB();
        void speak() { std::cout << "in object " << UID << std::endl; }
        void printAABB() {
            std::cout << "c, r1, r2, r3" << glm::to_string(aabb.center) << " " << aabb.r[0] << " " << aabb.r[1] << " " << aabb.r[2] << "\n";
        }
        Object(std::string UID, std::string modelFilePath, int staticFlag, float xInitial, float yInitial, float zInitial);
        Object(std::string UID, std::string modelFilePath);
        Object(const Object& other);
        Object();
        void setInverseMass(float inverseMass) {this->inverseMass = inverseMass;}
        glm::vec3 getPosition() { return position; }
        virtual void integrate(float duration);
        void Draw(ShaderProgram &shader);
        void updatePositionInShader();
        void addForce(glm::vec3 force) {forceAcc += force;}
        glm::vec3 getForceAcc() { return forceAcc; }
        void linearMove(glm::vec3 target);
        void rotate(float degrees, glm::vec3 axis);
        int getModelLoc();
        void setPosition(glm::vec3 position);
        AABB getObjectAABB() { return aabb; }
        void setPositionXYZ(int axis, float value);
        void setPositionFL(float x, float y, float z);
        void updateAABB(glm::vec3 delta);

        glm::vec3 getVelocity() { return velocity; }
        void setVelocity(glm::vec3 velocity) { this->velocity = glm::vec3(velocity); }
        float getInverseMass() { return inverseMass; }
};

#endif