#include "AnimatedFacilities.h"


namespace team12 {
namespace {

constexpr float shutterOpenDegrees = 70.0f;
void drawShutter(const Footprint& office, float angle) {
    const ScopedMatrix booth;
    glTranslatef(office.center.x, 0.0f, office.center.y);
    glRotatef(-90.0f, 0.0f, 1.0f, 0.0f);
    const float scale = office.size.x / ticketOfficeSize.x;
    glScalef(scale, scale, scale);
    const glm::vec3 p{-1.215f, 2.12f, 1.675f};  // Hinge in ticket office coordinates.
    drawBox(p, {1.99f, 0.085f, 0.10f}, palette::steel);
    {
        const ScopedMatrix shutter;
        glTranslatef(p.x, p.y, p.z);  // T(p)
        glRotatef(angle, 1.0f, 0.0f, 0.0f);  // R
        glTranslatef(-p.x, -p.y, -p.z);  // T(-p)
        drawBox(p + glm::vec3{0, -0.53f, 0.0f}, {1.99f, 1.04f, 0.055f}, palette::steel);
        for (float offset : {0.22f, 0.43f, 0.64f, 0.85f}) {
            drawBox(p + glm::vec3{0, -offset, 0.034f}, {1.97f, 0.045f, 0.025f}, palette::concrete);
        }
        drawBox(p + glm::vec3{0, -0.95f, 0.068f}, {0.32f, 0.06f, 0.10f}, palette::facadeWhite);
    }
}

}  // namespace

void AnimatedFacilities::reset() {
    shutter_ = EasedAngle{};
}

void AnimatedFacilities::update(const citylab::Frame& frame, bool toggleShutter) {
    if (toggleShutter) shutter_.toggle(shutterOpenDegrees);
    shutter_.update(frame.dt);
}

void AnimatedFacilities::draw(const StadiumLayout& layout) const {
    drawShutter(layout.ticketOffice, shutter_.value());
}

}  // namespace team12
