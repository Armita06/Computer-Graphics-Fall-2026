#pragma once

#include "Pitch.h"

namespace team12 {

class MatchAnimation {
public:
    void init(const StadiumLayout& layout, const PitchScene& pitch);
    void reset();
    bool update(float dt, bool shotRequested);
    void draw(const StadiumLayout& layout, const PitchScene& pitch) const;

private:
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
    float impactY_ = 0.0f;
    float waitSeconds_ = 0.0f;
    float shotSeconds_ = 0.0f;
    float netDeflection_ = 0.0f;
    bool inPlay_ = false;
};

}  // namespace team12
