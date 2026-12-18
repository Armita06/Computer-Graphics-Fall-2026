// team14 - Swimming Pool (plot SP-6): the team14 Aquatic Centre.
//
//     python3 tools/citylab.py run team14
//     python3 tools/citylab.py check team14

#include <algorithm>

#include <citylab/CityLab.h>

#include "Layout.h"
#include "Palette.h"
#include "ParticleSystem.h"
#include "Scene.h"
#include "Structures.h"

namespace team14 {

using namespace citylab;

namespace {

// The kiosk awning's front-right lower corner, worked out by hand in the
// report (README, "Math in code"): M * (2.5, 0, 0.8, 1) in plot coordinates.
constexpr glm::vec3 kHandComputedVertex{15.151f, 1.903f, 3.147f};
constexpr float kMarkerRadius = 0.08f;

}  // namespace

class PoolZone : public Zone {
public:
    void init(Context& ctx) override {
        site_ = buildLayout(ctx.plot());

        staticScene_ = glGenLists(1);
        glNewList(staticScene_, GL_COMPILE);
        drawStaticScene(site_);
        glEndList();

        addSiteColliders(ctx, site_);

        EmitterConfig fountainCfg;
        fountainCfg.poolSize = 160;
        fountainCfg.origin = site_.fountain.position + glm::vec3{0.0f, 2.2f, 0.0f};
        fountainCfg.direction = glm::vec3{0.0f, 1.0f, 0.0f};
        fountainCfg.coneHalfAngleRad = 0.42f;
        fountainCfg.minSpeed = 4.2f;
        fountainCfg.maxSpeed = 6.2f;
        fountainCfg.minLife = 1.0f;
        fountainCfg.maxLife = 1.5f;
        fountainCfg.startSize = 0.11f;
        fountainCfg.endSize = 0.04f;
        fountainCfg.floorY = 0.50f;
        fountainCfg.continuous = true;
        fountainCfg.seed = 1401u;
        fountainParticles_.init(fountainCfg);

        EmitterConfig splashCfg;
        splashCfg.poolSize = 60;
        splashCfg.origin = glm::vec3{34.4f, 4.4f, 9.0f};
        splashCfg.direction = glm::normalize(glm::vec3{-0.55f, -0.84f, 0.0f});
        splashCfg.coneHalfAngleRad = 0.55f;
        splashCfg.minSpeed = 2.0f;
        splashCfg.maxSpeed = 4.2f;
        splashCfg.minLife = 0.7f;
        splashCfg.maxLife = 1.2f;
        splashCfg.startSize = 0.14f;
        splashCfg.endSize = 0.05f;
        splashCfg.floorY = -0.25f;
        splashCfg.continuous = false;
        splashCfg.seed = 1402u;
        splashParticles_.init(splashCfg);

        ctx.log("aquatic centre ready on plot " + ctx.plot().id);
    }

    void update(const Frame& frame) override {
        const float dt = std::min(frame.dt, 0.05f);
        animTime_ = static_cast<float>(frame.time);
        fountainParticles_.update(dt, true);
        splashParticles_.update(dt, false);
    }

    void draw(const Context&) const override {
        if (useDisplayList_)
            glCallList(staticScene_);
        else
            drawStaticScene(site_);

        drawKioskAwning(site_, swapOrder_);
        drawLockerDoor(site_, -70.0f);
        drawDivingFlag(site_, animTime_);
        fountainParticles_.draw();
        splashParticles_.draw();
        if (showMarker_) {
            glPushMatrix();
            glTranslatef(kHandComputedVertex.x, kHandComputedVertex.y, kHandComputedVertex.z);
            setColor(palette::kMarker);
            shapes::sphere(kMarkerRadius, 10, 6);
            glPopMatrix();
        }
    }

    void reset() override {
        showMarker_ = false;
        swapOrder_ = false;
        useDisplayList_ = true;
        animTime_ = 0.0f;
        fountainParticles_.reset();
        splashParticles_.reset();
    }

    void onKey(int key) override {
        if (key == 'm') showMarker_ = !showMarker_;          // the hand-computed vertex marker
        if (key == 'o') swapOrder_ = !swapOrder_;            // the transform-order experiment
        if (key == 'l') useDisplayList_ = !useDisplayList_;  // display list on/off, for F3 timing
    }

private:
    SiteLayout site_;
    GLuint staticScene_ = 0;
    bool showMarker_ = false;
    bool swapOrder_ = false;
    bool useDisplayList_ = true;
    float animTime_ = 0.0f;
    ParticleSystem fountainParticles_;
    ParticleSystem splashParticles_;
};

}  // namespace team14

CITYLAB_REGISTER_ZONE(team14::PoolZone);
