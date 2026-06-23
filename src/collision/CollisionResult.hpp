struct CollisionResult {
    bool collided = false;
    glm::vec3 intersectionPoint = glm::vec3(std::numeric_limits<float>::quiet_NaN());
    glm::vec3 normal = glm::vec3(0.0f, 0.0f, 0.0f);
    operator bool() const { return collided; }
    float penetrationDepth = 0.0f;
    float t = 0.f;

    CollisionResult() = default;
    CollisionResult(bool collided, const glm::vec3& intersectionPoint, const glm::vec3& normal,
                    float penetrationDepth)
        : collided(collided),
          intersectionPoint(intersectionPoint),
          normal(normal),
          penetrationDepth(penetrationDepth) {}
    CollisionResult(CollisionResult& other)
        : collided(other.collided),
          intersectionPoint(other.intersectionPoint),
          normal(other.normal),
          penetrationDepth(other.penetrationDepth) {}
};
