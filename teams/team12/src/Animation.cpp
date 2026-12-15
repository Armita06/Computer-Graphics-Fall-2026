#include "Animation.h"

#include <algorithm>

namespace team12 {

float smoothUnit(float progress) {
    const float u = std::clamp(progress, 0.0f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
}

void EasedAngle::toggle(float openAngle) {
    start_ = value_;
    target_ = target_ == 0.0f ? openAngle : 0.0f;
    progress_ = 0.0f;
}

void EasedAngle::update(float dt) {
    constexpr float transitionSeconds = 2.0f;
    progress_ = std::min(progress_ + dt / transitionSeconds, 1.0f);
    value_ = start_ + (target_ - start_) * smoothUnit(progress_);
}

}  // namespace team12
