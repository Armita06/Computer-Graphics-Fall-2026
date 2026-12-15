#pragma once

#include "Animation.h"
#include "Geometry.h"

namespace team12 {

class AnimatedFacilities {
public:
    void reset();
    void update(const citylab::Frame& frame, bool toggleShutter);
    void draw(const StadiumLayout& layout) const;

private:
    EasedAngle shutter_;
};

}  // namespace team12
