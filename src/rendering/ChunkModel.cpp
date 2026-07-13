#include "ChunkModel.hpp"

#include "environment/TerrainConfig.hpp"
#include "rendering/ShaderProgram.hpp"
#include "rendering/Texture.hpp"

void ChunkModel::initialize(int maxLoaded) {
    maxLoadedChunks = maxLoaded;
    verticesPerChunk = (TerrainConfig::triangleCount + 1) * (TerrainConfig::triangleCount + 1);

    slots.resize(maxLoadedChunks);
    freeSlots.resize(maxLoadedChunks);
    for (int i = 0; i < maxLoadedChunks; i++) freeSlots[i] = i;

    glGenBuffers(1, &sharedVBO);
    glBindBuffer(GL_ARRAY_BUFFER, sharedVBO);
    glBufferData(GL_ARRAY_BUFFER, maxLoadedChunks * verticesPerChunk * sizeof(glm::vec3), nullptr,
                 GL_DYNAMIC_DRAW);

    // Every chunk shares the same grid topology, so the index buffer is built once here
    // rather than per-chunk; loadChunk() only ever uploads vertex positions.
    glGenBuffers(1, &sharedEBO);

    glGenVertexArrays(1, &sharedVAO);
    glBindVertexArray(sharedVAO);
    glBindBuffer(GL_ARRAY_BUFFER, sharedVBO);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sharedEBO);

    buildSharedIndices();
}

void ChunkModel::buildSharedIndices() {
    std::vector<GLuint> indices;
    int rowWidth = TerrainConfig::triangleCount + 1;

    for (int z = 0; z < TerrainConfig::triangleCount; z++) {
        for (int x = 0; x < TerrainConfig::triangleCount; x++) {
            GLuint topLeft = z * rowWidth + x;
            GLuint topRight = topLeft + 1;
            GLuint bottomLeft = (z + 1) * rowWidth + x;
            GLuint bottomRight = bottomLeft + 1;

            indices.push_back(topLeft);
            indices.push_back(bottomLeft);
            indices.push_back(topRight);

            indices.push_back(topRight);
            indices.push_back(bottomLeft);
            indices.push_back(bottomRight);
        }
    }

    sharedIndexCount = indices.size();

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sharedEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(),
                 GL_STATIC_DRAW);
}

int ChunkModel::loadChunk(const std::vector<glm::vec3>& vertices, const glm::vec3& aabbMin,
                          const glm::vec3& aabbMax) {
    int slot = freeSlots.back();
    freeSlots.pop_back();

    slots[slot].active = true;
    slots[slot].aabbMin = aabbMin;
    slots[slot].aabbMax = aabbMax;
    slots[slot].baseVertex = slot * verticesPerChunk;
    slots[slot].indexCount = sharedIndexCount;

    glBindBuffer(GL_ARRAY_BUFFER, sharedVBO);
    glBufferSubData(GL_ARRAY_BUFFER, slot * verticesPerChunk * sizeof(glm::vec3),
                    vertices.size() * sizeof(glm::vec3), vertices.data());

    return slot;
}

void ChunkModel::unloadChunk(int slot) {
    slots[slot].active = false;
    freeSlots.push_back(slot);
}

void ChunkModel::render(ShaderProgram* shader, GLuint firstFreeTextureId, bool ignoreCulling) {
    bool anyVisible = false;
    for (auto& s : slots) {
        if (s.active && (ignoreCulling || s.shouldRender)) {
            anyVisible = true;
            break;
        }
    }
    if (!anyVisible) return;

    for (unsigned int i = 0; i < textures.size(); i++) {
        textures[i]->bindTexture(shader, firstFreeTextureId + i);
    }

    glBindVertexArray(sharedVAO);
    for (auto& s : slots) {
        if (!s.active || (!ignoreCulling && !s.shouldRender)) continue;
        glDrawElementsBaseVertex(GL_TRIANGLES, s.indexCount, GL_UNSIGNED_INT, nullptr,
                                 s.baseVertex);
    }
}