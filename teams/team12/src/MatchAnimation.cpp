#include "MatchAnimation.h"

#include <algorithm>
#include <cmath>

#include "Landscape.h"

namespace team12 {
namespace {

constexpr float firstKickSeconds = 2.4f;
constexpr float repeatWaitSeconds = 3.8f;
constexpr float flightSeconds = 1.15f;
constexpr float settleSeconds = 1.1f;
constexpr float pauseSeconds = 0.9f;
constexpr float returnSeconds = 5.2f;
constexpr float netResponseSeconds = 1.05f;
constexpr float netDamping = 4.6f;   // Per second.
constexpr float netFrequency = 12.0f; // Radians per second.
constexpr float netAmplitude = 0.44f; // Metres at the centre, before damping.
constexpr float returnStartSeconds = flightSeconds + settleSeconds + pauseSeconds;
constexpr float cycleSeconds = returnStartSeconds + returnSeconds;

}  // namespace

void MatchAnimation::init(const StadiumLayout& layout, const PitchScene& pitch) {
    scale_ = std::min(pitch.halfLength / 35.0f, layout.pitch.size.y / 36.0f);
    radius_ = 0.14f * scale_;
    startX_ = pitch.halfLength - 7.2f * scale_;
    impactY_ = pitch.goalHeight * 0.34f;
    // At impact the leading surface of the ball reaches the tilted net.
    const float slope = 0.57f * pitch.rearDepth / pitch.goalHeight;
    impactX_ = pitch.halfLength + pitch.rearDepth - slope * impactY_
             - radius_ * std::hypot(1.0f, slope);

    buildFootball(whitePanels_, darkPanels_);
    meshScale_ = radius_ / glm::length(whitePanels_.front().a);
    ballList_.compile([&] { drawBall(); });
    reset();
}

void MatchAnimation::reset() {
    ballPosition_ = {startX_, radius_, 0.0f};
    waitSeconds_ = firstKickSeconds;
    shotSeconds_ = 0.0f;
    netDeflection_ = 0.0f;
    inPlay_ = false;
}

bool MatchAnimation::update(float dt, bool shotRequested) {
    if (!inPlay_) {
        const float untilKick = shotRequested ? 0.0f : waitSeconds_;
        if (dt < untilKick) {
            waitSeconds_ -= dt;
            return false;
        }
        dt -= untilKick;
        shotSeconds_ = 0.0f;
        inPlay_ = true;
    }

    const float next = shotSeconds_ + dt;
    const bool goal = shotSeconds_ < flightSeconds && next >= flightSeconds;
    shotSeconds_ = std::min(next, cycleSeconds);
    sampleShot();
    if (shotSeconds_ == cycleSeconds) {
        inPlay_ = false;
        waitSeconds_ = std::max(0.0f, repeatWaitSeconds - (next - cycleSeconds));
    }
    return goal;
}

void MatchAnimation::sampleShot() {
    if (shotSeconds_ < flightSeconds) {
        const float u = shotSeconds_ / flightSeconds;
        // Kick acceleration and a parabolic arc with the two end heights prescribed.
        const float travel = u * u * (2.0f - u);
        const float lift = 4.0f * 0.92f * scale_ * u * (1.0f - u);
        ballPosition_ = {glm::mix(startX_, impactX_, travel),
                         glm::mix(radius_, impactY_, u) + lift, 0.0f};
        return;
    }

    const float sinceImpact = shotSeconds_ - flightSeconds;
    const float remaining = 1.0f - glm::smoothstep(netResponseSeconds * 0.75f,
                                                 netResponseSeconds, sinceImpact);
    netDeflection_ = scale_ * netAmplitude * std::exp(-netDamping * sinceImpact)
                   * std::sin(netFrequency * sinceImpact) * remaining;
    const float settledX = impactX_ - 0.72f * scale_;
    if (sinceImpact <= settleSeconds) {
        const float s = sinceImpact / settleSeconds;
        const float height = radius_ + (impactY_ - radius_) * (1.0f - s) * (1.0f - s);
        const float rebound = std::max(0.0f, netDeflection_) * 0.46f * (1.0f - s);
        ballPosition_ = {glm::mix(impactX_, settledX, glm::smoothstep(0.0f, 1.0f, s))
                         + rebound, height, 0.0f};
        return;
    }

    // During the pause the ball rests behind the line. It then rolls back to the mark.
    const float retreat = glm::smoothstep(returnStartSeconds, cycleSeconds, shotSeconds_);
    ballPosition_ = {glm::mix(settledX, startX_, retreat), radius_, 0.0f};
}

void MatchAnimation::drawBall() const {
    const ScopedMatrix meshFrame;
    glScalef(meshScale_, meshScale_, meshScale_);
    drawMesh(whitePanels_, {0.98f, 0.97f, 0.93f});
    drawMesh(darkPanels_, {0.09f, 0.10f, 0.12f});
}

void MatchAnimation::draw(const StadiumLayout& layout, const PitchScene& pitch) const {
    const ScopedMatrix pitchFrame;
    applyPitchTransform(layout);
    drawResponsiveGoalNet(pitch, netDeflection_);

    const ScopedMatrix ballFrame;
    glTranslatef(ballPosition_.x, ballPosition_.y, ballPosition_.z);
    const float roll = glm::degrees((startX_ - ballPosition_.x) / radius_);
    glRotatef(roll, 0.0f, 0.0f, 1.0f);
    ballList_.draw([&] { drawBall(); });
}

}  // namespace team12
