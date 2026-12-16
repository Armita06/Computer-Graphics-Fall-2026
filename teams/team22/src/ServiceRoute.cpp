#include "ServiceRoute.h"
#include "Drawing.h"
#include <algorithm>
#include <cmath>

namespace team22 {
namespace {
using namespace drawing;
constexpr float speedMetersPerSecond = 5.f;
constexpr float wheelRadius = .27f;

glm::vec2 point(const std::array<glm::vec2, 4>& c, float u) {
    const auto a = glm::mix(c[0], c[1], u);
    const auto b = glm::mix(c[1], c[2], u);
    const auto d = glm::mix(c[2], c[3], u);
    return glm::mix(glm::mix(a, b, u), glm::mix(b, d, u), u);
}

glm::vec2 tangent(const std::array<glm::vec2, 4>& c, float u) {
    const float v = 1 - u;
    return 3.f * (v*v*(c[1]-c[0]) + 2*u*v*(c[2]-c[1]) + u*u*(c[3]-c[2]));
}
}

ServiceRoute::ServiceRoute() {
    // Loop inside the open arrival apron, clear of the street opening.
    constexpr std::array<glm::vec2, pieces> knots{{
        {-29,34}, {-24,29.5f}, {-13,29.5f}, {-8,34}, {-13,39}, {-24,39}
    }};
    for (int i = 0; i < pieces; ++i) {
        const auto a = knots[(i + pieces - 1) % pieces], b = knots[i];
        const auto c = knots[(i + 1) % pieces], d = knots[(i + 2) % pieces];
        curves_[i] = {b, b + (c-a)/6.f, c - (d-b)/6.f, c};
        auto previous = b;
        for (int j = 1; j <= samples; ++j) {
            const auto next = point(curves_[i], float(j)/samples);
            const int index = i*samples + j;
            meters_[index] = meters_[index-1] + glm::length(next-previous);
            previous = next;
        }
    }
}

void ServiceRoute::drawVehicle(double seconds) const {
    constexpr float rampSeconds = 1.6f, waitSeconds = 3.f;
    constexpr float rampMeters = speedMetersPerSecond * rampSeconds / 2;
    const float queueMeters = meters_[2*samples];
    const float slowAt = (queueMeters-rampMeters) / speedMetersPerSecond;
    const float stopAt = slowAt + rampSeconds;
    const float leaveAt = stopAt + waitSeconds;
    const float cycle = meters_.back()/speedMetersPerSecond + rampSeconds + waitSeconds;
    const float time = float(std::fmod(seconds, cycle));
    float traveled;
    if (time < slowAt) {
        traveled = time * speedMetersPerSecond;
    } else if (time < stopAt) {
        const float u = (time-slowAt)/rampSeconds;
        traveled = queueMeters - rampMeters*(1-u)*(1-u);
    } else if (time < leaveAt) {
        traveled = queueMeters;
    } else if (time < leaveAt + rampSeconds) {
        const float u = (time-leaveAt)/rampSeconds;
        traveled = queueMeters + rampMeters*u*u;
    } else {
        traveled = queueMeters + rampMeters + (time-leaveAt-rampSeconds)*speedMetersPerSecond;
    }
    const double totalMeters = std::floor(seconds/cycle)*meters_.back() + traveled;
    const float wheelDegrees = glm::degrees(float(std::fmod(totalMeters/wheelRadius, 6.283185307179586)));
    traveled = std::min(traveled, std::nextafter(meters_.back(),0.f));
    const auto it = std::upper_bound(meters_.begin(), meters_.end(), traveled);
    const int j = int(it - meters_.begin()) - 1;
    const float fraction = (traveled-meters_[j]) / (meters_[j+1]-meters_[j]);
    const int i = j / samples;
    const float u = (j % samples + fraction)/samples;
    const auto p = point(curves_[i], u), forward = tangent(curves_[i], u);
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
    const auto p = curves_[2][0], forward = tangent(curves_[2],0);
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
    for (const auto& c : curves_)
        for (int j = 0; j < samples; ++j) {
            const auto p = point(c, float(j)/samples);
            glVertex3f(p.x,.17f,p.y);
        }
    glEnd();
    color({1,.72f,.28f});
    glPointSize(6);
    for (const auto& c : curves_) {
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
