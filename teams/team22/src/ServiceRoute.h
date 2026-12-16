#pragma once
#include <array>
#include <glm/glm.hpp>

namespace team22 {
class ServiceRoute {
public:
    ServiceRoute();
    void drawVehicle(double seconds) const;
    void drawGuide() const;
    void drawQueueMarking() const;
private:
    static constexpr int pieces = 6;
    static constexpr int samples = 48;
    using Cubic = std::array<glm::vec2, 4>;
    std::array<Cubic, pieces> curves_{};
    std::array<float, pieces * samples + 1> meters_{};
};
}
