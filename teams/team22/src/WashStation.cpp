#include "WashStation.h"
#include "Motion.h"
#include "Drawing.h"
#include "ServiceBuilding.h"
#include <algorithm>
#include <cmath>
#include <fstream>

namespace team22 {
namespace {
using namespace drawing;
constexpr float x = -17, z = -3;
constexpr float pi = 3.14159265358979323846f;
constexpr Color steel{.20f,.28f,.29f}, aqua{.08f,.52f,.49f}, cream{.93f,.90f,.77f};

void joint(float x, float y, float z) {
    glPushMatrix();
    glTranslatef(x,y,z);
    color(cream);
    citylab::shapes::sphere(.21f,8,4);
    glPopMatrix();
}

void arm(double seconds) {
    const float s = std::sin(float(std::fmod(seconds, 9.0)) * 2*pi/9);
    const float e = std::sin(float(std::fmod(seconds, 9.0)) * 2*pi/9 + .55f);
    glPushMatrix(); // Wash root -> shoulder -> elbow -> brush spindle.
    glTranslatef(-2.51f,2.79f,-1.0f);
    joint(0,0,0);
    glRotatef(16.f + 19.f*s,0,0,1);
    block(.91f,0,0,1.82f,.24f,.28f,aqua);
    glTranslatef(1.82f,0,0);
    joint(0,0,0);
    glRotatef(-32.f - 18.f*e,0,0,1);
    block(.69f,0,0,1.38f,.19f,.24f,aqua);
    glTranslatef(1.38f,0,0);
    joint(0,0,0);
    glRotatef(float(std::fmod(seconds*180,360.0)),0,1,0);
    block(0,-.52f,0,.19f,.95f,.19f,steel);
    for (int i = 0; i < 6; ++i) {
        glPushMatrix();
        glRotatef(30.f*i,0,1,0);
        block(0,-.68f,0,.76f,.64f,.08f,i%2 ? cream : aqua);
        glPopMatrix();
    }
    glPopMatrix();
}
}

void WashStation::build(citylab::Context& ctx) {
    std::ifstream input(ctx.assetPath("assets/wash-shutter.txt"));
    shutter_.load(input); // Invalid or absent file retains safe default keyframes.
    paving(x,.028f,z,6.6f,8.f,{.47f,.51f,.51f});
    for (float side : {-1.f,1.f}) {
        for (float row : {-3.4f,3.4f}) {
            block(x+side*2.7f,1.98f,z+row,.27f,3.96f,.32f,steel);
            ctx.addCollider({x+side*2.7f-.135f,0,z+row-.16f},
                            {x+side*2.7f+.135f,3.96f,z+row+.16f});
        }
        block(x+side*2.7f,3.99f,z,.30f,.24f,7.14f,aqua);
        paving(x+side*2.12f,.032f,z,.17f,7.85f,cream);
    }
    block(x,4.14f,z,5.75f,.15f,7.22f,steel);
    block(x,3.86f,z+3.46f,5.65f,.43f,.24f,aqua);
    drawWayfindingLabel(x-1.42f,3.81f,z+3.59f,"CAR WASH");
    block(x-2.51f,2.39f,z-1,.24f,.81f,.29f,steel);
    for (int i=0;i<5;++i)
        block(x,2.96f,z-2.4f+i*1.04f,4.08f,.08f,.08f,aqua);
    paving(x,.032f,z,1.3f,7.53f,{.26f,.39f,.39f});
}

void WashStation::reset() { spray_.reset(); }
void WashStation::update(float dt) { spray_.update(dt); }

void WashStation::draw(double seconds) const {
    glPushMatrix();
    glTranslatef(x,0,z);

    const float lift = shutter_.position(seconds);
    block(0,2.38f + .92f*lift,3.37f,4.46f,.75f,.12f,cream);
    for (int i=0;i<4;++i) {
        glPushMatrix();
        glTranslatef((i-1.5f)*1.1f,3.18f,-3.18f);
        glRotatef(23.f*std::sin(float(std::fmod(seconds,4.0))*pi/2 + i*pi/2),1,0,0);
        block(0,0,0,1.02f,.14f,.54f,aqua);
        glPopMatrix();
    }
    arm(seconds);
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glBegin(GL_TRIANGLES);
    glNormal3f(0,0,1);
    for (const auto& d : spray_.drops()) {
        const float u = d.age/d.life, r = .031f-.015f*u;
        const auto direction = glm::normalize(d.velocity);
        const auto side = glm::normalize(glm::cross(direction, glm::vec3{0,0,1}));
        const auto other = glm::cross(direction,side);
        const auto tip = d.p + direction * (r*2.7f);
        const auto tail = d.p - direction * r;
        color({.51f+.32f*u,.83f+.14f*u,1});
        // Two crossed streaks remain readable from either side of the wash.
        for (const auto across : {side, other}) {
            const auto a = tail - across*r, b = tail + across*r;
            glVertex3f(a.x,a.y,a.z);
            glVertex3f(b.x,b.y,b.z);
            glVertex3f(tip.x,tip.y,tip.z);
        }
    }
    glEnd();
    glPopAttrib();
    glPopMatrix();
}
}
