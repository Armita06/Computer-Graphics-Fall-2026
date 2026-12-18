#pragma once

#include <vector>

#include <citylab/CityLab.h>

namespace team14 {

struct CubicBezier {
    glm::vec3 p0{0.0f}, p1{0.0f}, p2{0.0f}, p3{0.0f};

    glm::vec3 evalDeCasteljau(float t) const;
    glm::vec3 evalDerivative(float t) const;
};

struct PathSample {
    glm::vec3 position{0.0f};
    glm::vec3 tangent{0.0f, 0.0f, 1.0f};
};

// Converts Catmull-Rom waypoints to C1-continuous cubic Bezier segments.
std::vector<CubicBezier> catmullRomToBezier(const std::vector<glm::vec3>& waypoints, bool closed);

class BezierPath {
public:
    void build(const std::vector<glm::vec3>& waypoints, bool closed);

    // Uniform-t sampling across all segments: u in [0, 1).
    PathSample sampleUniform(float u) const;
    glm::vec3 segmentPoint(size_t segIndex, float t) const;

    const std::vector<CubicBezier>& segments() const { return segments_; }
    void drawDebug(bool showPath) const;

private:
    std::vector<CubicBezier> segments_;
    bool closed_ = true;
};

}  // namespace team14
