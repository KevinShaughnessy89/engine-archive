#pragma once

#include "core/PrecompiledHeader.hpp"

class Texture;
class ShaderProgram;

struct ChunkSlot {
    bool active = false;
    bool shouldRender = false;
    int lod = 0;
    glm::vec3 aabbMin, aabbMax;
    GLint baseVertex;
    GLuint indexCount;
};

class ChunkModel {
   public:
    ChunkModel() = default;
    // Safe to call again after the first time (e.g. when TerrainConfig::triangleCount changes at
    // runtime) -- frees the previous GL buffers before reallocating at the current sizes.
    void initialize(int maxLoadedChunks);
    int loadChunk(const std::vector<glm::vec3>& vertices, const glm::vec3& aabbMin,
                  const glm::vec3& aabbMax, int lod);
    void unloadChunk(int slot);
    std::vector<GLuint> generateIndicesForLod(int lod);
    void setLod(ChunkSlot& slot, int lod);
    // issues one draw call per visible chunk; ignoreCulling draws every active slot regardless of
    // shouldRender, for passes (e.g. the shadow map) whose visibility isn't the main camera's.
    // bindTextures should be false for depth-only passes, whose shader has no sampler uniforms to
    // bind against.
    void render(ShaderProgram* shader, GLuint firstFreeTextureId, bool ignoreCulling = false,
               bool bindTextures = true);
    std::vector<ChunkSlot> slots;  // indexed by slot number
    std::vector<Texture*> textures;
    size_t maxLoadedChunks;

   private:
    GLuint sharedVAO_lod0, sharedVBO_lod0, sharedEBO_lod0;
    GLuint sharedVAO_lod1, sharedVBO_lod1, sharedEBO_lod1;
    GLuint sharedVAO_lod2, sharedVBO_lod2, sharedEBO_lod2;

    GLuint indirectBuffer;

    size_t verticesPerChunk_lod0, verticesPerChunk_lod1, verticesPerChunk_lod2;
    size_t sharedIndexCount_lod0, sharedIndexCount_lod1, sharedIndexCount_lod2;

    std::vector<int> freeSlots;

    bool initialized = false;
    void teardown();
    void buildSharedIndices();
};