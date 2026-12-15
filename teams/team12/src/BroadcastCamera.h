#pragma once

#include "Geometry.h"

namespace team12 {

class BroadcastCamera {
public:
    void init(const StadiumLayout& layout);
    void update(double time);
    void reset() { update(0.0); }
    void draw() const;

private:
    glm::vec3 origin_{};
    float scale_ = 1.0f;
    float turretYaw_ = 0.0f;
    float boomLift_ = 0.0f;
    float headPan_ = 0.0f;
    DisplayList baseList_;
    DisplayList turretList_;
    DisplayList boomList_;
    DisplayList headList_;
};

}  // namespace team12
