#include "Facilities.h"

#include <array>
#include <cmath>
#include <citylab/Shapes.h>

#include "Geometry.h"

namespace team12 {
namespace {

constexpr float officeHeight = 3.35f;
constexpr glm::vec3 windowGlass{0.20f, 0.34f, 0.42f};
constexpr glm::vec3 glassHighlight{0.38f, 0.54f, 0.60f};
constexpr std::array<float, 2> billboardPostOffsets{-1.75f, 1.75f};
constexpr glm::vec3 billboardPostSize{0.19f, 2.64f, 0.24f};

struct SolidBox {
    glm::vec3 center;
    glm::vec3 size;
    glm::vec3 color;
};

constexpr std::array<SolidBox, 6> shopObstacles{{
    {{0, 1.95f, -4.85f}, {16, 3.70f, 0.30f}, palette::facadeWhite},
    {{-7.85f, 1.95f, 0}, {0.30f, 3.70f, 9.40f}, palette::facadeWhite},
    {{7.85f, 1.95f, 0}, {0.30f, 3.70f, 9.40f}, palette::facadeWhite},
    {{-4.65f, 1.95f, 4.42f}, {6.70f, 3.70f, 0.25f}, palette::steel},
    {{4.65f, 1.95f, 4.42f}, {6.70f, 3.70f, 0.25f}, palette::steel},
    {{0, 0.65f, -2.95f}, {5.4f, 1.10f, 0.90f}, palette::facadeRed},
}};

constexpr std::array<SolidBox, 8> operationsObstacles{{
    {{0, 1.97f, -3.84f}, {12, 3.70f, 0.32f}, palette::facadeWhite},
    {{-5.84f, 1.97f, 0}, {0.32f, 3.70f, 7.36f}, palette::facadeWhite},
    {{5.84f, 1.97f, 0}, {0.32f, 3.70f, 7.36f}, palette::facadeWhite},
    {{-5.575f, 1.97f, 3.84f}, {0.85f, 3.70f, 0.32f}, palette::facadeWhite},
    {{-1.325f, 1.97f, 3.84f}, {3.25f, 3.70f, 0.32f}, palette::facadeWhite},
    {{5.40f, 1.97f, 3.84f}, {1.20f, 3.70f, 0.32f}, palette::facadeWhite},
    {{-0.8f, 1.04f, -2.95f}, {3.00f, 1.84f, 0.82f}, palette::steel},
    {{4.45f, 0.53f, -2.60f}, {1.45f, 0.82f, 1.22f}, palette::facadeRed},
}};

constexpr glm::vec3 operationsDoorPivot{-5.12f, 0.0f, 3.78f};
constexpr float operationsDoorAngle = 65.0f;
constexpr float operationsDoorWidth = 1.84f;

void addBoxCollider(citylab::Context& ctx, glm::vec3 origin, float scale, const SolidBox& box) {
    ctx.addCollider(origin + (box.center - box.size * 0.5f) * scale,
                    origin + (box.center + box.size * 0.5f) * scale);
}

void drawSignFace(glm::vec3 position, glm::vec2 size, float yawDegrees, GLuint texture) {
    if (texture == 0) return;

    const ScopedMatrix sign;
    glTranslatef(position.x, position.y, position.z);
    glRotatef(yawDegrees, 0.0f, 1.0f, 0.0f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT);
    glEnable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glBindTexture(GL_TEXTURE_2D, texture);
    glColor3f(1.0f, 1.0f, 1.0f);
    citylab::shapes::plane(size.x, size.y);
    glPopAttrib();
}

void drawTicketOffice(const Footprint& office, GLuint sign) {
    const ScopedMatrix booth;
    glTranslatef(office.center.x, 0.0f, office.center.y);
    glRotatef(-90.0f, 0.0f, 1.0f, 0.0f);  // Windows face the gate path.
    const float scale = office.size.x / ticketOfficeSize.x;
    glScalef(scale, scale, scale);

    drawBox({0,0.09f,0}, {5.2f,0.18f,3.4f}, palette::concrete);
    drawBox({0,1.58f,-1.59f}, {5.2f,2.80f,0.22f}, palette::facadeWhite);
    for (const float x : {-2.49f, 2.49f}) {
        drawBox({x,1.58f,-0.01f}, {0.22f,2.80f,2.94f}, palette::facadeWhite);
    }

    // Break the storefront wall at the two recessed sales windows.
    drawBox({0,0.58f,1.58f}, {5.2f,0.80f,0.24f}, palette::facadeRed);
    drawBox({0,2.55f,1.58f}, {5.2f,0.86f,0.24f}, palette::facadeRed);
    for (const float x : {-2.43f, 0.0f, 2.43f}) {
        drawBox({x,1.55f,1.58f}, {0.34f,1.14f,0.24f}, palette::facadeRed);
    }
    for (const float x : {-1.215f, 1.215f}) {
        drawBox({x,0.99f,1.69f}, {2.13f,0.12f,0.42f}, palette::facadeWhite);
    }
    // The north window keeps its glass. The south window has a working shutter.
    constexpr float glazedWindow = 1.215f;
    drawBox({glazedWindow,1.55f,1.53f}, {2.09f,1.14f,0.14f}, palette::steel);
    drawBox({glazedWindow,1.57f,1.61f}, {1.91f,0.96f,0.04f}, windowGlass);
    drawBox({glazedWindow,1.93f,1.634f}, {1.87f,0.05f,0.01f}, glassHighlight);
    drawBox({glazedWindow,1.14f,1.641f}, {0.58f,0.13f,0.018f}, palette::steel);

    drawBox({0,1.29f,-1.72f}, {1.17f,2.22f,0.10f}, palette::steel);
    drawBox({0,1.26f,-1.78f}, {1.00f,2.10f,0.04f}, palette::facadeRed);
    drawBox({0.36f,1.12f,-1.82f}, {0.14f,0.05f,0.07f}, palette::facadeWhite);

    drawBox({0,3.05f,0.30f}, {5.55f,0.16f,4.27f}, palette::steel);
    drawBox({0,3.24f,0.30f}, {5.55f,0.22f,4.27f}, palette::facadeRed);
    constexpr glm::vec2 signSize{2.25f, 0.5625f};
    drawSignFace({0,2.68f,1.705f}, signSize, 0.0f, sign);
    drawSignFace({2.605f,2.60f,0}, signSize, 90.0f, sign);
}

void drawEntranceBillboard(const Footprint& billboard, GLuint texture) {
    constexpr float panelY = 3.62f;
    constexpr float panelWidth = 5.4f;
    constexpr float imageAspect = 893.0f / 531.0f;
    constexpr glm::vec2 panelSize{panelWidth, panelWidth / imageAspect};

    const ScopedMatrix frame;
    glTranslatef(billboard.center.x, 0.0f, billboard.center.y);
    const float scale = billboard.size.x / entranceBillboardSize.x;
    glScalef(scale, scale, scale);
    for (const float x : billboardPostOffsets) {
        drawBox({x,0.11f,0}, {0.58f,0.22f,entranceBillboardSize.y}, palette::concrete);
        drawBox({x,0.22f + billboardPostSize.y * 0.5f,0}, billboardPostSize, palette::steel);
    }
    drawBox({0,panelY,0}, {entranceBillboardSize.x,panelSize.y + 0.20f,0.22f}, palette::steel);
    drawBox({0,panelY,0.11f}, {panelSize.x,panelSize.y,0.02f}, palette::facadeRed);
    drawSignFace({0,panelY,0.122f}, panelSize, 0.0f, texture);
}

void drawJersey(float x, float y, glm::vec3 fabric, glm::vec3 trim) {
    const ScopedMatrix jersey;
    glTranslatef(x, y, 4.73f);
    glNormal3f(0, 0, 1);
    glColor3f(fabric.r, fabric.g, fabric.b);
    glBegin(GL_QUADS);
    glVertex3f(-0.35f, -0.56f, 0); glVertex3f(0.35f, -0.56f, 0);
    glVertex3f(0.35f, 0.56f, 0); glVertex3f(-0.35f, 0.56f, 0);
    glVertex3f(-0.66f, 0.15f, 0); glVertex3f(-0.35f, 0.24f, 0);
    glVertex3f(-0.35f, 0.56f, 0); glVertex3f(-0.74f, 0.39f, 0);
    glVertex3f(0.35f, 0.24f, 0); glVertex3f(0.66f, 0.15f, 0);
    glVertex3f(0.74f, 0.39f, 0); glVertex3f(0.35f, 0.56f, 0);
    glEnd();
    drawBox({0, 0.13f, 0.012f}, {0.70f, 0.09f, 0.015f}, trim);
    drawBox({-0.18f, 0.34f, 0.012f}, {0.10f, 0.10f, 0.015f}, trim);
    glColor3f(palette::steel.r, palette::steel.g, palette::steel.b);
    glBegin(GL_TRIANGLES);
    glVertex3f(0, 0.40f, 0.02f);
    glVertex3f(0.15f, 0.56f, 0.02f);
    glVertex3f(-0.15f, 0.56f, 0.02f);
    glEnd();
}

void drawFanShop(const Footprint& shop, GLuint sign) {
    const ScopedMatrix storefront;
    glTranslatef(shop.center.x, 0, shop.center.y);
    const float scale = shop.size.x / fanShopSize.x;
    glScalef(scale, scale, scale);

    drawBox({0, 0.06f, 0}, {16, 0.12f, 10}, palette::concrete);
    for (const auto& box : shopObstacles) drawBox(box.center, box.size, box.color);
    drawBox({0, 3.95f, 0}, {16.4f, 0.30f, 10.4f}, palette::steel);
    drawBox({0, 4.15f, 0}, {16.4f, 0.12f, 10.4f}, palette::facadeWhite);
    drawBox({0, 3.50f, 4.92f}, {16, 0.78f, 0.42f}, palette::facadeRed);
    drawSignFace({0, 3.52f, 5.14f}, {4.8f, 0.62f}, 0, sign);
    drawBox({0, 3.03f, 5.14f}, {16.4f, 0.16f, 0.84f}, palette::facadeWhite);

    for (const float x : {-4.65f, 4.65f}) {
        drawBox({x, 0.54f, 4.87f}, {6.70f, 0.85f, 0.26f}, palette::facadeRed);
        drawBox({x, 1.08f, 4.75f}, {6.70f, 0.12f, 0.50f}, palette::facadeWhite);
    }
    for (const float x : {-7.88f, -1.42f, 1.42f, 7.88f}) {
        drawBox({x, 2.03f, 4.88f}, {0.24f, 1.85f, 0.25f}, palette::facadeWhite);
    }
    drawJersey(-6.55f, 2.02f, palette::facadeRed, palette::facadeWhite);
    drawJersey(-4.65f, 2.02f, palette::facadeWhite, palette::facadeRed);
    drawJersey(-2.75f, 2.02f, windowGlass, palette::facadeWhite);

    drawBox({4.65f, 2.64f, 4.73f}, {4.10f, 0.33f, 0.06f}, palette::facadeRed);
    for (const float x : {2.82f, 3.05f, 6.25f, 6.48f}) {
        drawBox({x, 2.64f, 4.77f}, {0.10f, 0.33f, 0.025f}, palette::facadeWhite);
    }
    drawBox({4.65f, 1.63f, 4.73f}, {4.45f, 0.09f, 0.43f}, palette::facadeWhite);
    for (const float x : {3.15f, 4.65f}) {
        drawBox({x, 1.82f, 4.74f}, {0.56f, 0.28f, 0.29f}, palette::facadeRed);
        drawBox({x, 1.71f, 4.90f}, {0.68f, 0.06f, 0.20f}, palette::steel);
    }
    {
        const ScopedMatrix ball;
        glTranslatef(6.15f, 1.92f, 4.72f);
        glColor3f(0.90f, 0.89f, 0.86f);
        citylab::shapes::sphere(0.24f, 10, 6);
    }
    drawBox({0, 1.24f, -2.95f}, {5.6f, 0.10f, 1.05f}, palette::facadeWhite);
}

void drawParking(const Footprint& parking) {
    constexpr glm::vec3 asphalt{0.27f, 0.29f, 0.32f};
    constexpr float stallWidth = 3.0f;
    constexpr float stallDepth = 5.0f;
    constexpr int stallsPerRow = 6;
    const float scale = parking.size.x / 24.0f;
    drawPad(parking, 0.12f, asphalt);
    for (const float side : {-1.0f, 1.0f}) {
        const float rowZ = parking.center.y + side * (parking.size.y * 0.5f - 3.0f * scale);
        for (int line = 0; line <= stallsPerRow; ++line) {
            const float x = parking.center.x + (line - stallsPerRow * 0.5f) * stallWidth * scale;
            drawPad({{x, rowZ}, glm::vec2{0.14f, stallDepth} * scale}, 0.14f, palette::facadeWhite);
        }
        drawPad({{parking.center.x, rowZ + side * stallDepth * 0.5f * scale},
                 glm::vec2{stallsPerRow * stallWidth, 0.14f} * scale}, 0.15f, palette::facadeWhite);
    }
}

void drawOperationsCenter(const Footprint& operations) {
    const ScopedMatrix building;
    const float scale = operations.size.x / operationsCenterSize.x;
    glTranslatef(operations.center.x, 0.0f, operations.center.y);
    glScalef(scale, scale, scale);

    drawBox({0, 0.06f, 0}, {12.0f, 0.12f, 8.0f}, palette::concrete);
    for (const auto& box : operationsObstacles) drawBox(box.center, box.size, box.color);
    drawBox({0, 3.88f, 0.06f}, {12.38f, 0.23f, 8.30f}, palette::steel);
    drawBox({0, 3.58f, 4.00f}, {12.34f, 0.55f, 0.30f}, palette::facadeRed);
    drawBox({0, 3.23f, 4.05f}, {12.33f, 0.12f, 0.41f}, palette::facadeWhite);
    drawBox({-4.05f, 2.93f, 3.84f}, {2.30f, 0.64f, 0.32f}, palette::facadeWhite);
    for (float x : {0.30f, 4.80f}) {
        drawBox({x, 1.61f, 4.03f}, {0.18f, 2.97f, 0.36f}, palette::steel);
    }

    // Glazing above a closed service bay, beside the open pedestrian entrance.
    drawBox({2.56f, 1.42f, 3.83f}, {4.36f, 2.60f, 0.19f}, palette::steel);
    for (int slat = 0; slat < 6; ++slat) {
        drawBox({2.56f, 0.28f + slat * 0.36f, 3.94f}, {4.28f, 0.045f, 0.026f}, palette::concrete);
    }
    for (float x : {1.20f, 2.56f, 3.92f}) {
        drawBox({x, 2.95f, 3.89f}, {1.24f, 0.37f, 0.125f}, windowGlass);
    }
    drawBox({-1.35f, 2.00f, 4.015f}, {2.30f, 1.04f, 0.09f}, palette::steel);
    drawBox({-1.35f, 2.00f, 4.070f}, {2.14f, 0.88f, 0.03f}, windowGlass);
    drawBox({-1.35f, 2.00f, 4.093f}, {0.06f, 0.90f, 0.035f}, palette::facadeWhite);

    {
        const ScopedMatrix door;
        const auto p = operationsDoorPivot;  // Hinge in operations center coordinates.
        glTranslatef(p.x, p.y, p.z);  // T(p)
        glRotatef(operationsDoorAngle, 0.0f, 1.0f, 0.0f);  // R
        glTranslatef(-p.x, -p.y, -p.z);  // T(-p)
        drawBox(p + glm::vec3{operationsDoorWidth * 0.5f, 1.27f, 0}, {operationsDoorWidth, 2.28f, 0.10f},
                palette::facadeRed);
        drawBox(p + glm::vec3{1.66f, 1.14f, 0.07f}, {0.13f, 0.08f, 0.10f}, palette::facadeWhite);
    }
}

}  // namespace

StadiumFacilities makeFacilities(const StadiumLayout& layout, citylab::Context& ctx) {
    const auto& office = layout.ticketOffice;
    const auto half = office.size * 0.5f;
    const float scale = office.size.x / ticketOfficeSize.x;
    ctx.addCollider({office.center.x - half.x, 0.0f, office.center.y - half.y},
                    {office.center.x + half.x, officeHeight * scale, office.center.y + half.y});
    const auto& billboard = layout.entranceBillboard;
    const float billboardScale = billboard.size.x / entranceBillboardSize.x;
    const auto postHalf = billboardPostSize * (0.5f * billboardScale);
    for (const float x : billboardPostOffsets) {
        const float postX = billboard.center.x + x * billboardScale;
        ctx.addCollider({postX - postHalf.x, 0.0f, billboard.center.y - postHalf.z},
                        {postX + postHalf.x, (0.22f + billboardPostSize.y) * billboardScale,
                         billboard.center.y + postHalf.z});
    }
    const auto& shop = layout.fanShop;
    const float shopScale = shop.size.x / fanShopSize.x;
    const glm::vec3 shopOrigin{shop.center.x, 0, shop.center.y};
    for (const auto& box : shopObstacles) {
        addBoxCollider(ctx, shopOrigin, shopScale, box);
    }
    const auto& operations = layout.operationsCenter;
    const float operationsScale = operations.size.x / operationsCenterSize.x;
    const glm::vec3 operationsOrigin{operations.center.x, 0, operations.center.y};
    for (const auto& box : operationsObstacles) {
        addBoxCollider(ctx, operationsOrigin, operationsScale, box);
    }
    addBoxCollider(ctx, operationsOrigin, operationsScale,
                   {{2.55f, 1.58f, 3.84f}, {4.50f, 2.92f, 0.32f}, palette::steel});
    const float doorAngle = glm::radians(operationsDoorAngle);
    const glm::vec3 doorDirection{std::cos(doorAngle), 0.0f, -std::sin(doorAngle)};
    const auto doorSegment = glm::abs(doorDirection * (operationsDoorWidth / 3.0f)) +
                             glm::vec3{0.10f, 2.28f, 0.10f};
    for (int i = 0; i < 3; ++i) {
        const auto center = operationsDoorPivot + glm::vec3{0.0f, 1.27f, 0.0f} +
                            doorDirection * ((i + 0.5f) * operationsDoorWidth / 3.0f);
        addBoxCollider(ctx, operationsOrigin, operationsScale, {center, doorSegment, palette::facadeRed});
    }
    const auto& tunnel = layout.playerTunnel;
    const float tunnelScale = layout.outerSize.x / 112.0f;
    const float wallThickness = 0.22f * tunnelScale;
    for (float side : {-1.0f, 1.0f}) {
        const float wallZ = tunnel.center.y + side * (tunnel.size.y + wallThickness) * 0.5f;
        const float divider = 1.4f * tunnelScale;
        addBoxCollider(ctx, layout.stadiumCenter, 1.0f,
                       {{tunnel.center.x + divider, 1.46f, wallZ},
                        {tunnel.size.x - 2.0f * divider, 2.92f, wallThickness}, palette::concrete});
        addBoxCollider(ctx, layout.stadiumCenter, 1.0f,
                       {{tunnel.center.x - 0.5f * tunnel.size.x + divider, 0.63f, wallZ},
                        {2.0f * divider, 1.26f, wallThickness}, palette::steel});
    }
    const citylab::TextureOptions signOptions{false, true, false};
    return {ctx.loadTexture("assets/ticket-office-sign.png", signOptions),
            ctx.loadTexture("assets/shahr-farsh-billboard.png", signOptions),
            ctx.loadTexture("assets/fan-shop-sign.png", signOptions)};
}

void drawFacilities(const StadiumLayout& layout, const StadiumFacilities& facilities) {
    drawParking(layout.parking);
    drawOperationsCenter(layout.operationsCenter);
    drawFanShop(layout.fanShop, facilities.fanShopSign);
    drawTicketOffice(layout.ticketOffice, facilities.ticketOfficeSign);
    drawEntranceBillboard(layout.entranceBillboard, facilities.entranceBillboardImage);
}

void drawPlayerTunnel(const StadiumLayout& layout) {
    const auto& tunnel = layout.playerTunnel;
    const float scale = layout.outerSize.x / 112.0f;
    const float wallThickness = 0.22f * scale;
    const float thresholdX = tunnel.center.x - 0.5f * tunnel.size.x;
    const float roofLength = tunnel.size.x - 2.8f * scale;
    const float roofX = tunnel.center.x + 1.4f * scale;
    drawPad(tunnel, 0.121f, palette::concrete);
    drawBox({roofX, 2.99f, tunnel.center.y}, {roofLength, 0.22f, tunnel.size.y + 2.0f * wallThickness},
            palette::steel);
    drawBox({thresholdX + 2.8f * scale, 2.85f, tunnel.center.y}, {0.18f * scale, 0.23f, tunnel.size.y},
            palette::facadeRed);
    for (float side : {-1.0f, 1.0f}) {
        const float edge = tunnel.center.y + side * tunnel.size.y * 0.5f;
        const float wallZ = edge + side * wallThickness * 0.5f;
        drawBox({roofX, 1.46f, wallZ}, {roofLength, 2.92f, wallThickness}, palette::concrete);
        drawBox({thresholdX + 1.4f * scale, 0.63f, wallZ}, {2.80f * scale, 1.26f, wallThickness},
                palette::steel);
        drawBox({tunnel.center.x, 0.99f, edge}, {tunnel.size.x, 0.14f, 0.025f}, palette::facadeRed);
    }
    for (float fraction : {-0.33f, 0.0f, 0.33f}) {
        drawBox({roofX + roofLength * fraction, 2.86f, tunnel.center.y}, {0.50f * scale, 0.035f, 0.32f * scale},
                {1.0f, 0.91f, 0.66f});
    }
}

}  // namespace team12
