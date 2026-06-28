#pragma once
#include <memory>

#include "core/PrecompiledHeader.hpp"
#include "rendering/MeshStructs.hpp"
#include "rendering/Model.hpp"

struct Skybox {
   public:
    std::unique_ptr<Model> model;
    Model* getModel() { return model.get(); }
    void createModel() {
        std::vector<MeshVertex> vertices = {
            {{-100.0f, 100.0f, -100.0f, 100.0f}, {0, 0, 0}, {(-100), (100)}, {0, 0, 0}, {0, 0, 0}},
            {{-100.0f, -100.0f, -100.0f, 100.0f},
             {0, 0, 0},
             {(-100), (-100)},
             {0, 0, 0},
             {0, 0, 0}},
            {{100.0f, -100.0f, -100.0f, 100.0f}, {0, 0, 0}, {(100), (-100)}, {0, 0, 0}, {0, 0, 0}},
            {{100.0f, 100.0f, -100.0f, 100.0f}, {0, 0, 0}, {(100), (100)}, {0, 0, 0}, {0, 0, 0}},

            {{-100.0f, 100.0f, 100.0f, 100.0f}, {0, 0, 0}, {(-100), (100)}, {0, 0, 0}, {0, 0, 0}},
            {{-100.0f, -100.0f, 100.0f, 100.0f}, {0, 0, 0}, {(-100), (-100)}, {0, 0, 0}, {0, 0, 0}},
            {{100.0f, -100.0f, 100.0f, 100.0f}, {0, 0, 0}, {(100), (-100)}, {0, 0, 0}, {0, 0, 0}},
            {{100.0f, 100.0f, 100.0f, 100.0f}, {0, 0, 0}, {(100), (100)}, {0, 0, 0}, {0, 0, 0}}};

        std::vector<unsigned int> indices = {// Front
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

        this->model = std::move(std::make_unique<Model>(std::move(vertices), std::move(indices)));
    }
};
