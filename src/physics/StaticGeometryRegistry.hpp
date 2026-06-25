#pragma once

#include "collision/CollisionAliases.hpp"
#include "environment/StaticGeometrySource.hpp"

using StaticGeometrySourcePtr = std::unique_ptr<StaticGeometrySource>;

struct StaticGeometryEntry {
    StaticGeometrySourcePtr geometry;
    int minX, maxX, minZ, maxZ;
    int gridSize;

    StaticGeometryEntry(StaticGeometrySourcePtr geometry, int minX, int maxX, int minZ, int maxZ, int gridSize)
        : geometry(std::move(geometry)), minX(minX), maxX(maxX), minZ(minZ), maxZ(maxZ), gridSize(gridSize) {}
};

class StaticGeometryRegistry {
    public:

        int minX, maxX, minZ, maxZ;

        std::vector<std::unique_ptr<StaticGeometryEntry>> staticGeometryRegistry;

        void addStaticGeometry(StaticGeometrySourcePtr obj, int minX, int maxX, int minZ, int maxZ, int gridSize) { 
            staticGeometryRegistry.push_back(std::make_unique<StaticGeometryEntry>(std::move(obj), minX, maxX, minZ, maxZ, gridSize));
        }

        std::vector<CollisionShape*> getStaticGeometry(const glm::vec3& position) { 
            
            for (const auto& entry : staticGeometryRegistry) {
                if (position.x >= entry->minX && position.x <= entry->maxX &&
                    position.z >= entry->minZ && position.z <= entry->maxZ) {
                    return entry->geometry->triangleGrid.getAdjacentObjects(position);
                }
            }

            return {};
        }
};