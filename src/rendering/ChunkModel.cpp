#include "ChunkModel.hpp"

#include <iostream>
#include <tracy/Tracy.hpp>

#include "components/rendering/CameraState.hpp"
#include "core/Core.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "environment/TerrainConfig.hpp"
#include "rendering/CameraController.hpp"
#include "rendering/ShaderProgram.hpp"
#include "rendering/Texture.hpp"

namespace {
// Each chunk keeps all 3 LOD tiers permanently resident as separate slots (see
// ChunkModel::initialize's maxLoadedChunks comment); the correct tier to draw is picked here by
// distance rather than by mutating a slot's .lod, since a slot's .lod/baseVertex pairing is fixed
// to whichever shared buffer its vertex data was actually uploaded into at load time.
int desiredLodForDistance(float distance) {
    if (distance > TerrainConfig::lod2Distance) return 2;
    if (distance > TerrainConfig::lod1Distance) return 1;
    return 0;
}
}  // namespace

void ChunkModel::teardown() {
    glDeleteBuffers(1, &sharedVBO_lod0);
    glDeleteBuffers(1, &sharedVBO_lod1);
    glDeleteBuffers(1, &sharedVBO_lod2);
    glDeleteBuffers(1, &sharedEBO_lod0);
    glDeleteBuffers(1, &sharedEBO_lod1);
    glDeleteBuffers(1, &sharedEBO_lod2);
    glDeleteVertexArrays(1, &sharedVAO_lod0);
    glDeleteVertexArrays(1, &sharedVAO_lod1);
    glDeleteVertexArrays(1, &sharedVAO_lod2);
}

void ChunkModel::initialize(int maxLoaded) {
    if (initialized) teardown();
    initialized = true;

    maxLoadedChunks = maxLoaded * 3;  // multiply by 3 to account for LODs
    verticesPerChunk_lod0 = (TerrainConfig::triangleCount + 1) * (TerrainConfig::triangleCount + 1);
    verticesPerChunk_lod1 =
        ((TerrainConfig::triangleCount + 1) * (TerrainConfig::triangleCount + 1) / 2);
    verticesPerChunk_lod2 =
        ((TerrainConfig::triangleCount + 1) * (TerrainConfig::triangleCount + 1) / 4);

    slots.resize(maxLoadedChunks);
    freeSlots.resize(maxLoadedChunks);
    for (int i = 0; i < maxLoadedChunks; i++) freeSlots[i] = i;

    glGenBuffers(1, &sharedVBO_lod0);
    glBindBuffer(GL_ARRAY_BUFFER, sharedVBO_lod0);
    glBufferData(GL_ARRAY_BUFFER, maxLoadedChunks * verticesPerChunk_lod0 * sizeof(glm::vec3),
                 nullptr, GL_DYNAMIC_DRAW);

    glGenBuffers(1, &sharedVBO_lod1);
    glBindBuffer(GL_ARRAY_BUFFER, sharedVBO_lod1);
    glBufferData(GL_ARRAY_BUFFER, maxLoadedChunks * verticesPerChunk_lod1 * sizeof(glm::vec3),
                 nullptr, GL_DYNAMIC_DRAW);

    glGenBuffers(1, &sharedVBO_lod2);
    glBindBuffer(GL_ARRAY_BUFFER, sharedVBO_lod2);
    glBufferData(GL_ARRAY_BUFFER, maxLoadedChunks * verticesPerChunk_lod2 * sizeof(glm::vec3),
                 nullptr, GL_DYNAMIC_DRAW);

    // Every chunk shares the same grid topology, so the index buffer is built once here
    // rather than per-chunk; loadChunk() only ever uploads vertex positions.
    glGenBuffers(1, &sharedEBO_lod0);
    glGenBuffers(1, &sharedEBO_lod1);
    glGenBuffers(1, &sharedEBO_lod2);

    glGenVertexArrays(1, &sharedVAO_lod0);
    glBindVertexArray(sharedVAO_lod0);
    glBindBuffer(GL_ARRAY_BUFFER, sharedVBO_lod0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sharedEBO_lod0);

    glGenVertexArrays(1, &sharedVAO_lod1);
    glBindVertexArray(sharedVAO_lod1);
    glBindBuffer(GL_ARRAY_BUFFER, sharedVBO_lod1);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sharedEBO_lod1);

    glGenVertexArrays(1, &sharedVAO_lod2);
    glBindVertexArray(sharedVAO_lod2);
    glBindBuffer(GL_ARRAY_BUFFER, sharedVBO_lod2);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sharedEBO_lod2);

    glPatchParameteri(GL_PATCH_VERTICES,
                      3);  // Set here since ChunkModel is the only user of tessellation shaders in
                           // the engine, and it always uses 3 control points per patch.

    buildSharedIndices();
}

void ChunkModel::setLod(ChunkSlot& slot, int lod) {
    slot.lod = lod;
    if (lod == 0) {
        slot.indexCount = sharedIndexCount_lod0;  // Use the index count for LOD 0
    } else if (lod == 1) {
        slot.indexCount = sharedIndexCount_lod1;  // Use the index count for LOD 1
    } else if (lod == 2) {
        slot.indexCount = sharedIndexCount_lod2;  // Use the index count for LOD 2
    }
}

