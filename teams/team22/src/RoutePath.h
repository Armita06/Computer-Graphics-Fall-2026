#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>

namespace team22 {
struct RoutePose {
    glm::vec2 position{}, forward{0,1};
    double traveledMeters = 0;
    bool stopped = false;
    float speed = 0;
    bool braking = false;
};

class RoutePath {
public:
    static constexpr int pieces = 6;
    static constexpr int samples = 96;
    static constexpr float speedMetersPerSecond = 5.f;
    static constexpr float wheelRadius = .27f;
    using Cubic = std::array<glm::vec2, 4>;
    RoutePath();
    RoutePose pose(double seconds) const;
    float length() const { return meters_.back(); }
    static constexpr float rampSeconds = 1.6f, waitSeconds = 3.f;
    double cycleSeconds() const {
        return double(length())/speedMetersPerSecond + rampSeconds + waitSeconds;
    }
    const auto& curves() const { return curves_; }
private:
    std::array<Cubic, pieces> curves_{};
    std::array<float, pieces*samples+1> meters_{};
};


inline glm::vec2 point(const std::array<glm::vec2, 4>& c, float u) {
    const auto a = glm::mix(c[0], c[1], u);
    const auto b = glm::mix(c[1], c[2], u);
    const auto d = glm::mix(c[2], c[3], u);
    return glm::mix(glm::mix(a, b, u), glm::mix(b, d, u), u);
}

inline glm::vec2 tangent(const std::array<glm::vec2, 4>& c, float u) {
    const float v = 1 - u;
    return 3.f * (v*v*(c[1]-c[0]) + 2*u*v*(c[2]-c[1]) + u*u*(c[3]-c[2]));
}

inline RoutePath::RoutePath() {
    // Loop inside the open arrival apron, clear of the street opening.
    constexpr std::array<glm::vec2, pieces> knots{{
        {-29,34}, {-24,29.5f}, {-13,29.5f}, {-8,34}, {-13,39}, {-24,39}
    }};
    for (int i = 0; i < pieces; ++i) {
        const auto a = knots[(i + pieces - 1) % pieces], b = knots[i];
        const auto c = knots[(i + 1) % pieces], d = knots[(i + 2) % pieces];
        curves_[i] = {b, b + (c-a)/6.f, c - (d-b)/6.f, c};
        auto previous = b;
        for (int j = 1; j <= samples; ++j) {
            const auto next = point(curves_[i], float(j)/samples);
            const int index = i*samples + j;
            meters_[index] = meters_[index-1] + glm::length(next-previous);
            previous = next;
        }
    }
}

inline RoutePose RoutePath::pose(double seconds) const {
    constexpr float rampMeters = speedMetersPerSecond * rampSeconds / 2;
    const float queueMeters = meters_[2*samples];
    const float slowAt = (queueMeters-rampMeters) / speedMetersPerSecond;
    const float stopAt = slowAt + rampSeconds;
    const float leaveAt = stopAt + waitSeconds;
    const double cycle = cycleSeconds();
    seconds = std::isfinite(seconds) ? std::max(0.0, seconds) : 0.0;
    const float time = float(std::fmod(seconds, cycle));
    float traveled, speed = speedMetersPerSecond;
    bool braking = false;
    if (time < slowAt) {
        traveled = time * speedMetersPerSecond;
    } else if (time < stopAt) {
        const float u = (time-slowAt)/rampSeconds;
        traveled = queueMeters - rampMeters*(1-u)*(1-u);
        speed *= (1-u);
        braking = true;
    } else if (time < leaveAt) {
        traveled = queueMeters;
        speed = 0;
        braking = true;
    } else if (time < leaveAt + rampSeconds) {
        const float u = (time-leaveAt)/rampSeconds;
        traveled = queueMeters + rampMeters*u*u;
        speed *= u;
    } else {
        traveled = queueMeters + rampMeters + (time-leaveAt-rampSeconds)*speedMetersPerSecond;
    }
    const double totalMeters = std::floor(seconds/cycle)*meters_.back() + traveled;

    traveled = std::clamp(traveled, 0.f, std::nextafter(meters_.back(),0.f));
    const auto it = std::upper_bound(meters_.begin(), meters_.end(), traveled);
    const int j = int(it - meters_.begin()) - 1;
    const float fraction = (traveled-meters_[j]) / (meters_[j+1]-meters_[j]);
    const int i = j / samples;
    const float u = (j % samples + fraction)/samples;
    return {point(curves_[i], u), tangent(curves_[i], u), totalMeters,
            time >= stopAt && time < leaveAt, speed, braking};
}
}
