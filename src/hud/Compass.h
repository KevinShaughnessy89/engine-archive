#pragma once

#include "HUDElement.h"

class Compass : public HUDElement {

    public:
        float radians;
        void update() override;
        void render() override {}

};