std::vector<GLuint> ChunkModel::generateIndicesForLod(int indexCount) {
    std::vector<GLuint> indices;
    int rowWidth = indexCount + 1;
    indices.reserve(indexCount * indexCount * 6);

    for (int z = 0; z < indexCount; z++) {
        for (int x = 0; x < indexCount; x++) {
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
    return indices;
}

void ChunkModel::buildSharedIndices() {
    std::vector<GLuint> indices_lod0 = generateIndicesForLod(TerrainConfig::triangleCount);
    sharedIndexCount_lod0 = indices_lod0.size();
    std::vector<GLuint> indices_lod1 = generateIndicesForLod(TerrainConfig::triangleCount / 2);
    sharedIndexCount_lod1 = indices_lod1.size();
    std::vector<GLuint> indices_lod2 = generateIndicesForLod(TerrainConfig::triangleCount / 4);
    sharedIndexCount_lod2 = indices_lod2.size();

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sharedEBO_lod0);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices_lod0.size() * sizeof(GLuint), indices_lod0.data(),
                 GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sharedEBO_lod1);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices_lod1.size() * sizeof(GLuint), indices_lod1.data(),
                 GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sharedEBO_lod2);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices_lod2.size() * sizeof(GLuint), indices_lod2.data(),
                 GL_STATIC_DRAW);
}

int ChunkModel::loadChunk(const std::vector<glm::vec3>& vertices, const glm::vec3& aabbMin,
                          const glm::vec3& aabbMax, int lod) {
    ZoneScoped;
    ZoneValue(vertices.size());
    int slot = freeSlots.back();
    freeSlots.pop_back();

    slots[slot].active = true;
    slots[slot].aabbMin = aabbMin;
    slots[slot].aabbMax = aabbMax;
    slots[slot].lod = lod;
    slots[slot].baseVertex = slot * (lod == 0   ? verticesPerChunk_lod0
                                     : lod == 1 ? verticesPerChunk_lod1
                                                : verticesPerChunk_lod2);
    slots[slot].indexCount = (lod == 0)   ? sharedIndexCount_lod0
                             : (lod == 1) ? sharedIndexCount_lod1
                                          : sharedIndexCount_lod2;

    if (lod == 0) {
        glBindBuffer(GL_ARRAY_BUFFER, sharedVBO_lod0);
    } else if (lod == 1) {
        glBindBuffer(GL_ARRAY_BUFFER, sharedVBO_lod1);
    } else if (lod == 2) {
        glBindBuffer(GL_ARRAY_BUFFER, sharedVBO_lod2);
    }

    int numVertices;
    if (lod == 0) {
        numVertices = verticesPerChunk_lod0;
    } else if (lod == 1) {
        numVertices = verticesPerChunk_lod1;
    } else if (lod == 2) {
        numVertices = verticesPerChunk_lod2;
    }
    glBufferSubData(GL_ARRAY_BUFFER, slot * numVertices * sizeof(glm::vec3),
                    vertices.size() * sizeof(glm::vec3), vertices.data());

    return slot;
}

void ChunkModel::unloadChunk(int slot) {
    ZoneScoped;
    slots[slot].active = false;
    freeSlots.push_back(slot);
}

void ChunkModel::render(ShaderProgram* shader, GLuint firstFreeTextureId, bool ignoreCulling,
                        bool bindTextures) {
    ZoneScoped;
    bool anyVisible = false;
    for (auto& s : slots) {
        if (s.active && ((ignoreCulling || s.shouldRender))) {
            anyVisible = true;
            break;
        }
    }
    if (!anyVisible) return;

    if (bindTextures) {
        for (unsigned int i = 0; i < textures.size(); i++) {
            textures[i]->bindTexture(shader, firstFreeTextureId + i);
        }
    }

    CameraState& cameraState = Registry.get<CameraState>(CameraController::activeCamera);
    glm::vec3 cameraPosition = cameraState.cameraPosition;

    {
    ZoneScopedN("ChunkModel::render: LOD draw submission");
    ZoneValue(slots.size());
    for (int Lod = 0; Lod <= 2; Lod++) {
        if (Lod == 0) {
            glBindVertexArray(sharedVAO_lod0);
        } else if (Lod == 1) {
            glBindVertexArray(sharedVAO_lod1);
        } else if (Lod == 2) {
            glBindVertexArray(sharedVAO_lod2);
        }

        for (auto& s : slots) {
            if (!s.active || (!ignoreCulling && !s.shouldRender) || s.lod != Lod) continue;

            float distance = glm::distance(cameraPosition, glm::vec3(s.aabbMin.x, 0, s.aabbMin.z));
            if (desiredLodForDistance(distance) != Lod) continue;

            glDrawElementsBaseVertex(GL_PATCHES, s.indexCount, GL_UNSIGNED_INT, nullptr,
                                     s.baseVertex);
        }
    }
    }
}