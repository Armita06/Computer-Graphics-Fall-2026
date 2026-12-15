#include "Spidercam.h"

#include <algorithm>
#include <cmath>
#include <citylab/Shapes.h>

namespace team12 {
namespace {

constexpr float speed = 2.0f;
constexpr glm::vec3 graphite{0.12f, 0.15f, 0.18f};
constexpr glm::vec3 yellow{1.0f, 0.66f, 0.09f};
constexpr glm::vec3 glass{0.13f, 0.55f, 0.72f};

void drawBody() {
    drawBox({0.0f, 0.18f, 0.0f}, {0.92f, 0.16f, 0.66f}, yellow);
    drawBox({0.0f, -0.02f, 0.0f}, {0.62f, 0.35f, 0.60f}, graphite);
    drawBox({0.0f, -0.28f, 0.02f}, {0.45f, 0.22f, 0.38f}, palette::steel);
    const ScopedMatrix lens;
    glTranslatef(0.0f, -0.28f, 0.15f);
    glRotatef(23.0f, 1.0f, 0.0f, 0.0f);
    drawBox({0.0f, 0.0f, 0.17f}, {0.39f, 0.30f, 0.22f}, graphite);
    drawBox({0.0f, 0.0f, 0.286f}, {0.24f, 0.18f, 0.02f}, glass);
}

void drawMounts(const std::array<glm::vec3, 4>& anchors, float scale) {
    for (const auto& anchor : anchors) {
        drawBox(anchor + glm::vec3{0.0f, 0.44f, 0.0f}, {0.18f * scale, 0.90f, 0.18f * scale},
                palette::steel);
        drawBox(anchor, {0.46f * scale, 0.26f, 0.37f * scale}, yellow);
    }
}

void vertex(const glm::vec3& point) {
    glVertex3f(point.x, point.y, point.z);
}

}  // namespace

void Spidercam::init(const StadiumLayout& layout) {
    scale_ = layout.pitch.size.x / 70.0f;
    const float height = std::min(12.0f, layout.roofHeight - 3.0f);
    const auto point = [this, height](float x, float z) {
        return glm::vec3{x * scale_, height, z * scale_};
    };
    path_.build({point(-26.0f, 0.0f), point(-14.0f, -10.0f), point(14.0f, -10.0f),
                 point(26.0f, 0.0f), point(14.0f, 10.0f), point(-14.0f, 10.0f)});
    // Independent midpoint from the three midpoint steps of de Casteljau on A -> B.
    midpointMarker_ = point(-22.5f, -5.625f);

    // Match the rounded inner roof ring at four of its 24 truss attachment angles.
    // The winches hang below the ring, so the cables approach the aperture from below.
    const auto ring = layout.innerSize * glm::vec2{41.0f / 96.0f, 25.5f / 60.0f} + glm::vec2{0.90f};
    constexpr std::array<float, 4> angleDegrees{37.5f, 142.5f, 217.5f, 322.5f};
    for (std::size_t i = 0; i < anchors_.size(); ++i) {
        const float angle = glm::radians(angleDegrees[i]);
        const glm::vec2 direction{std::cos(angle), std::sin(angle)};
        const auto square = direction * direction;
        const auto p = ring * direction / std::sqrt(std::sqrt(glm::dot(square, square)));
        anchors_[i] = {p.x, layout.roofHeight - 1.88f, p.y};
    }
    bodyList_.compile(drawBody);
    mountsList_.compile([&] { drawMounts(anchors_, scale_); });
    curveList_.compile([&] { drawCurve(); });
    reset();
}

void Spidercam::update(double time) {
    const auto pose = path_.atDistance(speed * time);
    position_ = pose.position;
    yaw_ = glm::degrees(std::atan2(pose.tangent.x, pose.tangent.z));
}

void Spidercam::draw(bool showCurve) const {
    mountsList_.draw([&] { drawMounts(anchors_, scale_); });
    glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT);
    glDisable(GL_LIGHTING);
    glLineWidth(1.0f);
    glColor3f(0.40f, 0.45f, 0.50f);
    glBegin(GL_LINES);
    const auto attachment = position_ + glm::vec3{0.0f, 0.22f * scale_, 0.0f};
    for (const auto& anchor : anchors_) {
        vertex(anchor);
        vertex(attachment);
    }
    glEnd();
    glPopAttrib();

    if (showCurve) curveList_.draw([&] { drawCurve(); });

    const ScopedMatrix cameraFrame;
    glTranslatef(position_.x, position_.y, position_.z);
    glRotatef(yaw_, 0.0f, 1.0f, 0.0f);
    glScalef(scale_, scale_, scale_);
    bodyList_.draw(drawBody);
}

void Spidercam::drawCurve() const {
    glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT | GL_POINT_BIT);
    glDisable(GL_LIGHTING);
    glLineWidth(2.0f);
    glColor3f(0.20f, 0.96f, 1.0f);
    constexpr int steps = 24;
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < BezierPath::segmentCount; ++i) {
        for (int n = 0; n < steps; ++n) {
            vertex(path_.position(i, static_cast<float>(n) / steps));
        }
    }
    glEnd();

    glLineWidth(1.0f);
    glColor3f(1.0f, 0.66f, 0.20f);
    for (int i = 0; i < BezierPath::segmentCount; ++i) {
        glBegin(GL_LINE_STRIP);
        for (const auto& point : path_.controls(i)) vertex(point);
        glEnd();
    }
    glPointSize(5.0f);
    glBegin(GL_POINTS);
    for (int i = 0; i < BezierPath::segmentCount; ++i) {
        for (const auto& point : path_.controls(i)) vertex(point);
    }
    glEnd();

    glLineWidth(2.0f);
    glColor3f(1.0f, 0.20f, 0.65f);
    constexpr std::array<glm::vec3, 3> markerAxes{{{0.48f, 0.0f, 0.0f},
                                                  {0.0f, 0.48f, 0.0f},
                                                  {0.0f, 0.0f, 0.48f}}};
    glBegin(GL_LINES);
    for (const auto& axis : markerAxes) {
        vertex(midpointMarker_ - axis * scale_);
        vertex(midpointMarker_ + axis * scale_);
    }
    glEnd();
    {
        const ScopedMatrix marker;
        glTranslatef(midpointMarker_.x, midpointMarker_.y, midpointMarker_.z);
        citylab::shapes::sphere(0.23f * scale_, 8, 4);
    }
    glPopAttrib();
}

}  // namespace team12
