#pragma once

#include "core/PrecompiledHeader.hpp"

class Texture;
class ShaderProgram;

struct ChunkSlot {
    bool active = false;
    bool shouldRender = false;
    glm::vec3 aabbMin, aabbMax;
    GLint baseVertex;
    GLuint indexCount;
};

class ChunkModel {
   public:
    ChunkModel() = default;
    void initialize(int maxLoadedChunks);
    int loadChunk(const std::vector<glm::vec3>& vertices, const glm::vec3& aabbMin,
                  const glm::vec3& aabbMax);
    void unloadChunk(int slot);
    void render(ShaderProgram* shader,
                GLuint firstFreeTextureId);  // issues one draw call per visible chunk
    std::vector<ChunkSlot> slots;            // indexed by slot number
    std::vector<Texture*> textures;

   private:
    GLuint sharedVAO, sharedVBO, sharedEBO;
    GLuint indirectBuffer;

    size_t verticesPerChunk;
    size_t maxLoadedChunks;
    size_t sharedIndexCount;

    std::vector<int> freeSlots;

    void buildSharedIndices();
};