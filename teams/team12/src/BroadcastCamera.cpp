#include "BroadcastCamera.h"

#include <cmath>
#include <glm/gtc/constants.hpp>

namespace team12 {
namespace {

constexpr glm::vec3 dark{0.12f, 0.14f, 0.16f};
constexpr glm::vec3 orange{0.97f, 0.49f, 0.075f};
constexpr glm::vec3 aluminum{0.68f, 0.71f, 0.74f};
constexpr float hingeHeight = 1.26f;
constexpr float boomLength = 4.35f;

void drawBase() {
    drawBox({0.0f, 0.12f, 0.0f}, {1.86f, 0.24f, 1.45f}, dark);
    for (const float x : {-0.77f, 0.77f}) {
        drawBox({x, 0.07f, 0.0f}, {0.26f, 0.14f, 1.9f}, aluminum);
    }
    drawBox({0.0f, 0.34f, 0.0f}, {0.96f, 0.24f, 0.83f}, orange);
}

void drawTurret() {
    drawBox({0.0f, 0.75f, 0.0f}, {0.64f, 0.64f, 0.60f}, dark);
    drawBox({0.0f, 0.97f, 0.0f}, {0.80f, 0.18f, 0.83f}, orange);
    for (const float side : {-1.0f, 1.0f}) {
        drawBox({0.0f, 1.16f, side * 0.32f}, {0.38f, 0.42f, 0.13f}, aluminum);
    }
}

void drawBoom() {
    drawBox({1.66f, 0.0f, 0.0f}, {5.4f, 0.19f, 0.31f}, orange);
    drawBox({1.72f, 0.20f, 0.0f}, {4.75f, 0.10f, 0.15f}, aluminum);
    for (const float x : {-0.42f, 0.88f, 2.18f, 3.48f}) {
        drawBox({x, 0.10f, 0.0f}, {0.13f, 0.24f, 0.17f}, dark);
    }
    drawBox({-1.10f, -0.07f, 0.0f}, {0.58f, 0.53f, 0.55f}, dark);
}

void drawHead() {
    drawBox({0.0f, -0.14f, 0.0f}, {0.29f, 0.32f, 0.36f}, aluminum);
    drawBox({0.0f, -0.42f, -0.04f}, {0.74f, 0.34f, 0.48f}, dark);
    drawBox({0.47f, -0.44f, -0.04f}, {0.32f, 0.27f, 0.32f}, dark);
    drawBox({0.638f, -0.44f, -0.04f}, {0.018f, 0.19f, 0.21f}, {0.16f, 0.57f, 0.73f});
    drawBox({-0.18f, -0.19f, -0.06f}, {0.16f, 0.12f, 0.16f}, {1.0f, 0.14f, 0.14f});
}

}  // namespace

void BroadcastCamera::init(const StadiumLayout& layout) {
    scale_ = layout.pitch.size.x / 70.0f;
    const float z = layout.pitch.center.y + layout.pitch.size.y * 0.5f
                    + layout.sidelineClearance + 4.75f * scale_;
    origin_ = {layout.pitch.center.x + 10.0f * scale_, 0.012f, z};
    baseList_.compile(drawBase);
    turretList_.compile(drawTurret);
    boomList_.compile(drawBoom);
    headList_.compile(drawHead);
    reset();
}

void BroadcastCamera::update(double time) {
    constexpr double turn = glm::two_pi<double>();
    turretYaw_ = 22.0f * static_cast<float>(std::sin(turn * time / 13.0));
    boomLift_ = 23.0f + 20.0f * static_cast<float>(std::sin(turn * time / 9.0 + 0.44));
    headPan_ = 84.0f + 27.0f * static_cast<float>(std::sin(turn * time / 6.5 + 0.83));
}

void BroadcastCamera::draw() const {
    const ScopedMatrix base;
    glTranslatef(origin_.x, origin_.y, origin_.z);
    glScalef(scale_, scale_, scale_);
    baseList_.draw(drawBase);

    const ScopedMatrix turret;
    glRotatef(turretYaw_, 0.0f, 1.0f, 0.0f);
    turretList_.draw(drawTurret);

    const ScopedMatrix boom;
    glTranslatef(0.0f, hingeHeight, 0.0f);
    glRotatef(boomLift_, 0.0f, 0.0f, 1.0f);
    boomList_.draw(drawBoom);

    const ScopedMatrix head;
    glTranslatef(boomLength, 0.0f, 0.0f);
    glRotatef(headPan_, 0.0f, 1.0f, 0.0f);
    glRotatef(-16.0f, 0.0f, 0.0f, 1.0f);
    headList_.draw(drawHead);
}

}  // namespace team12
