#include "ChunkModel.hpp"

void ChunkModel::initialize() {
    maxLoadedChunks = maxLoaded;
    verticesPerChunk = (triCount + 1) * (triCount + 1);

    slots.resize(maxLoadedChunks);
    freeSlots.resize(maxLoadedChunks);
    for (int i = 0; i < maxLoadedChunks; i++) freeSlots[i] = i;

    glGenBuffers(1, &sharedVBO);
    glBindBuffer(GL_ARRAY_BUFFER, sharedVBO);
    glBufferData(GL_ARRAY_BUFFER, maxLoadedChunks * verticesPerChunk * sizeof(Vertex), nullptr,
                 GL_DYNAMIC_DRAW);

    // sharedEBO built once too — same topology for every chunk, generated a single time

    glGenVertexArrays(1, &sharedVAO);
    glBindVertexArray(sharedVAO);
    glBindBuffer(GL_ARRAY_BUFFER, sharedVBO);
    // your usual glVertexAttribPointer calls
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sharedEBO);

    glGenBuffers(1, &indirectBuffer);  // sized/filled per-frame in render()
}

int TerrainModel::loadChunk(const std::vector<Vertex>& vertices, const glm::vec3& aabbMin,
                            const glm::vec3& aabbMax) {
    int slot = freeSlots.back();
    freeSlots.pop_back();

    slots[slot].active = true;
    slots[slot].aabbMin = aabbMin;
    slots[slot].aabbMax = aabbMax;
    slots[slot].baseVertex = slot * verticesPerChunk;
    slots[slot].indexCount = /* fixed, same for every chunk */;

    glBindBuffer(GL_ARRAY_BUFFER, sharedVBO);
    glBufferSubData(GL_ARRAY_BUFFER, slot * verticesPerChunk * sizeof(Vertex),
                    vertices.size() * sizeof(Vertex), vertices.data());

    return slot;
}