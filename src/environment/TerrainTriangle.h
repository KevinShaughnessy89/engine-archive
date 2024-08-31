#pragma once

class TerrainTriangle : public CollisionObject {

    public:
        TerrainTriangle* adjacentTriangles[3];

        TerrainTriangle(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& vertexC, int indexA, int indexB, int indexC)
        TerrainTriangle(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& vertexC);
}