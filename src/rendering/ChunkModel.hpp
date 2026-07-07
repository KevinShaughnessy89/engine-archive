#pragma once

#include "MeshStructs.hpp"
#include "core/PrecompiledHeader.hpp"

class ChunkModel {
   public:
    void initialize(int maxLoadedChunks, int triangleCount);
    int loadChunk(const std::vector<MeshVertex>& vertices, const glm::vec3& aabbMin,
                  const glm::vec3& aabbMax);
    void unloadChunk(int slot);
    void updateVisibility(const std::array<glm::vec4, 6>& frustumPlanes,
                          const glm::vec3& cameraPos);
    void render();  // rebuilds indirect buffer from visible chunks, issues one draw call

   private:
    GLuint sharedVAO, sharedVBO, sharedEBO;
    GLuint indirectBuffer;

    size_t verticesPerChunk;
    size_t maxLoadedChunks;

    std::vector<int> freeSlots;

    struct ChunkSlot {
        bool active = false;
        bool shouldRender = false;
        glm::vec3 aabbMin, aabbMax;
        GLint baseVertex;
        GLuint indexCount;
    };
    std::vector<ChunkSlot> slots;  // indexed by slot number
};