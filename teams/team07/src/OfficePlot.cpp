#include <array>

#include <citylab/CityLab.h>

#include "Geometry.h"
#include "Towers.h"

namespace team07 {
namespace {

void drawPlaza(const citylab::PlotInfo& plot) {
    const float halfDepth = plot.depth / 2.0f;
    drawPaving({0.0f, 0.0f, 0.0f}, {plot.width, plot.depth}, {0.29f, 0.37f, 0.28f});

    const float spineBack = -0.19f * plot.depth;
    drawPaving({0.0f, 0.02f, (halfDepth + spineBack) / 2.0f},
               {plot.gateWidth + 2.0f, halfDepth - spineBack}, {0.65f, 0.63f, 0.58f});
    drawPaving({0.0f, 0.03f, -0.085f * plot.depth},
               {0.44f * plot.width, 0.30f * plot.depth}, {0.72f, 0.70f, 0.64f});

    const float tilePitch = 2.4f;
    for (float z = halfDepth - tilePitch; z > 0.065f * plot.depth; z -= tilePitch) {
        drawPaving({0.0f, 0.024f, z}, {plot.gateWidth + 2.0f, 0.025f}, {0.53f, 0.50f, 0.45f});
    }
    for (const float x : {-plot.gateWidth / 2.0f, plot.gateWidth / 2.0f}) {
        drawPaving({x, 0.026f, (halfDepth + 0.065f * plot.depth) / 2.0f},
                   {0.18f, halfDepth - 0.065f * plot.depth}, {0.83f, 0.79f, 0.69f});
    }
}

}  // namespace

class OfficePlot final : public citylab::Zone {
public:
    void init(citylab::Context& ctx) override {
        const auto& plot = ctx.plot();
        towers_ = {{
            {{-0.135f * plot.width, 0.0f, -0.12f * plot.depth}, true},
            {{0.135f * plot.width, 0.0f, -0.03f * plot.depth}, false},
        }};
        for (const Tower& tower : towers_) {
            addTowerColliders(ctx, tower);
        }
    }

    void draw(const citylab::Context& ctx) const override {
        drawPlaza(ctx.plot());
        for (const Tower& tower : towers_) {
            drawTower(tower);
        }
    }

private:
    std::array<Tower, 2> towers_{};
};

}  // namespace team07

CITYLAB_REGISTER_ZONE(team07::OfficePlot);
