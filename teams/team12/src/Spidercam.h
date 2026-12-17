#pragma once

#include "BezierPath.h"
#include "Geometry.h"

namespace team12 {

class Spidercam {
public:
    void init(const StadiumLayout& layout, glm::vec3 ballPosition);
    void update(double time, glm::vec3 ballPosition);
    void reset(glm::vec3 ballPosition) { update(0.0, ballPosition); }
    void draw(bool showCurve) const;

    float pathLength() const { return path_.length(); }
    const glm::mat4& lensFrame() const { return lensFrame_; }

private:
    void drawCurve() const;

    BezierPath path_;
    glm::vec3 position_{};
    glm::mat4 pitchToStadium_{1.0f};
    glm::mat4 lensFrame_{1.0f};
    glm::vec3 midpointMarker_{};
    std::array<glm::vec3, 4> anchors_{};
    float yaw_ = 0.0f;
    float scale_ = 1.0f;
    DisplayList bodyList_;
    DisplayList lensList_;
    DisplayList mountsList_;
    DisplayList curveList_;
};

}  // namespace team12
