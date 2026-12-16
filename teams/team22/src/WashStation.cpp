#include "WashStation.h"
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
constexpr float dtStep = 1.f/120;
constexpr glm::vec3 gravity{0,-9.81f,0}, wind{.85f,0,.24f};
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
    glTranslatef(-2.51f,3.02f,-1.0f);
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

float eased(float u) {
    const float t = std::clamp(u,0.f,1.f);
    return t*t*(3-2*t);
}

void WashStation::build(citylab::Context& ctx) {
    std::ifstream input(ctx.assetPath("assets/wash-shutter.txt"));
    auto candidate = shutter_;
    bool valid = true;
    for (auto& key : candidate)
        valid = valid && bool(input >> key.x >> key.y) &&
                std::isfinite(key.x) && key.y >= 0 && key.y <= 1;
    for (std::size_t i = 1; i < candidate.size(); ++i)
        valid = valid && candidate[i].x - candidate[i-1].x >= 1.f;
    if (valid && candidate.front().x == 0 && candidate.front().y == candidate.back().y)
        shutter_ = candidate;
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
    block(x-2.51f,2.50f,z-1,.24f,1.05f,.29f,steel);
    for (int i=0;i<5;++i)
        block(x,2.96f,z-2.4f+i*1.04f,4.08f,.08f,.08f,aqua);
    paving(x,.032f,z,1.3f,7.53f,{.26f,.39f,.39f});
}

void WashStation::emit(Drop& d) {
    const auto sample = [this](float a,float b) {
        return std::uniform_real_distribution<float>(a,b)(random_);
    };
    const float angle = sample(-.46f,.46f), speed = sample(1.25f,2.8f);
    d = {{sample(-1.85f,1.85f),2.88f,sample(-2.8f,1.8f)},
         {speed*std::sin(angle),-speed*std::cos(angle),sample(-.58f,.58f)},
         0,sample(.43f,.52f)};
}

void WashStation::step(float dt) {
    for (auto& d : drops_) {
        d.p += d.velocity*dt; // Forward Euler: use the velocity at the beginning of the step.
        d.velocity += (gravity+wind)*dt;
        d.age += dt;
        if (d.age >= d.life) emit(d);
    }
}

void WashStation::reset() {
    random_.seed(2202);
    backlog_ = 0;
    for (auto& d : drops_) emit(d);
    for (int i=0;i<89;++i) step(dtStep);
}

void WashStation::update(float dt) {
    backlog_ += dt;
    while (backlog_ >= dtStep) {
        step(dtStep);
        backlog_ -= dtStep;
    }
}

float WashStation::shutterPosition(double seconds) const {
    const float cycle = float(std::fmod(seconds, shutter_.back().x));
    const auto next = std::upper_bound(shutter_.begin(), shutter_.end(), cycle,
        [](float t, glm::vec2 key) { return t < key.x; });
    if (next == shutter_.end()) return shutter_.back().y;
    const auto a = *(next-1), b = *next;
    return glm::mix(a.y,b.y,eased((cycle-a.x)/(b.x-a.x)));
}

void WashStation::draw(double seconds) const {
    glPushMatrix();
    glTranslatef(x,0,z);

    const float lift = shutterPosition(seconds);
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
    for (const auto& d : drops_) {
        const float u = d.age/d.life, r = .031f-.015f*u;
        color({.51f+.32f*u,.83f+.14f*u,1});
        glVertex3f(d.p.x-r,d.p.y-r,d.p.z);
        glVertex3f(d.p.x+r,d.p.y-r,d.p.z);
        glVertex3f(d.p.x,d.p.y+2*r,d.p.z);
    }
    glEnd();
    glPopAttrib();
    glPopMatrix();
}
}
