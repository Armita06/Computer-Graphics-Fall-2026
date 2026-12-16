#pragma once
#include <array>
#include <random>
#include <citylab/CityLab.h>

namespace team22 {
class WashStation {
public:
    void build(citylab::Context& ctx);
    void reset();
    void update(float dt);
    void draw(double seconds) const;
private:
    struct Drop { glm::vec3 p, velocity; float age, life; };
    static constexpr int dropCount = 144;
    std::array<Drop, dropCount> drops_{};
    std::mt19937 random_{};
    float backlog_ = 0;
    std::array<glm::vec2, 5> shutter_{{{0,0},{2.5f,1},{8,1},{10.5f,0},{12,0}}};
    float shutterPosition(double seconds) const;
    void emit(Drop& drop);
    void step(float dt);
};
float eased(float u);
}
