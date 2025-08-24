#ifndef _PROJECTILE
#define _PROJECTILE

#include "collision/shapes/Ray.hpp"
#include "core/PrecompiledHeader.hpp"
#include "rendering/ModelUpdateable.hpp"

class Model;

class Projectile : public ModelUpdateable, public CollisionObject {
   public:
    std::string UID;
    glm::vec3 position;
    glm::vec3 inverseMass;
    float velocity;
    float acceleration;
    static int bulletCount;
    int bulletID;
    Ray ray;
    float force;
    float maxLifetime;
    float currentLifetime;
    Projectile(std::string UID, std::string filepath, glm::vec3 position, float velocity,
               float acceleration, int staticFlag, float inverseMass, float force);
    Projectile(const Projectile& other);
    void createModel() override;
    std::vector<UniformData>& updateModelUniforms() override;
    void setMotion(glm::vec3 origin, glm::vec3 direction);
    void integrate(float duration);
    void render();
    glm::vec3 getPosition();
    void update(float duration);

    void initCollisionObject(GeometricData geoData) override;

    GeometricData calculateGeometricData() override;
};

#endif