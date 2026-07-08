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
    // issues one draw call per visible chunk; ignoreCulling draws every active slot regardless of
    // shouldRender, for passes (e.g. the shadow map) whose visibility isn't the main camera's
    void render(ShaderProgram* shader, GLuint firstFreeTextureId, bool ignoreCulling = false);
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