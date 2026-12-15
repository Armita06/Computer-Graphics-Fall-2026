#include <citylab/CityLab.h>
#include "AnimatedFacilities.h"
#include "AnimatedFlags.h"
#include "Architecture.h"
#include "BroadcastCamera.h"
#include "Facilities.h"
#include "Geometry.h"
#include "Interior.h"
#include "Landscape.h"
#include "MatchAnimation.h"
#include "Particles.h"
#include "Pitch.h"
#include "Roof.h"
#include "Seating.h"
#include "Spidercam.h"

namespace team12 {
namespace {

void enablePitchSpotlight(glm::vec3 position, float nightLight) {
    const GLfloat location[] = {position.x, position.y, position.z, 1.0f};
    const auto aim = glm::normalize(-position);
    const GLfloat direction[] = {aim.x, aim.y, aim.z};
    const GLfloat color[] = {1.55f * nightLight, 1.55f * nightLight, 1.48f * nightLight, 1.0f};
    const GLfloat ambient[] = {0.09f * nightLight, 0.09f * nightLight, 0.09f * nightLight, 1.0f};
    glLightfv(GL_LIGHT1, GL_POSITION, location);
    glLightfv(GL_LIGHT1, GL_SPOT_DIRECTION, direction);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, color);
    glLightfv(GL_LIGHT1, GL_AMBIENT, ambient);
    glLightf(GL_LIGHT1, GL_SPOT_CUTOFF, 70.0f);
    glLightf(GL_LIGHT1, GL_SPOT_EXPONENT, 0.65f);
    glEnable(GL_LIGHT1);
}

}  // namespace

class StadiumZone final : public citylab::Zone {
public:
    void init(citylab::Context& ctx) override {
        layout_ = makeStadiumLayout(ctx.plot());
        pitch_ = makePitch(layout_);
        shell_ = makeStadiumShell(layout_, ctx);
        roof_ = makeStadiumRoof(layout_);
        interior_ = makeStadiumInterior(layout_);
        bowl_ = makeSeatingBowl(layout_, ctx);
        grounds_ = makeGrounds(layout_, ctx);
        facilities_ = makeFacilities(layout_, ctx);
        animatedFacilities_.init(ctx, layout_);
        crane_.init(layout_);
        spidercam_.init(layout_);
        flags_.init(layout_);
        match_.init(layout_, pitch_);
        fountain_.init(layout_, ctx);
        floodlight_ = {0.0f, layout_.roofHeight - 3.0f, layout_.innerSize.y * 0.45f};

        groundsList_.compile([&] { drawGrounds(); });
        facadeLists_.compile(shell_);
        roofList_.compile([&] { drawStadiumRoof(roof_); });
        roofSignLists_.compile(roof_);
        bowlList_.compile([&] { drawSeatingBowl(bowl_); });
        interiorList_.compile([&] { drawInterior(); });
        pitchList_.compile([&] { drawPitch(layout_, pitch_); });
        reset();
    }

    void update(const citylab::Frame& frame) override {
        animatedFacilities_.update(frame, commands_.shutter, commands_.admit, commands_.vehicle);
        crane_.update(frame.time);
        spidercam_.update(frame.time);
        flags_.update(frame.time);
        const bool goal = match_.update(frame.dt, commands_.shot);
        fountain_.update(frame.dt, goal);
        if (commands_.curve) showCurve_ = !showCurve_;
        commands_ = {};
    }

    void reset() override {
        commands_ = {};
        showCurve_ = false;
        animatedFacilities_.reset();
        crane_.reset();
        spidercam_.reset();
        flags_.reset();
        match_.reset();
        fountain_.reset();
    }

    void onKey(int key) override {
        switch (key) {
            case 't': commands_.shutter = !commands_.shutter; break;
            case 'p': commands_.curve = !commands_.curve; break;
            case 'g': commands_.admit = true; break;
            case 'b': commands_.shot = true; break;
            case 'm': commands_.vehicle = true; break;
        }
    }

    void draw(const citylab::Context& ctx) const override {
        groundsList_.draw([&] { drawGrounds(); });
        animatedFacilities_.draw(layout_);
        flags_.draw();
        fountain_.draw(ctx.frame().cameraPosition);

        const ScopedMatrix stadiumFrame;
        const auto& center = layout_.stadiumCenter;
        glTranslatef(center.x, center.y, center.z);
        glRotatef(layout_.stadiumYawDegrees, 0.0f, 1.0f, 0.0f);
        const float nightLight = 1.0f - glm::smoothstep(0.04f, 0.26f, ctx.frame().daylight);
        facadeLists_.draw(shell_, nightLight);
        roofList_.draw([&] { drawStadiumRoof(roof_); });
        roofSignLists_.draw(roof_, nightLight);
        bowlList_.draw([&] { drawSeatingBowl(bowl_); });
        interiorList_.draw([&] { drawInterior(); });
        crane_.draw();
        spidercam_.draw(showCurve_);
        // The pitch and match demonstration share the field spotlight.
        if (nightLight > 0.0f) {
            enablePitchSpotlight(floodlight_, nightLight);
        }
        pitchList_.draw([&] { drawPitch(layout_, pitch_); });
        match_.draw(layout_, pitch_);
    }

private:
    struct Commands {
        bool shutter = false;
        bool curve = false;
        bool admit = false;
        bool shot = false;
        bool vehicle = false;
    };

    void drawGrounds() const {
        drawLandscape(layout_, grounds_);
        drawFacilities(layout_, facilities_);
    }

    void drawInterior() const {
        drawStadiumInterior(interior_);
        drawPlayerTunnel(layout_);
    }

    StadiumLayout layout_{};
    PitchScene pitch_;
    StadiumShell shell_;
    StadiumRoof roof_;
    StadiumInterior interior_;
    SeatingBowl bowl_;
    StadiumGrounds grounds_;
    StadiumFacilities facilities_{};
    AnimatedFacilities animatedFacilities_;
    BroadcastCamera crane_;
    Spidercam spidercam_;
    AnimatedFlags flags_;
    MatchAnimation match_;
    ParticleFountain fountain_;
    Commands commands_;
    bool showCurve_ = false;
    glm::vec3 floodlight_{};
    DisplayList groundsList_;
    ArchitectureLists facadeLists_;
    DisplayList roofList_;
    RoofSignLists roofSignLists_;
    DisplayList bowlList_;
    DisplayList interiorList_;
    DisplayList pitchList_;
};

}  // namespace team12

CITYLAB_REGISTER_ZONE(team12::StadiumZone);
