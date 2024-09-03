#pragma once

class TerrainTriangle : public CollisionObject, public Triangle {

struct TerrainVertex {
    int index;
    glm::vec3 vertex;
    glm::vec3 smoothNormal;
    glm::vec2 textureUV;
    glm::vec3 tangent;
    glm::vec3 biTangent;
};

    public:
        TerrainTriangle* adjacentTriangles[3];
        TerrainVertex terrainVertices[3];
        glm::vec3 smoothNormals[3];
        Texture texture;
        Model* triangleModel;
        TerrainTriangle(
            const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& vertexC, 
            int indexA, int indexB, int indexC
        );
        void calculateSmoothNormals();
        bool triangleContainsVertex(TerrainTriangle* searchTriangle, int index);
        void calculateSmoothNormalRecursive(const int index, TerrainTriangle* triangle, 
                                    glm::vec3& averageNormal, 
                                    std::unordered_set<TerrainTriangle*>& visitedTriangles);

}
