#pragma once

#include "BezierPath.h"
#include "Geometry.h"

namespace team12 {

class Spidercam {
public:
    void init(const StadiumLayout& layout);
    void update(double time);
    void reset() { update(0.0); }
    void draw(bool showCurve) const;

    float pathLength() const { return path_.length(); }

private:
    void drawCurve() const;

    BezierPath path_;
    glm::vec3 position_{};
    glm::vec3 midpointMarker_{};
    std::array<glm::vec3, 4> anchors_{};
    float yaw_ = 0.0f;
    float scale_ = 1.0f;
    DisplayList bodyList_;
    DisplayList mountsList_;
    DisplayList curveList_;
};

}  // namespace team12
