#include "Towers.h"

#include <array>
#include <cmath>

#include "Geometry.h"

namespace team07 {
namespace {

constexpr float kHalfWidth = 3.70f;
constexpr float kLobbyHeight = 5.85f;
constexpr float kSouthRoof = 31.80f;
constexpr float kNorthRoof = 31.95f;
constexpr float kWallThickness = 0.22f;
constexpr float kDoorHalfWidth = 1.48f;
constexpr float kWindowSpan = 6.80f;
constexpr int kOfficeFloors = 9;
constexpr int kBaysPerFace = 12;

constexpr float kMezzanineHeight = 2.82f;
constexpr float kStairX = -2.19f;
constexpr float kStairWidth = 1.68f;
constexpr float kStairStartZ = 1.78f;
constexpr int kTreadCount = 12;
constexpr float kTreadDepth = 0.35f;
constexpr float kRiserHeight = kMezzanineHeight / kTreadCount;
constexpr float kLandingFront = kStairStartZ - kTreadCount * kTreadDepth + 0.02f;
constexpr float kLandingBack = -kHalfWidth + kWallThickness;
constexpr float kSlabThickness = 0.18f;

constexpr glm::vec3 kMetal{0.78f, 0.80f, 0.79f};
constexpr glm::vec3 kLightMetal{0.88f, 0.88f, 0.82f};
constexpr glm::vec3 kGraphite{0.18f, 0.23f, 0.25f};
constexpr glm::vec3 kStone{0.61f, 0.61f, 0.55f};
constexpr glm::vec3 kDarkStone{0.41f, 0.42f, 0.39f};
constexpr glm::vec3 kWarmWood{0.52f, 0.34f, 0.23f};

constexpr float kFrontPanelWidth = kHalfWidth - kDoorHalfWidth;
constexpr float kFrontPanelX = kDoorHalfWidth + kFrontPanelWidth / 2.0f;
constexpr std::array<Block, 5> kLobbyWalls{{
    {{-kHalfWidth + kWallThickness / 2.0f, kLobbyHeight / 2.0f, 0.0f},
     {kWallThickness, kLobbyHeight, 2.0f * kHalfWidth}},
    {{kHalfWidth - kWallThickness / 2.0f, kLobbyHeight / 2.0f, 0.0f},
     {kWallThickness, kLobbyHeight, 2.0f * kHalfWidth}},
    {{0.0f, kLobbyHeight / 2.0f, -kHalfWidth + kWallThickness / 2.0f},
     {2.0f * kHalfWidth, kLobbyHeight, kWallThickness}},
    {{-kFrontPanelX, kLobbyHeight / 2.0f, kHalfWidth - kWallThickness / 2.0f},
     {kFrontPanelWidth, kLobbyHeight, kWallThickness}},
    {{kFrontPanelX, kLobbyHeight / 2.0f, kHalfWidth - kWallThickness / 2.0f},
     {kFrontPanelWidth, kLobbyHeight, kWallThickness}},
}};
constexpr Block kLanding{
    {0.0f, kMezzanineHeight - kSlabThickness / 2.0f, (kLandingFront + kLandingBack) / 2.0f},
    {2.0f * (kHalfWidth - kWallThickness), kSlabThickness, kLandingFront - kLandingBack},
};
constexpr Block kReception{
    {1.85f, 0.51f, -0.45f},
    {1.45f, 1.02f, 0.62f},
};

Block stairTread(int index) {
    const float rise = static_cast<float>(index + 1) * kRiserHeight;
    const float z = kStairStartZ - (static_cast<float>(index) + 0.5f) * kTreadDepth;
    return {{kStairX, rise / 2.0f, z}, {kStairWidth, rise, kTreadDepth}};
}

void addBlockCollider(citylab::Context& ctx, const glm::vec3& origin, const Block& block) {
    const glm::vec3 center = origin + block.center;
    const glm::vec3 half = block.size / 2.0f;
    ctx.addCollider(center - half, center + half);
}

void drawRail(float x1, float x2, float elevation, float z) {
    constexpr float railHeight = 0.93f;
    drawBlock({{(x1 + x2) / 2.0f, elevation + railHeight, z}, {x2 - x1, 0.055f, 0.075f}}, kMetal);
    for (float x : {x1 + 0.07f, (x1 + x2) / 2.0f, x2 - 0.07f}) {
        drawBlock({{x, elevation + railHeight / 2.0f, z}, {0.045f, railHeight, 0.045f}}, kGraphite);
    }
}

void drawStairs() {
    for (int index = 0; index < kTreadCount; ++index) {
        const Block step = stairTread(index);
        drawBlock(step, kDarkStone);
        drawBlock({{step.center.x, step.size.y - 0.023f, step.center.z + 0.12f},
                   {kStairWidth + 0.015f, 0.045f, 0.09f}}, kLightMetal);
    }
    drawBlock(kLanding, kStone);
    drawRail(kStairX + kStairWidth / 2.0f, kHalfWidth - kWallThickness,
             kMezzanineHeight, kLandingFront - 0.07f);

    const float railX = kStairX + kStairWidth / 2.0f - 0.05f;
    constexpr float railHeight = 0.93f;
    for (int index : {0, 4, 8, kTreadCount - 1}) {
        const Block step = stairTread(index);
        drawBlock({{railX, step.size.y + railHeight / 2.0f, step.center.z},
                   {0.055f, railHeight, 0.055f}}, kGraphite);
    }
    const Block first = stairTread(0);
    const Block last = stairTread(kTreadCount - 1);
    const float rise = last.size.y - first.size.y;
    const float run = first.center.z - last.center.z;
    const ModelMatrix handrail;
    glTranslatef(railX, railHeight + (first.size.y + last.size.y) / 2.0f,
                 (first.center.z + last.center.z) / 2.0f);
    glRotatef(glm::degrees(std::atan2(rise, run)), 1.0f, 0.0f, 0.0f);
    drawBlock({{0.0f, 0.0f, 0.0f}, {0.07f, 0.06f, std::hypot(rise, run)}}, kMetal);
}

void drawEntrance() {
    constexpr float lintelY = 2.65f;
    for (float x : {-kDoorHalfWidth, kDoorHalfWidth}) {
        drawBlock({{x, 1.34f, kHalfWidth + 0.06f}, {0.18f, 2.68f, 0.25f}}, kLightMetal);
    }
    drawBlock({{0.0f, lintelY, kHalfWidth - 0.10f}, {2.0f * kDoorHalfWidth, 0.30f, 0.23f}}, kGraphite);
    drawBlock({{0.0f, lintelY + 0.12f, kHalfWidth + 0.51f}, {3.36f, 0.15f, 1.34f}}, kMetal);
    drawBlock({{0.0f, (kLobbyHeight + lintelY) / 2.0f, kHalfWidth - 0.10f},
               {2.0f * kDoorHalfWidth, kLobbyHeight - lintelY, 0.20f}}, kGraphite);
    drawPaving({0.0f, 0.055f, kHalfWidth + 0.28f}, {3.10f, 0.75f}, kMetal);
}

void drawLobby() {
    drawPaving({0.0f, 0.055f, 0.0f}, {2.0f * kHalfWidth, 2.0f * kHalfWidth}, kStone);
    for (const Block& wall : kLobbyWalls) {
        drawBlock(wall, kGraphite);
    }
    for (int side = 0; side < 4; ++side) {
        const ModelMatrix face;
        glRotatef(90.0f * side, 0.0f, 1.0f, 0.0f);
        for (int column = -3; column <= 3; ++column) {
            const float x = static_cast<float>(column) * 1.02f;
            const float footY = (side == 0 && column > -2 && column < 2) ? 2.82f : 0.0f;
            drawBlock({{x, (footY + kLobbyHeight) / 2.0f, kHalfWidth + 0.01f},
                       {0.13f, kLobbyHeight - footY, 0.18f}}, kMetal);
        }
    }
    drawEntrance();
    drawStairs();
    drawBlock(kReception, kWarmWood);
    drawBlock({{kReception.center.x, 1.04f, kReception.center.z}, {1.58f, 0.08f, 0.72f}}, kGraphite);
    drawBlock({{kReception.center.x, 0.86f, kReception.center.z + 0.32f}, {1.41f, 0.055f, 0.02f}}, kLightMetal);
}

void drawOfficeFloor(int floor, float floorHeight) {
    const ModelMatrix floorFrame;
    glTranslatef(0.0f, kLobbyHeight + floor * floorHeight, 0.0f);
    constexpr float bayWidth = kWindowSpan / kBaysPerFace;

    for (int side = 0; side < 4; ++side) {
        const ModelMatrix face;
        glRotatef(90.0f * side, 0.0f, 1.0f, 0.0f);
        glTranslatef(0.0f, 0.0f, kHalfWidth + 0.012f);
        glNormal3f(0.0f, 0.0f, 1.0f);
        glBegin(GL_QUADS);
        for (int bay = 0; bay < kBaysPerFace; ++bay) {
            const float left = -kWindowSpan / 2.0f + bay * bayWidth + 0.06f;
            const float right = left + bayWidth - 0.12f;
            const float glass = 0.22f + 0.023f * static_cast<float>((floor * 3 + side + bay * 3) % 5);
            glColor3f(glass, glass + 0.073f, glass + 0.10f);
            glVertex3f(left, 0.28f, 0.0f);
            glVertex3f(right, 0.28f, 0.0f);
            glVertex3f(right, floorHeight - 0.18f, 0.0f);
            glVertex3f(left, floorHeight - 0.18f, 0.0f);
        }
        glEnd();
    }
}

void drawUpperTower(float roof) {
    const float height = roof - kLobbyHeight;
    const float midpoint = (roof + kLobbyHeight) / 2.0f;
    constexpr float bayWidth = kWindowSpan / kBaysPerFace;
    drawBlock({{0.0f, midpoint, 0.0f}, {2.0f * kHalfWidth, height, 2.0f * kHalfWidth}}, kGraphite);
    for (int floor = 0; floor < kOfficeFloors; ++floor) {
        drawOfficeFloor(floor, height / kOfficeFloors);
    }
    for (int side = 0; side < 4; ++side) {
        const ModelMatrix face;
        glRotatef(90.0f * side, 0.0f, 1.0f, 0.0f);
        for (int rib = 0; rib <= kBaysPerFace; ++rib) {
            const float x = -kWindowSpan / 2.0f + rib * bayWidth;
            drawBlock({{x, midpoint - 0.19f, kHalfWidth + 0.027f}, {0.12f, height + 0.38f, 0.09f}},
                      kLightMetal);
        }
        for (float x : {-kHalfWidth + 0.17f, kHalfWidth - 0.17f}) {
            drawBlock({{x, midpoint, kHalfWidth - 0.14f}, {0.33f, height, 0.36f}}, kMetal);
        }
    }
    drawBlock({{0.0f, kLobbyHeight + 0.04f, 0.0f}, {7.59f, 0.25f, 7.59f}}, kMetal);
    drawBlock({{0.0f, roof - 0.08f, 0.0f}, {7.57f, 0.29f, 7.57f}}, kLightMetal);
}

void drawRoof(float roof, bool north) {
    drawBlock({{0.0f, roof + 0.31f, 0.0f}, {3.75f, 0.62f, 3.30f}}, kGraphite);
    drawBlock({{0.0f, roof + 0.71f, 0.0f}, {2.58f, 0.30f, 2.42f}}, kMetal);
    if (north) {
        drawBlock({{0.0f, roof + 3.83f, 0.0f}, {0.25f, 6.2f, 0.25f}}, kLightMetal);
        drawBlock({{0.0f, roof + 7.10f, 0.0f}, {0.095f, 1.01f, 0.095f}}, kMetal);
        for (float height : {2.05f, 4.30f, 6.02f}) {
            drawBlock({{0.0f, roof + height, 0.0f}, {1.10f, 0.075f, 0.10f}}, kLightMetal);
            drawBlock({{0.0f, roof + height, 0.0f}, {0.10f, 0.075f, 1.10f}}, kLightMetal);
        }
    }
}

}  // namespace

void drawTower(const Tower& tower) {
    const ModelMatrix towerFrame;
    glTranslatef(tower.position.x, tower.position.y, tower.position.z);
    const float roof = tower.north ? kNorthRoof : kSouthRoof;
    drawLobby();
    drawUpperTower(roof);
    drawRoof(roof, tower.north);
}

void addTowerColliders(citylab::Context& ctx, const Tower& tower) {
    for (const Block& wall : kLobbyWalls) {
        addBlockCollider(ctx, tower.position, wall);
    }
    for (int index = 0; index < kTreadCount; ++index) {
        addBlockCollider(ctx, tower.position, stairTread(index));
    }
    addBlockCollider(ctx, tower.position, kLanding);
    addBlockCollider(ctx, tower.position, kReception);
}

}  // namespace team07
