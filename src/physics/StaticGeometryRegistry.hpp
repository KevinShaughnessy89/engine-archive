#pragma once

struct StaticGeometryEntry {
    std::shared_ptr<StaticGeometrySource> geometry;
    int minX, maxX, minZ, maxZ;
    int gridSize;

    StaticGeometryEntry(std::shared_ptr<StaticGeometrySource> geometry, int minX, int maxX, int minZ, int maxZ, int gridSize)
        : geometry(geometry), minX(minX), maxX(maxX), minZ(minZ), maxZ(maxZ), gridSize(gridSize) {}
}

class StaticGeometryRegistry {
    public:

        int minX, maxX, minZ, maxZ;

        std::vector<std::shared_ptr<StaticGeometryEntry>> staticGeometryRegistry;

        void addStaticGeometry(std::shared_ptr<StaticGeometrySource> obj, int minX, int maxX, int minZ, int maxZ, int gridSize) { 
            staticGeometryRegistry.push_back(std::make_shared<StaticGeometryEntry>(obj, minX, maxX, minZ, maxZ, gridSize));
        }

        std::shared_ptr<CollisionShape> getStaticGeometry(const glm::vec3& position) { 
            
            for (const auto& entry : staticGeometryRegistry) {
                if (position.x >= entry->minX && position.x <= entry->maxX &&
                    position.z >= entry->minZ && position.z <= entry->maxZ) {
                    return entry->geometry->triangleGrid->getAdjacentTriangles(position);
                }
            }

            return nullptr;
        }
};