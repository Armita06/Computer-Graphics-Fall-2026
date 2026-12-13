#pragma once

#include <citylab/CityLab.h>

namespace team07 {

struct Tower {
    glm::vec3 position;
    bool north;
};

void drawTower(const Tower& tower);
void addTowerColliders(citylab::Context& ctx, const Tower& tower);

}  // namespace team07
