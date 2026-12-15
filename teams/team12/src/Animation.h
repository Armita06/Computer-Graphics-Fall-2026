#pragma once

namespace team12 {

float smoothUnit(float progress);

class EasedAngle {
public:
    void toggle(float openAngle);
    void update(float dt);
    float value() const { return value_; }

private:
    float start_ = 0.0f;
    float target_ = 0.0f;
    float value_ = 0.0f;
    float progress_ = 1.0f;
};

}  // namespace team12
