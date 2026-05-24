#include "core/PrecompiledHeader.hpp"
#include "Skybox.hpp"

#include "core/Core.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/MeshStructs.hpp"
#include "rendering/TextureManager.hpp"

Skybox::Skybox() {
    createModel();
}

void Skybox::createModel() {
    auto to01 = [](float val) {
        return (val + 100.0f) / 200.0f;  // map from [-100, 100] to [0, 1]
    };

    std::vector<MeshVertex> skyboxVertices = {{{-100.0f, 100.0f, -100.0f, 100.0f},
                                               {0, 0, 0},
                                               {to01(-100), to01(100)},
                                               {0, 0, 0},
                                               {0, 0, 0}},
                                              {{-100.0f, -100.0f, -100.0f, 100.0f},
                                               {0, 0, 0},
                                               {to01(-100), to01(-100)},
                                               {0, 0, 0},
                                               {0, 0, 0}},
                                              {{100.0f, -100.0f, -100.0f, 100.0f},
                                               {0, 0, 0},
                                               {to01(100), to01(-100)},
                                               {0, 0, 0},
                                               {0, 0, 0}},
                                              {{100.0f, 100.0f, -100.0f, 100.0f},
                                               {0, 0, 0},
                                               {to01(100), to01(100)},
                                               {0, 0, 0},
                                               {0, 0, 0}},

                                              {{-100.0f, 100.0f, 100.0f, 100.0f},
                                               {0, 0, 0},
                                               {to01(-100), to01(100)},
                                               {0, 0, 0},
                                               {0, 0, 0}},
                                              {{-100.0f, -100.0f, 100.0f, 100.0f},
                                               {0, 0, 0},
                                               {to01(-100), to01(-100)},
                                               {0, 0, 0},
                                               {0, 0, 0}},
                                              {{100.0f, -100.0f, 100.0f, 100.0f},
                                               {0, 0, 0},
                                               {to01(100), to01(-100)},
                                               {0, 0, 0},
                                               {0, 0, 0}},
                                              {{100.0f, 100.0f, 100.0f, 100.0f},
                                               {0, 0, 0},
                                               {to01(100), to01(100)},
                                               {0, 0, 0},
                                               {0, 0, 0}}};

    std::vector<unsigned int> skyboxIndices = {// Front
                                               2, 1, 0, 0, 3, 2,
                                               // Right
                                               6, 2, 3, 3, 7, 6,
                                               // Back
                                               5, 6, 7, 7, 4, 5,
                                               // Left
                                               1, 5, 4, 4, 0, 1,
                                               // Top
                                               3, 0, 4, 4, 7, 3,
                                               // Bottom
                                               6, 5, 1, 1, 2, 6};

    model = new Model(skyboxVertices, skyboxIndices, Textures.getTexture("skyboxTexture"));

    this->shouldRender = true;
}

std::vector<UniformData>& Skybox::updateModelUniforms() {
    // Do nothing
    return latestUniforms;
}

void Skybox::render(ShaderProgram* shader, int lastFreeTextureID) {
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_CULL_FACE);
    model->render(shader, lastFreeTextureID);
    glEnable(GL_CULL_FACE);
    glDepthFunc(GL_LESS);
}
