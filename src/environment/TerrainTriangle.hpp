#pragma once
#include "core/PrecompiledHeader.hpp"


#include "collision/CollisionObject.hpp"
#include "collision/shapes/Triangle.hpp"

class Texture;
class Model;

class TerrainTriangle : public CollisionObject, public Triangle {

    public:
        int indexA, indexB, indexC;
        TerrainTriangle();
        TerrainTriangle* adjacentTriangles[3];
        TerrainTriangle(
            glm::vec3 vertexA, glm::vec3 vertexB, glm::vec3 vertexC,
            int indexA, int indexB, int indexC
        );
        TerrainTriangle(
            glm::vec3 vertexA, glm::vec3 vertexB, glm::vec3 vertexC,
            int indexA, int indexB, int indexC,
            TerrainTriangle* adjacentAB, TerrainTriangle* adjacentBC, TerrainTriangle* adjacentCA
        );
        void initCollisionObject(GeometricData geoData) override;
        GeometricData calculateGeometricData() override;
};
