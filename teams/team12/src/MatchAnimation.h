#pragma once

#include "Pitch.h"

namespace team12 {

enum class Shot { None, Bayern, Barcelona, Post, Crossbar, Wide };
enum class Scorer { None, Bayern, Barcelona };

struct GoalEvent {
    Scorer scorer = Scorer::None;
    float age = 0.0f;
};

class MatchAnimation {
public:
    void init(const StadiumLayout& layout, const PitchScene& pitch);
    void reset();
    GoalEvent update(float dt, Shot request);
    void draw(const StadiumLayout& layout, const PitchScene& pitch) const;

private:
    void beginShot(Shot request);
    glm::vec3 flightPosition(float u) const;
    float flightTimeAt(float x) const;
    void sampleShot();
    void drawBall() const;

    DisplayList ballList_;
    Mesh whitePanels_;
    Mesh darkPanels_;
    glm::vec3 ballPosition_{};
    float scale_ = 1.0f;
    float radius_ = 0.14f;
    float meshScale_ = 1.0f;
    float startX_ = 0.0f;
    float impactX_ = 0.0f;
    float netX_ = 0.0f;
    float goalLine_ = 0.0f;
    float goalWidth_ = 0.0f;
    float goalHeight_ = 0.0f;
    float goalSeconds_ = 0.0f;
    float targetY_ = 0.0f;
    float targetZ_ = 0.0f;
    float side_ = 1.0f;
    Shot shot_ = Shot::Bayern;
    Scorer shotScorer_ = Scorer::None;
    float impactY_ = 0.0f;
    float waitSeconds_ = 0.0f;
    float shotSeconds_ = 0.0f;
    float netDeflection_ = 0.0f;
    bool inPlay_ = false;
};

}  // namespace team12
