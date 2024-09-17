#include "BatchRenderer.hpp"

void createBatch(std::string batchID, ShaderProgram* shader, glm::mat4 viewMatrix, glm::mat3 perspectiveMatrix) {
    batches.emplace_back( {batchID, shader, std::vector<Model*>{}, viewMatrix, perspectiveMatrix} );
}
void addModel(std::string batchID, Model* model) {
    for (const auto& batch : batches) {
        if (batch.batchID == batchID) {
            batch.models.push_back(model);
        }
    } else std::cout << "Could not place Model in batch, batch IF not found" << std::endl;
}

void renderBatches() {
    for (const auto& batch : batches) {
        Uniform.setUniform(batch.shader, "view", Camera.getViewMatrix());
        Uniform.setUniform(batch.shader, "perspective", Display.getPerspectiveMatrix());
        for (const auto& model : batch.models) {
            model->render();
        }
    }
}