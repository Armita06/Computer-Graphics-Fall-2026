#pragma once

#include <citylab/CityLab.h>

namespace team07 {

class ModelMatrix {
public:
    ModelMatrix() { glPushMatrix(); }
    ~ModelMatrix() { glPopMatrix(); }
    ModelMatrix(const ModelMatrix&) = delete;
    ModelMatrix& operator=(const ModelMatrix&) = delete;
};

struct Block {
    glm::vec3 center;
    glm::vec3 size;
};

inline void drawBlock(const Block& block, const glm::vec3& color) {
    const ModelMatrix part;
    glTranslatef(block.center.x, block.center.y, block.center.z);
    glScalef(block.size.x, block.size.y, block.size.z);
    glColor3fv(&color.x);
    citylab::shapes::box(1.0f, 1.0f, 1.0f);
}

inline void drawPaving(const glm::vec3& position, const glm::vec2& size, const glm::vec3& color) {
    const ModelMatrix part;
    glTranslatef(position.x, position.y, position.z);
    glColor3fv(&color.x);
    citylab::shapes::plane(size.x, size.y);
}

}  // namespace team07
