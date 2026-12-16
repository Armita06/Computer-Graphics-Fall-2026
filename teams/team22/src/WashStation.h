#pragma once
#include <array>
#include <random>
#include <citylab/CityLab.h>

namespace team22 {
class WashStation {
public:
    void build(citylab::Context& ctx) const;
    void reset();
    void update(float dt);
    void draw(double seconds) const;
private:
    struct Drop { glm::vec3 p, velocity; float age, life; };
    static constexpr int dropCount = 144;
    std::array<Drop, dropCount> drops_{};
    std::mt19937 random_{};
    float backlog_ = 0;
    void emit(Drop& drop);
    void step(float dt);
};
float eased(float u);
}
