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
    goalLine_ = pitch.halfLength;
    goalWidth_ = pitch.goalWidth;
    goalHeight_ = pitch.goalHeight;
    netX_ = pitch.halfLength + pitch.rearDepth - slope * impactY_
             - radius_ * std::hypot(1.0f, slope);

    buildFootball(whitePanels_, darkPanels_);
    meshScale_ = radius_ / glm::length(whitePanels_.front().a);
    ballList_.compile([&] { drawBall(); });
    reset();
}

void MatchAnimation::reset() {
    waitSeconds_ = firstKickSeconds;
    netDeflection_ = 0.0f;
    beginShot(Shot::Bayern);
    inPlay_ = false;
}

glm::vec3 MatchAnimation::flightPosition(float u) const {
    const float travel = u * u * (2.0f - u);
    const float lift = 4.0f * .92f * scale_ * u * (1.0f - u);
    return {glm::mix(startX_, impactX_, travel),
            glm::mix(radius_, targetY_, u) + lift, targetZ_ * u};
}

float MatchAnimation::flightTimeAt(float x) const {
    float lo = 0.0f, hi = 1.0f;
    for (int i = 0; i < 20; ++i) {
        const float u = (lo + hi) * .5f;
        if (flightPosition(u).x < x) lo = u;
        else hi = u;
    }
    return hi;
}

void MatchAnimation::beginShot(Shot request) {
    shot_ = request;
    shotSeconds_ = 0;
    netDeflection_ = 0;
    inPlay_ = true;
    side_ = request == Shot::Barcelona ? -1.0f : 1.0f;
    impactX_ = netX_;
    targetY_ = impactY_;
    targetZ_ = 0;
    if (request == Shot::Post || request == Shot::Crossbar) {
        impactX_ = goalLine_ - goalPostWidth*.5f - radius_;
        if (request == Shot::Post) targetZ_ = goalWidth_*.5f;
        else targetY_ = goalHeight_;
    }
    if (request == Shot::Wide) {
        targetZ_ = goalWidth_*.5f + 1.6f*scale_;
    }

    shotScorer_ = Scorer::None;
    const float fullCrossing = goalLine_ + pitchLineWidth*.5f + radius_;
    if (impactX_ > fullCrossing) {
        const float firstContact = flightTimeAt(goalLine_ - goalPostWidth*.5f - radius_);
        const float crossing = flightTimeAt(fullCrossing);
        const float lastContact = flightTimeAt(goalLine_ + goalPostWidth*.5f + radius_);
        // The lateral trajectory is monotone. The vertical parabola peaks
        // either inside the post slab or at one of its endpoints.
        const float lift = 4.0f*.92f*scale_;
        const float apex = std::clamp((targetY_ - radius_ + lift)/(2*lift),firstContact,lastContact);
        const float highest = flightPosition(apex).y;
        const float widest = std::abs(flightPosition(std::max(lastContact,crossing)).z);
        if (highest + radius_ < goalHeight_ - goalPostWidth*.5f &&
            widest + radius_ < goalWidth_*.5f - goalPostWidth*.5f) {
            shotScorer_ = side_ > 0 ? Scorer::Bayern : Scorer::Barcelona;
            goalSeconds_ = crossing * flightSeconds;
        }
    }
    ballPosition_ = {side_*startX_,radius_,0};
}

GoalEvent MatchAnimation::update(float dt, Shot request) {
    if (!inPlay_) {
        const float untilKick = request == Shot::None ? waitSeconds_ : 0.0f;
        if (dt < untilKick) {
            waitSeconds_ -= dt;
            return {};
        }
        dt -= untilKick;
        beginShot(request == Shot::None ? Shot::Bayern : request);
    }

    const float next = shotSeconds_ + dt;
    GoalEvent event;
    if (shotScorer_ != Scorer::None && shotSeconds_ < goalSeconds_ && next >= goalSeconds_) {
        event = {shotScorer_, next - goalSeconds_};
    }
    shotSeconds_ = std::min(next, cycleSeconds);
    sampleShot();
    if (shotSeconds_ == cycleSeconds) {
        inPlay_ = false;
        waitSeconds_ = std::max(0.0f, repeatWaitSeconds - (next - cycleSeconds));
    }
    return event;
}

void MatchAnimation::sampleShot() {
    if (shotSeconds_ < flightSeconds) {
        ballPosition_ = flightPosition(shotSeconds_ / flightSeconds);
    } else {
        const float sinceImpact = shotSeconds_ - flightSeconds;
        if (shotScorer_ != Scorer::None) {
            const float remaining = 1.0f - glm::smoothstep(netResponseSeconds*.75f,netResponseSeconds,sinceImpact);
            netDeflection_ = scale_*netAmplitude*std::exp(-netDamping*sinceImpact)
                           * std::sin(netFrequency*sinceImpact)*remaining;
        }
        const float settledX = impactX_ - (shot_ == Shot::Crossbar || shot_ == Shot::Post
                                          ? 1.75f : .72f)*scale_;
        const float settle = std::min(sinceImpact / settleSeconds,1.0f);
        const float retreat = glm::smoothstep(returnStartSeconds,cycleSeconds,shotSeconds_);
        const float rebound = std::max(0.0f,netDeflection_)*.46f*(1-settle);
        ballPosition_ = {glm::mix(glm::mix(impactX_,settledX,glm::smoothstep(0.0f,1.0f,settle)),
                                  startX_,retreat)+rebound,
                         radius_+(targetY_-radius_)*(1-settle)*(1-settle),
                         targetZ_*(1-retreat)};
    }
    ballPosition_.x *= side_;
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
    drawResponsiveGoalNet(pitch, 1.0f, side_ > 0 ? netDeflection_ : 0);
    drawResponsiveGoalNet(pitch, -1.0f, side_ < 0 ? netDeflection_ : 0);

    const ScopedMatrix ballFrame;
    glTranslatef(ballPosition_.x, ballPosition_.y, ballPosition_.z);
    const float roll = glm::degrees((side_*startX_ - ballPosition_.x) / radius_);
    glRotatef(roll, 0.0f, 0.0f, 1.0f);
    ballList_.draw([&] { drawBall(); });
}

}  // namespace team12
