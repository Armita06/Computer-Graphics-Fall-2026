#include "AnimatedProps.h"

#include "Palette.h"
#include "Primitives.h"

namespace team14 {

using namespace citylab;

namespace {

constexpr glm::vec3 kCraneRootPos{12.0f, 0.0f, 28.0f};
constexpr float kCraneBaseYawDeg = 75.0f;
constexpr float kPedestalHeight = 2.2f;
constexpr float kTurretPivotY = 0.45f;
constexpr float kBoomLength = 3.8f;

}  // namespace

void drawDiveCamCrane(const CraneState& state) {
    glPushMatrix();
    // Level 0 (Root): fixed deck pedestal.
    glTranslatef(kCraneRootPos.x, kCraneRootPos.y, kCraneRootPos.z);
    glRotatef(kCraneBaseYawDeg, 0.0f, 1.0f, 0.0f);

    setColor(palette::kFrame);
    block(1.3f, 0.25f, 1.3f);
    glPushMatrix();
    glTranslatef(0.0f, 0.25f, 0.0f);
    setColor(palette::kSteel);
    shapes::cylinder(0.24f, kPedestalHeight - 0.25f, 10);
    glPopMatrix();

    // Level 1 (Joint 1): rotating turret pan about +y.
    glPushMatrix();
    glTranslatef(0.0f, kPedestalHeight, 0.0f);
    glRotatef(state.panDeg, 0.0f, 1.0f, 0.0f);

    setColor(palette::kAccentBlue);
    block(0.65f, 0.45f, 0.65f);
    setColor(palette::kSteel);
    blockAt({0.0f, 0.35f, 0.0f}, 0.22f, 0.35f, 0.28f);

    // Level 2 (Joint 2): main jib boom pitching about local +x.
    glPushMatrix();
    glTranslatef(0.0f, kTurretPivotY, 0.0f);
    glRotatef(state.boomPitchDeg, 1.0f, 0.0f, 0.0f);

    // Counterweight behind the pivot (-z) and main boom extending forward (+z).
    setColor(palette::kFrame);
    blockAt({0.0f, -0.10f, -0.85f}, 0.42f, 0.28f, 0.55f);
    setColor(palette::kSteel);
    blockAt({0.0f, -0.06f, 1.4f}, 0.14f, 0.14f, kBoomLength + 1.0f);
    setColor(palette::kAccentTeal);
    blockAt({0.0f, 0.08f, 1.85f}, 0.08f, 0.06f, kBoomLength - 0.4f);

    // Level 3 (Joint 3): broadcast camera head gimbal at the boom tip.
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, kBoomLength);
    glRotatef(state.headPitchDeg, 1.0f, 0.0f, 0.0f);

    setColor(palette::kFrame);
    blockAt({0.0f, -0.18f, 0.0f}, 0.26f, 0.22f, 0.26f);
    setColor(palette::kWhiteWall);
    blockAt({0.0f, -0.20f, 0.18f}, 0.28f, 0.24f, 0.44f);
    setColor(palette::kDarkOpening);
    blockAt({0.0f, -0.16f, 0.44f}, 0.12f, 0.12f, 0.14f);  // lens
    setColor(palette::kCanvasRed);
    blockAt({0.0f, 0.04f, 0.18f}, 0.06f, 0.06f, 0.06f);   // tally light

    glPopMatrix();  // Joint 3
    glPopMatrix();  // Joint 2
    glPopMatrix();  // Joint 1
    glPopMatrix();  // Root
}

void drawPatrolDrone(const DroneState& state) {
    glPushMatrix();
    glTranslatef(state.position.x, state.position.y, state.position.z);
    glRotatef(state.yawDeg, 0.0f, 1.0f, 0.0f);
    glRotatef(state.pitchDeg, 1.0f, 0.0f, 0.0f);
    glRotatef(state.rollDeg, 0.0f, 0.0f, 1.0f);

    // Central fuselage (+z is forward).
    setColor(palette::kWhiteWall);
    block(0.65f, 0.22f, 0.90f);
    setColor(palette::kAccentTeal);
    blockAt({0.0f, 0.22f, 0.05f}, 0.45f, 0.12f, 0.65f);
    setColor(palette::kCanvasRed);  // forward nose indicator
    blockAt({0.0f, 0.06f, 0.48f}, 0.22f, 0.10f, 0.10f);
    setColor(palette::kDarkOpening);  // underbelly camera pod
    blockAt({0.0f, -0.18f, 0.20f}, 0.20f, 0.18f, 0.22f);

    // Four diagonal arms and spinning rotors.
    const float angles[4] = {45.0f, 135.0f, -135.0f, -45.0f};
    for (int i = 0; i < 4; ++i) {
        glPushMatrix();
        glRotatef(angles[i], 0.0f, 1.0f, 0.0f);
        setColor(palette::kFrame);
        blockAt({0.0f, 0.08f, 0.60f}, 0.08f, 0.06f, 0.85f);

        glTranslatef(0.0f, 0.14f, 0.98f);
        setColor(palette::kSteel);
        shapes::cylinder(0.07f, 0.08f, 6);

        glTranslatef(0.0f, 0.09f, 0.0f);
        glRotatef(state.rotorAngleDeg * (i % 2 == 0 ? 1.0f : -1.0f), 0.0f, 1.0f, 0.0f);
        setColor(palette::kCanvasYellow);
        block(0.85f, 0.02f, 0.07f);
        block(0.07f, 0.02f, 0.85f);
        glPopMatrix();
    }

    glPopMatrix();
}

}  // namespace team14
