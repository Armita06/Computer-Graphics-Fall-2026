#include <citylab/CityLab.h>
#include <cmath>
#include <cstdint>

namespace team10 {

using namespace citylab;

namespace {
constexpr float kGroundY = 0.01f;
constexpr float kDirtRoadY = 0.02f;
constexpr float kDirtRoadWidth = 7.0f;
constexpr int kPebbleCount = 3000;

struct RgbColor {
    float r;
    float g;
    float b;
};

constexpr RgbColor kPebblePalette[4] = {
    {0.46f, 0.34f, 0.22f},
    {0.52f, 0.48f, 0.42f},
    {0.38f, 0.29f, 0.20f},
    {0.64f, 0.56f, 0.44f},
};

float hash01(uint32_t seed) {
    seed ^= seed >> 16;
    seed *= 0x7feb352dU;
    seed ^= seed >> 15;
    seed *= 0x846ca68bU;
    seed ^= seed >> 16;
    return static_cast<float>(seed & 0x00FFFFFFU) / static_cast<float>(0x01000000U);
}
}  // namespace

class MyZone : public Zone {
public:
    void init(Context& ctx) override {
        scenery_ = glGenLists(1);
        glNewList(scenery_, GL_COMPILE);
        drawDirtRoadOnly(ctx.plot());
        glEndList();

        ctx.log("hello from " + ctx.teamId() + " on plot " + ctx.plot().id);
    }

    void update(const Frame& /*frame*/) override {}

    void draw(const Context&) const override { glCallList(scenery_); }

    void reset() override {}

private:
    void drawSmallPebbles(const PlotInfo& plot) const {
        const float maxOffsetX = kDirtRoadWidth * 0.5f - 0.35f;
        const float halfDepth = plot.depth * 0.5f - 1.5f;

        for (int i = 0; i < kPebbleCount; ++i) {
            const uint32_t base = static_cast<uint32_t>(i) * 747796405U + 2891336453U;
            const float rx = hash01(base + 1U);
            const float rz = hash01(base + 2U);
            const float rs = hash01(base + 3U);
            const float ry = hash01(base + 4U);

            const float px = (rx * 2.0f - 1.0f) * maxOffsetX;
            const float pz = (rz * 2.0f - 1.0f) * halfDepth;

            const float radius = 0.08f + rs * 0.12f;
            const float flattenY = 0.25f + ry * 0.20f;
            const float yawDeg = hash01(base + 5U) * 360.0f;

            const RgbColor& col = kPebblePalette[i % 4];
            glColor3f(col.r, col.g, col.b);

            glPushMatrix();
            glTranslatef(px, kDirtRoadY + radius * flattenY * 0.45f, pz);
            glRotatef(yawDeg, 0.0f, 1.0f, 0.0f);
            glScalef(1.15f, flattenY, 0.85f);
            shapes::sphere(radius, 6, 4);
            glPopMatrix();
        }
    }

    void drawDirtRoadOnly(const PlotInfo& plot) const {
        // Darker green ground plane
        glColor3f(0.14f, 0.30f, 0.10f);
        glPushMatrix();
        glTranslatef(0.0f, kGroundY, 0.0f);
        shapes::plane(plot.width, plot.depth);
        glPopMatrix();

        // Grayish-brown centered dirt road
        glColor3f(0.46f, 0.35f, 0.27f);
        glPushMatrix();
        glTranslatef(0.0f, kDirtRoadY, 0.0f);
        shapes::plane(kDirtRoadWidth, plot.depth);
        glPopMatrix();

        drawSmallPebbles(plot);
    }

    GLuint scenery_ = 0;
};

}  // namespace team10

CITYLAB_REGISTER_ZONE(team10::MyZone);
