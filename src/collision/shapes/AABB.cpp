CollisionResult* AABB::collideWithAABB(const AABB& other) const {
    glm::vec3 distance = glm::abs(currentCenter - other.currentCenter);
    glm::vec3 sumHalfExtents = halfExtents + other.halfExtents;
    return glm::all(glm::lessThanEqual(distance, sumHalfExtents));
}