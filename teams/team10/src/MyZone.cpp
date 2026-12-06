#include <citylab/CityLab.h>

namespace team10 {

using namespace citylab;

namespace {
constexpr float kGroundY = 0.01f;
constexpr float kDirtRoadY = 0.02f;
constexpr float kDirtRoadWidth = 7.0f;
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
    void drawDirtRoadOnly(const PlotInfo& plot) const {
        // Base ground plane
        glColor3f(0.36f, 0.50f, 0.24f);
        glPushMatrix();
        glTranslatef(0.0f, kGroundY, 0.0f);
        shapes::plane(plot.width, plot.depth);
        glPopMatrix();

        // Centered dirt road
        glColor3f(0.58f, 0.44f, 0.29f);
        glPushMatrix();
        glTranslatef(0.0f, kDirtRoadY, 0.0f);
        shapes::plane(kDirtRoadWidth, plot.depth);
        glPopMatrix();
    }

    GLuint scenery_ = 0;
};

}  // namespace team10

CITYLAB_REGISTER_ZONE(team10::MyZone);
