#include "core/PrecompiledHeader.hpp"
#include "SunModel.hpp"

#include <cmath>
#include <numbers>

#include "rendering/MeshStructs.hpp"

SunModel::SunModel() {
    createModel();
}

SunModel::~SunModel() {
}

void SunModel::createModel() {
    std::vector<MeshVertex> vertices;
    std::vector<unsigned int> indices;

    const int sectors = 36;
    const int stacks = 18;

    // Generate vertices
    for (int i = 0; i <= stacks; ++i) {
        float stackAngle = i * std::numbers::pi_v<float> / stacks;  // 0 to Ï€
        float xy = sin(stackAngle);            // sin instead of cos
        float z = cos(stackAngle);             // cos instead of sin

        for (int j = 0; j <= sectors; ++j) {
            float sectorAngle = j * 2 * std::numbers::pi_v<float> / sectors;

            float x = xy * cos(sectorAngle);
            float y = xy * sin(sectorAngle);

            vertices.push_back({{x, y, z, 1.0f},
                                {0.0f, 0.0f, 0.0f},
                                {0.f, 0.f},
                                {0.f, 0.f, 0.f},
                                {0.f, 0.f, 0.f}});
        }
    }

    for (int i = 0; i < stacks; ++i) {
        int k1 = i * (sectors + 1);
        int k2 = k1 + sectors + 1;

        for (int j = 0; j < sectors; ++j, ++k1, ++k2) {
            if (i != 0) {
                indices.push_back(k1);
                indices.push_back(k2);
                indices.push_back(k1 + 1);
            }

            if (i != (stacks - 1)) {
                indices.push_back(k1 + 1);
                indices.push_back(k2);
                indices.push_back(k2 + 1);
            }
        }
    }

    model = new Model(std::move(vertices), std::move(indices));
    this->shouldRender = true;
}

void SunModel::render(ShaderProgram* shader, int lastFreeTextureID) {
    // std::cout << "sunPosition: " << sunPosition.y << std::endl;
    if (sunPosition.y < -SunHelper::radius) return;

    glDepthMask(GL_FALSE);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    model->render(shader, lastFreeTextureID);
    glEnable(GL_CULL_FACE);  // Restore if you use it elsewhere
    glDepthMask(GL_TRUE);
}

std::vector<UniformData>& SunModel::updateModelUniforms() {
    latestUniforms.clear();

    SunHelper::updateSunPosition(sunPosition, sunColour);

    // std::cout << "sunPosition: (" << sunPosition.x << ", " << sunPosition.y << ", " <<
    // sunPosition.z << ")" << std::endl;

    glm::mat4 model = SunHelper::calculateModelMatrix(sunPosition);

    latestUniforms.insert(
        latestUniforms.end(),
        {{"sunColour", sunColour}, {"intensity", SunHelper::intensity}, {"model", model}});

    return latestUniforms;
}
