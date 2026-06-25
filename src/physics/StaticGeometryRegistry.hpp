#pragma once

#include "collision/CollisionAliases.hpp"

using StaticGeometrySourcePtr = std::shared_ptr<StaticGeometrySource>

struct StaticGeometryEntry {
    sStaticGeometrySourcePtr geometry;
    int minX, maxX, minZ, maxZ;
    int gridSize;

    StaticGeometryEntry(StaticGeometrySourcePtr geometry, int minX, int maxX, int minZ, int maxZ, int gridSize)
        : geometry(geometry), minX(minX), maxX(maxX), minZ(minZ), maxZ(maxZ), gridSize(gridSize) {}
}

class StaticGeometryRegistry {
    public:

        int minX, maxX, minZ, maxZ;

        std::vector<StaticGeometrySourcePtr> staticGeometryRegistry;

        void addStaticGeometry(StaticGeometrySourcePtr obj, int minX, int maxX, int minZ, int maxZ, int gridSize) { 
            staticGeometryRegistry.push_back(std::make_shared<StaticGeometryEntry>(obj, minX, maxX, minZ, maxZ, gridSize));
        }

        std::vector<CollisionObjectPtr> getStaticGeometry(const glm::vec3& position) { 
            
            for (const auto& entry : staticGeometryRegistry) {
                if (position.x >= entry->minX && position.x <= entry->maxX &&
                    position.z >= entry->minZ && position.z <= entry->maxZ) {
                    return entry->geometry->triangleGrid->getAdjacentObjects(position);
                }
            }

            return nullptr;
        }
};