#ifndef _OBJECT
#define _OBJECT

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
class Model;
class ShaderProgram;
#include "/home/kevinshaughnessy89/engine/src/collision/BoundingBox.h"

class Object {


    public:
        std::string UID;
        float inverseMass;
        glm::mat3 principleAxes;
        glm::mat3 inertiaTensorLocal;
        glm::mat3 inverseInertiaTensorLocal;
        glm::mat3 inverseInertiaTensorWorld;
        glm::vec3 position;
        glm::vec3 angularPosition;
        glm::vec3 velocity;
        glm::vec3 angularVelocity;
        glm::vec3 acceleration;
        glm::vec3 angularAccleration;
        glm::mat4 modelMatrix;
        glm::mat4 translationMatrix;
        glm::mat3 rotationMatrix;
        float linearDamping;
        float angularDamping;
        glm::vec3 forceAcc;
        glm::vec3 torqueAcc;
        int staticFlag;
        Model* objectModel;
        AABB aabb;
        glm::vec3 centroid;
        void setInitialPosition(glm::vec3 position);
        void calculateModelMatrix();
        void createTranslationMatrix(const glm::vec3& centroid);
        void createRotationMatrix(const glm::mat3& principleAxes);
        void updateIitw();
        void printMemberVariables() const;
        glm::vec3 localToWorld(glm::vec3 point);
        void addForceAtBodyPoint(glm::vec3 point, glm::vec3 force);
        void addForceAtPoint(glm::vec3 point, glm::vec3 force);
        void translate(glm::vec3 translation);
        void rotate(glm::vec3 rotation);
        void updateModelMatrix();
        glm::mat3 getInertiaTensorLocal();
        glm::mat3 getInverseInertiaTensorLocal(glm::mat3 inertiaTensor);
        glm::mat3 getInverseInertiaTensorWorld(glm::mat3 inertiaTensor);
        glm::mat3 calculateInverseTranspose();

        void setAABB();
        void speak() { std::cout << "in object " << UID << std::endl; }
        void printAABB() {
            std::cout << "c, r1, r2, r3" << glm::to_string(aabb.center) << " " << aabb.r[0] << " " << aabb.r[1] << " " << aabb.r[2] << "\n";
        }
        Object(std::string UID, std::string modelFilePath, int staticFlag, glm::vec3 position, float initialAcceleration);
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