#include "ServiceRoute.h"
#include "Drawing.h"
#include <algorithm>
#include <cmath>

namespace team22 {
namespace {
using namespace drawing;
}

void ServiceRoute::drawVehicle() const {
    const auto p = pose_.position, forward = pose_.forward;
    const float wheelDegrees = glm::degrees(float(std::fmod(pose_.traveledMeters/RoutePath::wheelRadius, 6.283185307179586)));
    constexpr float wheelRadius = RoutePath::wheelRadius;
    glPushMatrix();
    glTranslatef(p.x, .034f, p.y);
    glRotatef(glm::degrees(std::atan2(forward.x, forward.y)), 0, 1, 0);
    constexpr Color paint{.88f,.76f,.43f}, trim{.14f,.22f,.24f}, glass{.34f,.51f,.57f};
    paving(0, .003f, 0, 1.52f, 3.16f, {.13f,.15f,.15f});
    block(0,.52f,0,1.53f,.48f,3.15f,paint);
    block(0,.94f,.46f,1.41f,.59f,1.34f,trim);
    block(0,1.02f,1.134f,1.20f,.30f,.032f,glass);
    block(0,1.29f,.46f,1.49f,.12f,1.42f,paint);
    block(0,.81f,-.89f,1.40f,.13f,.91f,trim);
    for (float side : {-1.f,1.f}) {
        block(side*.715f,1.02f,.46f,.024f,.30f,1.15f,glass);
        block(side*.51f,.61f,1.593f,.30f,.12f,.044f,{.97f,.92f,.65f});
        luminousPanel(side*.54f,.60f,-1.593f,.26f,.13f,.043f,
                      pose_.braking ? Color{1.f,.23f,.10f} : Color{.42f,.08f,.055f});
        for (float z : {-1.04f,1.04f}) {
            glPushMatrix();
            glTranslatef(side*.70f,wheelRadius,z);
            glRotatef(-side*90,0,0,1);
            glRotatef(side * wheelDegrees,0,1,0);
            color(trim);
            citylab::shapes::cylinder(wheelRadius,.18f,12);
            block(0,.185f,0,.33f,.027f,.061f,paint);
            glPopMatrix();
        }
    }
    glPopMatrix();
}

void ServiceRoute::drawQueueMarking() const {
    const auto p = path_.curves()[2][0], forward = tangent(path_.curves()[2],0);
    glPushMatrix();
    glTranslatef(p.x,.052f,p.y);
    glRotatef(glm::degrees(std::atan2(forward.x,forward.y)),0,1,0);
    constexpr Color paint{.96f,.72f,.28f};
    paving(0,0,2.05f,2.62f,.14f,paint);
    for (float x : {-1.25f,1.25f}) {
        for (float z : {-1.60f,-.58f,.44f,1.46f})
            paving(x,0,z,.11f,.62f,paint);
    }
    glPopMatrix();
}

void ServiceRoute::drawGuide() const {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT | GL_POINT_BIT);
    glDisable(GL_LIGHTING);
    glLineWidth(2);
    color({.1f,1.f,.72f});
    glBegin(GL_LINE_LOOP);
    for (const auto& c : path_.curves())
        for (int j = 0; j < RoutePath::samples; ++j) {
            const auto p = point(c, float(j)/RoutePath::samples);
            glVertex3f(p.x,.17f,p.y);
        }
    glEnd();
    color({1,.72f,.28f});
    glPointSize(6);
    for (const auto& c : path_.curves()) {
        glBegin(GL_LINE_STRIP);
        for (auto p : c) glVertex3f(p.x,.24f,p.y);
        glEnd();
        glBegin(GL_POINTS);
        for (auto p : c) glVertex3f(p.x,.30f,p.y);
        glEnd();
    }
    // Independent midpoint from the hand calculation in the report.
    glPushMatrix();
    glTranslatef(-27.5f,.34f,31.4375f);
    citylab::shapes::sphere(.23f,8,5);
    glPopMatrix();
    glPopAttrib();
}
}
