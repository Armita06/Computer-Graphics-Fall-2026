#pragma once
#include <array>
#include <cmath>

namespace team22 {
struct WashPose {
    static constexpr float pi = 3.14159265358979323846f;
    static constexpr float armPeriodSeconds = 9.f, fanPeriodSeconds = 4.f;
    static constexpr float brushDegreesPerSecond = 180.f;
    float shoulder = 16, elbow = -32, brush = 0, lift = 0;
    std::array<float, 4> fans{};
    static WashPose at(double seconds, float lift) {
        WashPose p;
        const float phase = float(std::fmod(seconds,armPeriodSeconds))*2*pi/armPeriodSeconds;
        p.shoulder = 16.f + 19.f*std::sin(phase);
        p.elbow = -32.f - 18.f*std::sin(phase + .55f);
        p.brush = float(std::fmod(seconds*brushDegreesPerSecond,360.0));
        p.lift = lift;
        const float fanPhase = float(std::fmod(seconds,fanPeriodSeconds))*2*pi/fanPeriodSeconds;
        for (int i=0;i<4;++i)
            p.fans[i] = 23.f*std::sin(fanPhase + i*pi/2);
        return p;
    }
};
}
