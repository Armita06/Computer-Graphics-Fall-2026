#include "citylab/CityLab.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace team10 {

using citylab::PlotInfo;
namespace shapes = citylab::shapes;

namespace {

constexpr float kPi = 3.14159265359f;
constexpr float kGroundY = 0.01f;
constexpr float kDirtRoadY = 0.02f;
constexpr float kDirtRoadWidth = 7.0f;
constexpr float kRoadHalfW = kDirtRoadWidth * 0.5f;  // 3.5 m

struct RgbColor {
    float r;
    float g;
    float b;
};

constexpr RgbColor kPebblePalette[4] = {
    {0.46f, 0.34f, 0.22f},
    {0.52f, 0.48f, 0.42f},
    {0.38f, 0.29f, 0.20f},
    {0.64f, 0.56f, 0.44f},
};

float hash01(uint32_t seed) {
    seed ^= seed >> 16;
    seed *= 0x7feb352dU;
    seed ^= seed >> 15;
    seed *= 0x846ca68bU;
    seed ^= seed >> 16;
    return static_cast<float>(seed & 0x00FFFFFFU) / static_cast<float>(0x01000000U);
}

struct Color3 {
    float r;
    float g;
    float b;
};

constexpr Color3 kStonePathColor{0.62f, 0.60f, 0.56f};

// Cafe 1 (Front-left treehouse + lower glass room)
constexpr Color3 kCrimson{0.36f, 0.02f, 0.08f};
constexpr Color3 kDarkCream{0.78f, 0.68f, 0.52f};
constexpr Color3 kTimber{0.38f, 0.22f, 0.11f};

// Cafe 2 (Back-left modern wood & dark green)
constexpr Color3 kCafe2Wood{0.44f, 0.26f, 0.13f};
constexpr Color3 kDarkGreen{0.08f, 0.28f, 0.12f};
constexpr Color3 kCanopyDark{0.16f, 0.17f, 0.18f};
constexpr Color3 kHedgeGreen{0.14f, 0.42f, 0.14f};

// Parquet & foliage
constexpr Color3 kParquetLight{0.58f, 0.39f, 0.21f};
constexpr Color3 kParquetDark{0.42f, 0.26f, 0.13f};
constexpr Color3 kPineGreen{0.09f, 0.30f, 0.12f};
constexpr Color3 kCypressGreen{0.07f, 0.24f, 0.10f};
constexpr Color3 kTrunkBrown{0.32f, 0.20f, 0.10f};
constexpr Color3 kMetalDark{0.24f, 0.27f, 0.30f};

constexpr float kCafe1Tables[6][2] = {
    {-29.2f, 20.5f}, {-29.2f, 39.5f}, {-25.4f, 20.5f}, {-25.4f, 25.5f}, {-25.4f, 34.5f}, {-25.4f, 39.5f},
};

constexpr float kCafe2Tables[6][2] = {
    {-29.2f, -39.5f}, {-29.2f, -20.5f}, {-25.4f, -39.5f}, {-25.4f, -34.5f}, {-25.4f, -25.5f}, {-25.4f, -20.5f},
};

constexpr float kCafe2PatioZ[4] = {-40.5f, -34.5f, -25.5f, -19.5f};

uint32_t nextRand(uint32_t& state) {
    state = state * 1664525u + 1013904223u;
    return state;
}

float randFloat(uint32_t& state, float lo, float hi) {
    float t = static_cast<float>(nextRand(state) & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
    return lo + t * (hi - lo);
}

void drawBox(float cx, float cy, float cz, float sx, float sy, float sz, Color3 c) {
    const float hx = sx * 0.5f;
    const float hy = sy * 0.5f;
    const float hz = sz * 0.5f;

    glColor3f(c.r, c.g, c.b);
    glBegin(GL_QUADS);
    // +X
    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3f(cx + hx, cy - hy, cz + hz);
    glVertex3f(cx + hx, cy - hy, cz - hz);
    glVertex3f(cx + hx, cy + hy, cz - hz);
    glVertex3f(cx + hx, cy + hy, cz + hz);
    // -X
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glVertex3f(cx - hx, cy - hy, cz - hz);
    glVertex3f(cx - hx, cy - hy, cz + hz);
    glVertex3f(cx - hx, cy + hy, cz + hz);
    glVertex3f(cx - hx, cy + hy, cz - hz);
    // +Y
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(cx - hx, cy + hy, cz + hz);
    glVertex3f(cx + hx, cy + hy, cz + hz);
    glVertex3f(cx + hx, cy + hy, cz - hz);
    glVertex3f(cx - hx, cy + hy, cz - hz);
    // -Y
    glNormal3f(0.0f, -1.0f, 0.0f);
    glVertex3f(cx - hx, cy - hy, cz - hz);
    glVertex3f(cx + hx, cy - hy, cz - hz);
    glVertex3f(cx + hx, cy - hy, cz + hz);
    glVertex3f(cx - hx, cy - hy, cz + hz);
    // +Z
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(cx - hx, cy - hy, cz + hz);
    glVertex3f(cx + hx, cy - hy, cz + hz);
    glVertex3f(cx + hx, cy + hy, cz + hz);
    glVertex3f(cx - hx, cy + hy, cz + hz);
    // -Z
    glNormal3f(0.0f, 0.0f, -1.0f);
    glVertex3f(cx + hx, cy - hy, cz - hz);
    glVertex3f(cx - hx, cy - hy, cz - hz);
    glVertex3f(cx - hx, cy + hy, cz - hz);
    glVertex3f(cx + hx, cy + hy, cz - hz);
    glEnd();
}

void drawGlassBox(float cx, float cy, float cz, float sx, float sy, float sz) {
    const float hx = sx * 0.5f;
    const float hy = sy * 0.5f;
    const float hz = sz * 0.5f;

    glColor4f(0.68f, 0.86f, 0.94f, 0.34f);
    glBegin(GL_QUADS);
    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3f(cx + hx, cy - hy, cz + hz);
    glVertex3f(cx + hx, cy - hy, cz - hz);
    glVertex3f(cx + hx, cy + hy, cz - hz);
    glVertex3f(cx + hx, cy + hy, cz + hz);

    glNormal3f(-1.0f, 0.0f, 0.0f);
    glVertex3f(cx - hx, cy - hy, cz - hz);
    glVertex3f(cx - hx, cy - hy, cz + hz);
    glVertex3f(cx - hx, cy + hy, cz + hz);
    glVertex3f(cx - hx, cy + hy, cz - hz);

    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(cx - hx, cy - hy, cz + hz);
    glVertex3f(cx + hx, cy - hy, cz + hz);
    glVertex3f(cx + hx, cy + hy, cz + hz);
    glVertex3f(cx - hx, cy + hy, cz + hz);

    glNormal3f(0.0f, 0.0f, -1.0f);
    glVertex3f(cx + hx, cy - hy, cz - hz);
    glVertex3f(cx - hx, cy - hy, cz - hz);
    glVertex3f(cx - hx, cy + hy, cz - hz);
    glVertex3f(cx + hx, cy + hy, cz - hz);
    glEnd();
}

void drawCylinder(float cx, float bottomY, float cz, float radius, float height, int segs, Color3 c) {
    glColor3f(c.r, c.g, c.b);
    const float topY = bottomY + height;

    glBegin(GL_QUADS);
    for (int i = 0; i < segs; ++i) {
        float a0 = (2.0f * kPi * i) / segs;
        float a1 = (2.0f * kPi * (i + 1)) / segs;
        float x0 = std::cos(a0) * radius;
        float z0 = std::sin(a0) * radius;
        float x1 = std::cos(a1) * radius;
        float z1 = std::sin(a1) * radius;
        float nx = std::cos(0.5f * (a0 + a1));
        float nz = std::sin(0.5f * (a0 + a1));
        glNormal3f(nx, 0.0f, nz);
        glVertex3f(cx + x0, bottomY, cz + z0);
        glVertex3f(cx + x1, bottomY, cz + z1);
        glVertex3f(cx + x1, topY, cz + z1);
        glVertex3f(cx + x0, topY, cz + z0);
    }
    glEnd();

    glBegin(GL_TRIANGLES);
    glNormal3f(0.0f, 1.0f, 0.0f);
    for (int i = 0; i < segs; ++i) {
        float a0 = (2.0f * kPi * i) / segs;
        float a1 = (2.0f * kPi * (i + 1)) / segs;
        glVertex3f(cx, topY, cz);
        glVertex3f(cx + std::cos(a1) * radius, topY, cz + std::sin(a1) * radius);
        glVertex3f(cx + std::cos(a0) * radius, topY, cz + std::sin(a0) * radius);
    }
    glNormal3f(0.0f, -1.0f, 0.0f);
    for (int i = 0; i < segs; ++i) {
        float a0 = (2.0f * kPi * i) / segs;
        float a1 = (2.0f * kPi * (i + 1)) / segs;
        glVertex3f(cx, bottomY, cz);
        glVertex3f(cx + std::cos(a0) * radius, bottomY, cz + std::sin(a0) * radius);
        glVertex3f(cx + std::cos(a1) * radius, bottomY, cz + std::sin(a1) * radius);
    }
    glEnd();
}

void drawCone(float cx, float bottomY, float cz, float radius, float height, int segs, Color3 c) {
    glColor3f(c.r, c.g, c.b);
    const float topY = bottomY + height;

    glBegin(GL_TRIANGLES);
    for (int i = 0; i < segs; ++i) {
        float a0 = (2.0f * kPi * i) / segs;
        float a1 = (2.0f * kPi * (i + 1)) / segs;
        float mid = 0.5f * (a0 + a1);
        glNormal3f(std::cos(mid), 0.45f, std::sin(mid));
        glVertex3f(cx, topY, cz);
        glVertex3f(cx + std::cos(a1) * radius, bottomY, cz + std::sin(a1) * radius);
        glVertex3f(cx + std::cos(a0) * radius, bottomY, cz + std::sin(a0) * radius);
    }
    glNormal3f(0.0f, -1.0f, 0.0f);
    for (int i = 0; i < segs; ++i) {
        float a0 = (2.0f * kPi * i) / segs;
        float a1 = (2.0f * kPi * (i + 1)) / segs;
        glVertex3f(cx, bottomY, cz);
        glVertex3f(cx + std::cos(a0) * radius, bottomY, cz + std::sin(a0) * radius);
        glVertex3f(cx + std::cos(a1) * radius, bottomY, cz + std::sin(a1) * radius);
    }
    glEnd();
}

uint16_t glyph3x5(char ch) {
    switch (ch) {
        case 'b': return 0b100100111101111;
        case 'i': return 0b010000010010010;
        case 'E': return 0b111100111100111;
        case 'S': return 0b111100111001111;
        case 'P': return 0b111101111100100;
        case 'R': return 0b111101110101101;
        case 'O': return 0b111101101101111;
        case 'C': return 0b111100100100111;
        case 'A': return 0b010101111101101;
        case 'K': return 0b101101110101101;
        case 'L': return 0b100100100100111;
        case 'T': return 0b111010010010010;
        case 'M': return 0b101111111101101;
        case 'H': return 0b101101111101101;
        case 'U': return 0b101101101101111;
        case 'F': return 0b111100111100100;
        case 'N': return 0b101111111111101;
        case '1': return 0b010110010010111;
        case '2': return 0b111001111100111;
        case '3': return 0b111001111001111;
        case '4': return 0b101101111001001;
        case '+': return 0b000010111010000;
        case '.': return 0b000000000000010;
        case 'D': return 0b110101101101110;  // Rounded right edge: 110 / 101 / 101 / 101 / 110
        case 'I': return 0b111010010010111;  // Clean serif I:     111 / 010 / 010 / 010 / 111
        case 'B': return 0b110101110101110;  // Two-loop B:      110 / 101 / 110 / 101 / 110
        case 'Z': return 0b111001010100111;  // 111 / 001 / 010 / 100 / 111
        case 'Y': return 0b101101010010010;  // 101 / 101 / 010 / 010 / 010
        default: return 0;
    }
}

void drawText3x5FacingPlusX(const char* text, float x, float topY, float startZ, float px, float depth, Color3 c) {
    float cursorZ = startZ;
    for (const char* p = text; *p != '\0'; ++p) {
        uint16_t mask = glyph3x5(*p);
        if (mask != 0) {
            for (int r = 0; r < 5; ++r) {
                for (int col = 0; col < 3; ++col) {
                    int bit = (4 - r) * 3 + (2 - col);
                    if ((mask >> bit) & 1) {
                        drawBox(x, topY - r * px, cursorZ - col * px, depth, px * 0.92f, px * 0.92f, c);
                    }
                }
            }
        }
        cursorZ -= px * 4.0f;
    }
}

void drawText3x5FacingMinusX(const char* text, float x, float topY, float startZ, float px, float depth, Color3 c) {
    float cursorZ = startZ;
    for (const char* p = text; *p != '\0'; ++p) {
        uint16_t mask = glyph3x5(*p);
        if (mask != 0) {
            for (int r = 0; r < 5; ++r) {
                for (int col = 0; col < 3; ++col) {
                    int bit = (4 - r) * 3 + (2 - col);
                    if ((mask >> bit) & 1) {
                        drawBox(x, topY - r * px, cursorZ + col * px, depth, px * 0.92f, px * 0.92f, c);
                    }
                }
            }
        }
        cursorZ += px * 4.0f;
    }
}



void drawParquetFloor(float minX, float maxX, float minZ, float maxZ, float y) {
    const float plankW = 3.0f;
    const float plankL = 4.0f;
    int ix = 0;
    for (float x = minX; x < maxX - 0.01f; x += plankW, ++ix) {
        float w = std::min(plankW, maxX - x);
        int iz = 0;
        for (float z = minZ; z < maxZ - 0.01f; z += plankL, ++iz) {
            float l = std::min(plankL, maxZ - z);
            Color3 c = ((ix + iz) % 2 == 0) ? kParquetLight : kParquetDark;
            drawBox(x + w * 0.5f, y, z + l * 0.5f, w - 0.02f, 0.03f, l - 0.02f, c);
        }
    }
}
void drawCafeChair(Color3 seatCol, Color3 backCol) {
    const float seatY = 0.48f;
    const float seatW = 0.52f;
    const float seatD = 0.52f;
    const float legH = 0.48f;
    const float legT = 0.055f;

    // Non-uniformly scaled seat
    glColor3f(seatCol.r, seatCol.g, seatCol.b);
    glPushMatrix();
    glTranslatef(0.0f, seatY - 0.03f, 0.0f);
    glScalef(seatW, 0.06f, seatD);
    shapes::box(1.0f, 1.0f, 1.0f);
    glPopMatrix();

    // Four legs
    glColor3f(kMetalDark.r, kMetalDark.g, kMetalDark.b);
    const float ox = seatW * 0.38f;
    const float oz = seatD * 0.38f;
    const float legPos[4][2] = {{-ox, -oz}, {ox, -oz}, {-ox, oz}, {ox, oz}};
    for (const auto& lp : legPos) {
        glPushMatrix();
        glTranslatef(lp[0], legH * 0.5f, lp[1]);
        shapes::box(legT, legH, legT);
        glPopMatrix();
    }

    // Backrest
    glColor3f(backCol.r, backCol.g, backCol.b);
    glPushMatrix();
    glTranslatef(0.0f, seatY + 0.25f, -seatD * 0.43f);
    shapes::box(seatW, 0.44f, 0.05f);
    glPopMatrix();
}

void drawCafeTable(Color3 topCol) {
    const float topY = 0.78f;
    const float baseW = 2.0f;

    glColor3f(kMetalDark.r, kMetalDark.g, kMetalDark.b);
    glPushMatrix();
    glTranslatef(0.0f, 0.025f, 0.0f);
    shapes::box(baseW, 0.05f, baseW);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, topY * 0.5f, 0.0f);
    shapes::box(0.09f, topY, 0.09f);
    glPopMatrix();

    glColor3f(topCol.r, topCol.g, topCol.b);
    glPushMatrix();
    glTranslatef(0.0f, topY, 0.0f);
    shapes::box(2.65f, 0.06f, 3.15f);
    glPopMatrix();
}

void rotateAroundPoint(float px, float py, float pz,
                       float angleDeg, float ax, float ay, float az) {
    glTranslatef(px, py, pz);
    glRotatef(angleDeg, ax, ay, az);
    glTranslatef(-px, -py, -pz);
}

void drawGrassTableSet(bool withUmbrella, int variantIdx) {
    const Color3 tablePalette[3] = {kDarkCream, kCafe2Wood, kStonePathColor};
    const Color3 seatPalette[3]  = {kTimber, kDarkGreen, kCrimson};
    const Color3 backPalette[3]  = {kDarkGreen, kTimber, kDarkCream};

    const Color3 topCol  = tablePalette[variantIdx % 3];
    const Color3 seatCol = seatPalette[(variantIdx + 1) % 3];
    const Color3 backCol = backPalette[(variantIdx + 2) % 3];

    drawCafeTable(topCol);

    // Four chairs spaced outside the 1.65 x 1.15 tabletop so none clip inside
    const float chairPlacements[4][4] = {
        {-1.12f, -0.28f,  90.0f, 0.0f},
        {-1.12f,  0.28f,  90.0f, 0.0f},
        { 1.12f, -0.28f, -90.0f, 0.0f},
        { 1.12f,  0.28f, -90.0f, 0.0f},
    };

    for (const auto& cp : chairPlacements) {
        glPushMatrix();
        glTranslatef(cp[0], 0.0f, cp[1]);
        glRotatef(cp[2], 0.0f, 1.0f, 0.0f);
        drawCafeChair(seatCol, backCol);
        glPopMatrix();
    }

    if (withUmbrella) {
        glColor3f(kTrunkBrown.r, kTrunkBrown.g, kTrunkBrown.b);
        glPushMatrix();
        glTranslatef(0.0f, 1.25f, -0.75f);
        shapes::box(0.07f, 2.50f, 0.07f);
        glPopMatrix();

        glColor3f(backCol.r, backCol.g, backCol.b);
        glPushMatrix();
        rotateAroundPoint(0.0f, 2.45f, -0.75f, 16.0f, 1.0f, 0.0f, 0.0f);
        glTranslatef(0.0f, 2.45f, 0.0f);
        shapes::box(2.20f, 0.06f, 1.90f);
        glPopMatrix();
    }
}

void drawTableAndChairs(float cx, float y, float cz, Color3 tableTop, Color3 seatColor, Color3 backrestColor) {
    drawCylinder(cx, y, cz, 0.07f, 0.72f, 6, kTimber);
    drawBox(cx, y + 0.74f, cz, 1.15f, 0.06f, 1.15f, tableTop);

    const float dz[2] = {-0.95f, 0.95f};
    for (int i = 0; i < 2; ++i) {
        float z = cz + dz[i];
        drawBox(cx, y + 0.44f, z, 0.46f, 0.06f, 0.46f, seatColor);
        drawBox(cx - 0.19f, y + 0.22f, z - 0.19f, 0.05f, 0.44f, 0.05f, kTimber);
        drawBox(cx + 0.19f, y + 0.22f, z - 0.19f, 0.05f, 0.44f, 0.05f, kTimber);
        drawBox(cx - 0.19f, y + 0.22f, z + 0.19f, 0.05f, 0.44f, 0.05f, kTimber);
        drawBox(cx + 0.19f, y + 0.22f, z + 0.19f, 0.05f, 0.44f, 0.05f, kTimber);
        float backZ = (i == 0) ? (z - 0.20f) : (z + 0.20f);
        drawBox(cx, y + 0.72f, backZ, 0.46f, 0.50f, 0.06f, backrestColor);
    }
}

void drawBench(float cx, float y, float cz, float length, bool alongZ, bool faceMinusX = false) {
    if (alongZ) {
        drawBox(cx, y + 0.45f, cz, 0.55f, 0.07f, length, kTimber);
        float backOffset = faceMinusX ? 0.23f : -0.23f;
        drawBox(cx + backOffset, y + 0.74f, cz, 0.07f, 0.42f, length, kTimber);
        drawBox(cx, y + 0.22f, cz - length * 0.4f, 0.48f, 0.44f, 0.08f, kMetalDark);
        drawBox(cx, y + 0.22f, cz + length * 0.4f, 0.48f, 0.44f, 0.08f, kMetalDark);
    } else {
        drawBox(cx, y + 0.45f, cz, length, 0.07f, 0.55f, kTimber);
        drawBox(cx, y + 0.74f, cz - 0.23f, length, 0.42f, 0.07f, kTimber);
        drawBox(cx - length * 0.4f, y + 0.22f, cz, 0.08f, 0.44f, 0.48f, kMetalDark);
        drawBox(cx + length * 0.4f, y + 0.22f, cz, 0.08f, 0.44f, 0.48f, kMetalDark);
    }
}

void drawPineTree(float x, float z, float scale) {
    drawCylinder(x, kGroundY, z, 0.28f * scale, 2.2f * scale, 6, kTrunkBrown);
    drawCone(x, kGroundY + 1.8f * scale, z, 1.8f * scale, 2.8f * scale, 7, kPineGreen);
    drawCone(x, kGroundY + 3.4f * scale, z, 1.4f * scale, 2.5f * scale, 7, kPineGreen);
    drawCone(x, kGroundY + 4.8f * scale, z, 0.95f * scale, 2.1f * scale, 7, kPineGreen);
}

void drawCypressTree(float x, float z, float scale) {
    drawCylinder(x, kGroundY, z, 0.22f * scale, 1.6f * scale, 6, kTrunkBrown);
    drawCone(x, kGroundY + 1.3f * scale, z, 1.05f * scale, 6.2f * scale, 7, kCypressGreen);
}

void drawFlowerCluster(float x, float z, uint32_t& rng) {
    drawBox(x, kGroundY + 0.14f, z, 0.70f, 0.28f, 0.70f, kHedgeGreen);
    const Color3 petals[3] = {
        {0.92f, 0.25f, 0.35f},
        {0.96f, 0.80f, 0.22f},
        {0.85f, 0.45f, 0.90f},
    };
    for (int i = 0; i < 4; ++i) {
        float fx = x + randFloat(rng, -0.25f, 0.25f);
        float fz = z + randFloat(rng, -0.25f, 0.25f);
        drawBox(fx, kGroundY + 0.32f, fz, 0.14f, 0.12f, 0.14f, petals[i % 3]);
    }
    
}

void drawFirewoodStack(float cx, float baseY, float cz) {
    // Bottom layer: 3 horizontal split logs side-by-side along X
    drawBox(cx, baseY + 0.07f, cz - 0.22f, 1.15f, 0.14f, 0.16f, kTrunkBrown);
    drawBox(cx, baseY + 0.07f, cz,          1.15f, 0.14f, 0.16f, kCafe2Wood);
    drawBox(cx, baseY + 0.07f, cz + 0.22f, 1.15f, 0.14f, 0.16f, kTrunkBrown);

    // Second layer: 2 slightly shorter logs stacked on top
    drawBox(cx, baseY + 0.21f, cz - 0.11f, 1.00f, 0.14f, 0.16f, kCafe2Wood);
    drawBox(cx, baseY + 0.21f, cz + 0.11f, 1.00f, 0.14f, 0.16f, kTrunkBrown);

    // Top log
    drawBox(cx, baseY + 0.35f, cz,          0.85f, 0.14f, 0.16f, kCafe2Wood);
}
void drawRightCafeBuilding(float centerZ, int cafeStyle, Color3 wallCol, Color3 trimCol, Color3 accentCol, const char* signText) {
    const float minX = 22.5f;
    const float maxX = 36.5f;
    const float midX = (minX + maxX) * 0.5f;  // 29.5f
    const float widthX = maxX - minX;         // 14.0f
    const float depthZ = 22.0f;
    const float minZ = centerZ - depthZ * 0.5f;
    const float maxZ = centerZ + depthZ * 0.5f;
    const float wallH = 4.0f;

    // Stone entrance apron facing -x toward the tables
    drawBox(minX - 1.35f, 0.03f, centerZ, 2.7f, 0.06f, depthZ + 1.2f, kStonePathColor);

    // Parquet interior floor
    drawParquetFloor(minX + 0.15f, maxX - 0.15f, minZ + 0.15f, maxZ - 0.15f, 0.03f);

    // Back (+x) and side (+z / -z) walls
    drawBox(maxX, wallH * 0.5f, centerZ, 0.26f, wallH, depthZ, wallCol);
    drawBox(midX, wallH * 0.5f, maxZ, widthX, wallH, 0.26f, wallCol);
    drawBox(midX, wallH * 0.5f, minZ, widthX, wallH, 0.26f, wallCol);

    // Front (-x) wall pillars framing the doorway and storefront windows
    for (float pz : {minZ + 0.15f, centerZ - 4.8f, centerZ - 1.3f, centerZ + 1.3f, centerZ + 4.8f, maxZ - 0.15f}) {
        drawBox(minX, wallH * 0.5f, pz, 0.28f, wallH, 0.28f, trimCol);
    }
    drawBox(minX, 0.45f, centerZ - 6.1f, 0.24f, 0.90f, 9.2f, wallCol);
    drawBox(minX, 0.45f, centerZ + 6.1f, 0.24f, 0.90f, 9.2f, wallCol);
    drawBox(minX, 3.45f, centerZ, 0.30f, 1.10f, depthZ, trimCol);

    // Tilted front awning facing -x (shorter z span and lower/clearer pivot so it won't clip trim or hoods)
    glPushMatrix();
    rotateAroundPoint(minX - 0.10f, 2.82f, centerZ, 18.0f, 0.0f, 0.0f, 1.0f);
    drawBox(minX - 0.95f, 2.82f, centerZ, 1.75f, 0.08f, depthZ - 3.6f, accentCol);
    glPopMatrix();

    // Roof slab & parapet
    drawBox(midX - 0.2f, wallH + 0.18f, centerZ, widthX + 0.9f, 0.36f, depthZ + 0.8f, trimCol);
    drawBox(midX, wallH + 0.65f, centerZ, widthX - 1.2f, 0.60f, depthZ - 1.6f, accentCol);

    // Sign facing -x toward the outdoor tables
    drawText3x5FacingMinusX(signText, minX - 0.20f, 3.82f, centerZ - 4.2f, 0.12f, 0.06f, kDarkCream);

    // Interior service counter near back (+x) wall & 8 indoor table-and-chair sets
    drawBox(maxX - 3.0f, 0.55f, centerZ, 1.30f, 1.10f, 6.8f, accentCol);
    drawBox(maxX - 3.0f, 1.12f, centerZ, 1.45f, 0.08f, 7.0f, kDarkCream);
    for (float tx : {midX - 4.2f, midX - 1.4f}) {
        for (float dz : {-7.5f, -3.5f, 3.5f, 7.5f}) {
            drawTableAndChairs(tx, 0.04f, centerZ + dz, kDarkCream, trimCol, accentCol);
        }
    }

    if (cafeStyle == 1) {
        // ROASTED BEANS: twin window hoods clear of the front awning, roaster drum + stack inside
        for (float wz : {centerZ - 6.1f, centerZ + 6.1f}) {
            drawBox(minX - 0.85f, 3.18f, wz, 1.20f, 0.09f, 3.8f, accentCol);
            drawBox(minX - 1.40f, 2.98f, wz, 0.09f, 0.40f, 3.8f, trimCol);
        }
        drawCylinder(maxX - 3.0f, 1.16f, centerZ - 2.2f, 0.52f, 0.90f, 8, kMetalDark);
        drawCylinder(maxX - 3.0f, 2.06f, centerZ - 2.2f, 0.16f, 1.50f, 6, trimCol);
        drawBox(maxX - 3.0f, 1.38f, centerZ + 2.0f, 0.80f, 0.44f, 1.25f, kTrunkBrown);
    } else if (cafeStyle == 2) {
        // CAMPFIRE CAFE: uses the default entrance apron (no stacked porch), porch roof, 1-person tables, outer fire
        const float porchRoofX = minX - 2.4f;
        const float porchRoofW = 4.8f;
        const float porchSpanZ = depthZ - 2.2f;  // 19.8f along z

        // Porch roof & support posts
        drawBox(porchRoofX, 2.95f, centerZ, porchRoofW, 0.12f, porchSpanZ, trimCol);
        for (float pz : {minZ + 1.6f, maxZ - 1.6f}) {
            drawBox(minX - 4.6f, 1.50f, pz, 0.24f, 3.0f, 0.24f, kTrunkBrown);
        }

        // 1-person tables closer to the building front (-x), clear of the doorway at centerZ
        for (float tz : {centerZ - 7.5f, centerZ - 4.0f, centerZ + 4.0f, centerZ + 7.5f}) {
            const float tableX = minX - 1.15f;
            drawCylinder(tableX, 0.06f, tz, 0.06f, 0.72f, 6, kTimber);
            drawBox(tableX, 0.78f, tz, 0.95f, 0.06f, 0.95f, kDarkCream);
            // Single chair on the -x side facing the table
            drawBox(tableX - 0.68f, 0.48f, tz, 0.44f, 0.06f, 0.44f, trimCol);
            drawBox(tableX - 0.88f, 0.76f, tz, 0.06f, 0.48f, 0.44f, accentCol);
            for (float lx : {-0.84f, -0.52f}) {
                for (float lz : {-0.18f, 0.18f}) {
                    drawBox(tableX + lx, 0.26f, tz + lz, 0.05f, 0.44f, 0.05f, kTimber);
                }
            }
        }
        

        // Campfire farther from the cafe (-x), dark ring (no white), and stacked wood logs
        const float fireX = minX - 7.4f;
        // Neat stacked firewood logs beside the campfire area (clear of fire ring and tables)
        drawFirewoodStack(fireX, 0.02f, centerZ - 2.6f);
        drawFirewoodStack(fireX, 0.02f, centerZ + 2.6f);
        drawCylinder(fireX, 0.03f, centerZ, 1.25f, 0.06f, 8, kMetalDark);
        drawBox(fireX - 0.34f, 0.17f, centerZ - 0.10f, 0.95f, 0.16f, 0.18f, kTrunkBrown);
        drawBox(fireX + 0.30f, 0.17f, centerZ + 0.12f, 0.95f, 0.16f, 0.18f, kTrunkBrown);
        drawBox(fireX, 0.21f, centerZ - 0.26f, 0.20f, 0.16f, 0.95f, kTrunkBrown);
        drawBox(fireX, 0.21f, centerZ + 0.26f, 0.20f, 0.16f, 0.95f, kTrunkBrown);
        drawBox(fireX - 0.12f, 0.35f, centerZ, 0.75f, 0.15f, 0.17f, kTrunkBrown);
        drawBox(fireX + 0.12f, 0.37f, centerZ + 0.06f, 0.17f, 0.15f, 0.75f, kTrunkBrown);
        drawBox(fireX, 0.51f, centerZ, 0.36f, 0.34f, 0.36f, {0.95f, 0.42f, 0.12f});
        drawBox(fireX, 0.71f, centerZ, 0.18f, 0.26f, 0.18f, {0.98f, 0.78f, 0.20f});
    } else if (cafeStyle == 3) {
        // THE COZY CORNER: raised non-flickering rug and corner post
        drawBox(midX - 1.5f, 0.052f, centerZ, 5.2f, 0.016f, 12.0f, accentCol);
        drawBox(minX - 2.2f, 1.55f, minZ + 1.1f, 0.26f, 3.10f, 0.26f, trimCol);
        drawBox(minX - 2.2f, 3.15f, minZ + 1.1f, 0.65f, 0.35f, 0.65f, accentCol);
    }
}

}  // namespace

class MyZone final : public citylab::Zone {
public:
    ~MyZone() override {
        if (scenery_ != 0) glDeleteLists(scenery_, 1);
        if (glassList_ != 0) glDeleteLists(glassList_, 1);
    }

    void init(citylab::Context& ctx) override {
        const auto& plot = ctx.plot();
        halfW_ = plot.width * 0.5f;
        halfD_ = plot.depth * 0.5f;

        colliders_.clear();
        leftProps_.clear();
        rightProps_.clear();
        generateLeftSideProps();
        generateRightSideProps();
        generateRightSideTrees();
        registerColliders();

        for (const auto& box : colliders_) {
            ctx.addCollider(box.min, box.max);
        }

        scenery_ = glGenLists(1);
        glNewList(scenery_, GL_COMPILE);
        buildOpaqueScene(plot);
        glEndList();

        glassList_ = glGenLists(1);
        glNewList(glassList_, GL_COMPILE);
        buildGlassScene();
        glEndList();
    }

    void update(const citylab::Frame& frame) override {
        (void)frame;
        const float target = doorsOpen_ ? 90.0f : 0.0f;
        const float step = 4.0f;
        if (doorAngle_ < target) {
            doorAngle_ = std::min(target, doorAngle_ + step);
        } else if (doorAngle_ > target) {
            doorAngle_ = std::max(target, doorAngle_ - step);
        }
    }

    void draw(const citylab::Context& ctx) const override {
        (void)ctx;
        if (scenery_ != 0) glCallList(scenery_);

        drawAnimatedDoor(-22.5f, 0.03f, 30.0f, 2.35f, 2.55f, kCrimson);
        drawAnimatedDoor(-22.5f, 3.23f, 30.0f, 2.35f, 2.65f, kCrimson);
        drawAnimatedDoor(-22.5f, 0.03f, -30.0f, 2.35f, 2.75f, kDarkGreen);

        if (glassList_ != 0) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
            glCallList(glassList_);
            glDepthMask(GL_TRUE);
            glDisable(GL_BLEND);
        }

        drawAnimatedDoor(22.5f, 0.03f,  30.0f, 2.35f, 2.85f, kCrimson);
        drawAnimatedDoor(22.5f, 0.03f,   0.0f, 2.35f, 2.85f, kDarkGreen);
        drawAnimatedDoor(22.5f, 0.03f, -30.0f, 2.35f, 2.85f, kCrimson);
    }

    void reset() override {
        doorsOpen_ = false;
        doorAngle_ = 0.0f;
    }

    void onKey(int key) override {
        if (key == 'o' || key == 'O') {
            doorsOpen_ = !doorsOpen_;
        }
    }

private:
    struct AABB {
        glm::vec3 min;
        glm::vec3 max;
    };

    struct RightProp {
        float x{0.0f};
        float y{0.0f};
        float z{0.0f};
        float w{1.5f};
        float h{1.1f};
        float d{1.5f};
        float yawDeg{0.0f};
        int row{1};
        bool hasUmbrella{false};
        bool isPlanter{false};
    };

    enum class PropKind { Bench, TableSet, PineTree, CypressTree, Flower };

    struct LeftProp {
        PropKind kind;
        float x;
        float z;
        float param;
        bool flag;
    };

    float halfW_ = 40.0f;
    float halfD_ = 50.0f;
    GLuint scenery_ = 0;
    GLuint glassList_ = 0;
    bool doorsOpen_ = false;
    float doorAngle_ = 0.0f;
    std::vector<AABB> colliders_;
    std::vector<LeftProp> leftProps_;
    std::vector<RightProp> rightProps_;

    struct RightTree {
        bool isPine{true};
        float x{0.0f};
        float z{0.0f};
        float scale{1.2f};
    };
    std::vector<RightTree> rightTrees_;
    
    void drawGroundAndRoad(const PlotInfo& plot) const {
        glColor3f(0.14f, 0.30f, 0.10f);
        glPushMatrix();
        glTranslatef(0.0f, kGroundY, 0.0f);
        shapes::plane(plot.width, plot.depth);
        glPopMatrix();

        glColor3f(0.34f, 0.30f, 0.27f);
        glPushMatrix();
        glTranslatef(0.0f, kDirtRoadY, 0.0f);
        shapes::plane(kDirtRoadWidth, plot.depth);
        glPopMatrix();
    }

    void addBoxCollider(float cx, float minY, float cz, float sx, float sy, float sz) {
        colliders_.push_back({
            {cx - sx * 0.5f, minY, cz - sz * 0.5f},
            {cx + sx * 0.5f, minY + sy, cz + sz * 0.5f},
        });
    }

    void drawAnimatedDoor(float x, float bottomY, float centerZ, float width, float height, Color3 color) const {
        const float hingeZ = centerZ - width * 0.5f;
        glPushMatrix();
        glTranslatef(x, bottomY, hingeZ);
        glRotatef(-doorAngle_, 0.0f, 1.0f, 0.0f);
        drawBox(0.0f, height * 0.5f, width * 0.5f, 0.10f, height, width, color);
        drawBox(0.08f, height * 0.48f, width * 0.85f, 0.05f, 0.35f, 0.06f, kDarkCream);
        glPopMatrix();
    }

    bool isClearForLeftProp(float x, float z, float margin) const {
        if (x > -kRoadHalfW - margin || x < -halfW_ + margin) return false;
        if (z < -halfD_ + margin || z > halfD_ - margin) return false;
        if (x > -39.0f && x < -11.0f && z > 14.5f && z < 45.5f) return false;
        if (x > -16.0f && x < -4.0f && z > 31.0f && z < 38.5f) return false;
        if (z > 28.0f && z < 32.0f) return false;
        if (x > -39.0f && x < -13.5f && z > -45.5f && z < -14.5f) return false;
        if (z > -32.0f && z < -28.0f) return false;
        if (x > -17.0f && x < -8.0f && z > -6.8f && z < 6.5f) return false;
        return true;
    }

    void generateLeftSideProps() {
        leftProps_.clear();

        const float cafe1Trees[][3] = {
            {-28.0f, 12.5f, 1.35f},
            {-9.0f,  23.0f, 1.20f},
        };
        for (int i = 0; i < 2; ++i) {
            leftProps_.push_back({(i % 2 == 0) ? PropKind::PineTree : PropKind::CypressTree,
                                  cafe1Trees[i][0], cafe1Trees[i][1], cafe1Trees[i][2], false});
        }

        uint32_t rng = 987654u;
        int placedBenches = 0;
        int placedSets = 0;
        int placedTrees = 0;
        int placedFlowers = 0;

        for (int attempt = 0; attempt < 500; ++attempt) {
            float x = randFloat(rng, -38.5f, -5.2f);
            float z = randFloat(rng, -47.5f, 47.5f);
            if (!isClearForLeftProp(x, z, 1.6f)) continue;

            if (placedBenches < 7) {
                bool tooClose = false;
                for (const auto& existing : leftProps_) {
                    float dx = existing.x - x;
                    float dz = existing.z - z;
                    if (dx * dx + dz * dz < 3.4f * 3.4f) {
                        tooClose = true;
                        break;
                    }
                }
                if (tooClose) continue;

                leftProps_.push_back({PropKind::Bench, x, z, 2.2f, (placedBenches % 2 == 0)});
                ++placedBenches;
            } else if (placedSets < 6) {
                bool tooClose = false;
                for (const auto& existing : leftProps_) {
                    float dx = existing.x - x;
                    float dz = existing.z - z;
                    if (dx * dx + dz * dz < 3.8f * 3.8f) {
                        tooClose = true;
                        break;
                    }
                }
                if (tooClose) continue;

                leftProps_.push_back({PropKind::TableSet, x, z, 1.0f, false});
                ++placedSets;
            } else if (placedTrees < 8) {
                bool tooClose = false;
                for (const auto& existing : leftProps_) {
                    float dx = existing.x - x;
                    float dz = existing.z - z;
                    float minDist = (existing.kind == PropKind::PineTree || existing.kind == PropKind::CypressTree)
                                        ? 5.5f
                                        : 3.2f;
                    if (dx * dx + dz * dz < minDist * minDist) {
                        tooClose = true;
                        break;
                    }
                }
                if (tooClose) continue;

                float sc = randFloat(rng, 1.15f, 1.65f);
                leftProps_.push_back(
                    {(placedTrees % 2 == 0) ? PropKind::PineTree : PropKind::CypressTree, x, z, sc, false});
                ++placedTrees;
            } else if (placedFlowers < 14) {
                bool nearProp = false;
                for (const auto& existing : leftProps_) {
                    float dx = existing.x - x;
                    float dz = existing.z - z;
                    if (dx * dx + dz * dz < 2.4f * 2.4f) {
                        nearProp = true;
                        break;
                    }
                }
                if (nearProp) continue;
                leftProps_.push_back({PropKind::Flower, x, z, 1.0f, false});
                ++placedFlowers;
            } else {
                break;
            }
        }
    }
    bool isClearForRightProp(float x, float z, float margin) const {
        if (x < kRoadHalfW + margin || x > halfW_ - margin) return false;
        if (z < -halfD_ + margin || z > halfD_ - margin) return false;
        return true;
    }

    void generateRightSideProps() {
        const float roadRightEdge = kRoadHalfW;  // +3.5 m
        const float grassBandWidth = halfW_ - roadRightEdge;
        if (grassBandWidth < 7.0f) return;

        // Row 1 closer to the road; Row 2 further +x toward the cafe side
        const float row1X = roadRightEdge + std::min(4.8f, grassBandWidth * 0.40f);
        const float row2X = roadRightEdge + std::min(8.6f, grassBandWidth * 0.68f);

        const float startZ = halfD_ - 10.0f;
        const float endZ = -halfD_ + 10.0f;
        const float stepZ = 20.0f;

        uint32_t rng = 135791u;
        int idx = 0;
        for (float z = startZ; z >= endZ; z -= stepZ, ++idx) {
            // First row table
            const float jitter1 = randFloat(rng, -0.25f, 0.25f);
            const float yaw1 = randFloat(rng, -14.0f, 14.0f);
            if (isClearForRightProp(row1X + jitter1, z, 1.8f)) {
                RightProp t1;
                t1.x = row1X + jitter1;
                t1.y = kGroundY;
                t1.z = z;
                t1.w = 2.8f;
                t1.h = 1.15f;
                t1.d = 2.0f;
                t1.yawDeg = yaw1;
                t1.row = 1;
                t1.hasUmbrella = (idx % 2 == 0);
                t1.isPlanter = false;
                rightProps_.push_back(t1);
            }

            // Second row table shifted by half a step along z so it sits in the gap
            const float z2 = z - stepZ * 0.5f;
            const float jitter2 = randFloat(rng, -0.25f, 0.25f);
            const float yaw2 = randFloat(rng, -14.0f, 14.0f);
            if (z2 >= endZ && isClearForRightProp(row2X + 2.0 + jitter2, z2, 1.8f)) {
                RightProp t2;
                t2.x = row2X + 2.0 + jitter2;
                t2.y = kGroundY;
                t2.z = z2;
                t2.w = 2.8f;
                t2.h = 1.15f;
                t2.d = 2.0f;
                t2.yawDeg = yaw2;
                t2.row = 2;
                t2.hasUmbrella = (idx % 2 == 1);
                t2.isPlanter = false;
                rightProps_.push_back(t2);
            }
        }
    }

    bool isClearForRightTree(float x, float z, float margin) const {
        if (x < kRoadHalfW + margin || x > halfW_ - margin) return false;
        if (z < -halfD_ + margin || z > halfD_ - margin) return false;

        // Keep clear of the 3 right-side cafe buildings (x in [19.5, 37.5], z around 30, 0, -30)
        for (float cz : {30.0f, 0.0f, -30.0f}) {
            if (x > 19.0f && x < 37.5f && std::abs(z - cz) < 12.2f) return false;
        }

        // Keep clear of Campfire Cafe porch posts & outdoor campfire ring
        if (x > 13.2f && x < 22.8f && std::abs(z) < 10.5f) return false;

        // Keep clear of right-side patio table sets
        for (const auto& prop : rightProps_) {
            float dx = prop.x - x;
            float dz = prop.z - z;
            if (dx * dx + dz * dz < 3.6f * 3.6f) return false;
        }
        return true;
    }

    void generateRightSideTrees() {
        rightTrees_.clear();
        const float fixedRightTrees[][4] = {
            // {isPine (1/0), x, z, scale}
            {1.0f, 14.5f,  43.0f, 1.30f},
            {0.0f, 15.0f,  15.5f, 1.20f},
            {0.0f, 15.0f, -15.5f, 1.25f},
            {1.0f, 14.5f, -43.0f, 1.35f},
        };
        for (const auto& ft : fixedRightTrees) {
            if (isClearForRightTree(ft[1], ft[2], 1.2f)) {
                rightTrees_.push_back({ft[0] > 0.5f, ft[1], ft[2], ft[3]});
            }
        }

        uint32_t rng = 551122u;
        int placed = 0;
        for (int attempt = 0; attempt < 180 && placed < 4; ++attempt) {
            float x = randFloat(rng, 6.2f, 18.5f);
            float z = randFloat(rng, -46.0f, 46.0f);
            if (!isClearForRightTree(x, z, 1.6f)) continue;

            bool tooClose = false;
            for (const auto& existing : rightTrees_) {
                float dx = existing.x - x;
                float dz = existing.z - z;
                if (dx * dx + dz * dz < 6.5f * 6.5f) {
                    tooClose = true;
                    break;
                }
            }
            if (tooClose) continue;

            rightTrees_.push_back({(placed % 2 == 0), x, z, randFloat(rng, 1.10f, 1.50f)});
            ++placed;
        }
    }

    void registerColliders() {
        colliders_.clear();
        for (const auto& tree : rightTrees_) {
            addBoxCollider(tree.x, 0.0f, tree.z, 0.90f * tree.scale, 2.2f, 0.90f * tree.scale);
        }
        // --- Cafe 1 (Front-left: x in [-37.5, -22.5], z in [16, 44]) ---
        addBoxCollider(-37.4f, 0.0f, 30.0f, 0.3f, 3.1f, 28.0f);
        addBoxCollider(-30.0f, 0.0f, 43.9f, 15.0f, 3.1f, 0.3f);
        addBoxCollider(-30.0f, 0.0f, 16.1f, 15.0f, 3.1f, 0.3f);
        addBoxCollider(-22.5f, 0.0f, 22.4f, 0.3f, 3.1f, 12.8f);
        addBoxCollider(-22.5f, 0.0f, 37.6f, 0.3f, 3.1f, 12.8f);

        addBoxCollider(-28.6f, 3.05f, 30.0f, 17.8f, 0.18f, 28.0f);

        const float stairZ = 34.8f;
        const float stairStartX = -12.0f;
        const float stairEndX = -19.8f;
        const int steps = 12;
        const float stepRun = (stairStartX - stairEndX) / steps;
        const float stepRise = 3.20f / steps;
        for (int i = 0; i < steps; ++i) {
            float sx = stairStartX - (i + 0.5f) * stepRun;
            float sy = (i + 1) * stepRise;
            addBoxCollider(sx, 0.0f, stairZ, stepRun + 0.12f, sy, 2.5f);
        }

        // Upper Cafe 1 walls & balcony planters/flowers
        addBoxCollider(-37.4f, 3.2f, 30.0f, 0.3f, 4.0f, 28.0f);
        addBoxCollider(-30.0f, 3.2f, 43.9f, 15.0f, 4.0f, 0.3f);
        addBoxCollider(-30.0f, 3.2f, 16.1f, 15.0f, 4.0f, 0.3f);
        addBoxCollider(-22.5f, 3.2f, 22.4f, 0.3f, 4.0f, 12.8f);
        addBoxCollider(-22.5f, 3.2f, 37.6f, 0.3f, 4.0f, 12.8f);
        for (float z = 17.2f; z <= 42.8f; z += 2.2f) {
            if (z > 32.5f && z < 37.1f) continue;
            addBoxCollider(-20.1f, 3.20f, z, 0.65f, 0.85f, 1.90f);
        }

        // Cafe 1 counters & ALL tables/chairs (lower + upper)
        addBoxCollider(-34.2f, 0.0f, 30.0f, 1.4f, 1.1f, 7.0f);
        addBoxCollider(-34.2f, 3.2f, 30.0f, 1.4f, 1.1f, 7.0f);
        for (const auto& t : kCafe1Tables) {
            addBoxCollider(t[0], 0.0f, t[1], 1.30f, 0.85f, 2.35f);
            addBoxCollider(t[0], 3.20f, t[1], 1.30f, 0.85f, 2.35f);
        }

        // --- Cafe 2 (Back-left: x in [-37.5, -22.5], z in [-44, -16]) ---
        addBoxCollider(-37.4f, 0.0f, -30.0f, 0.3f, 4.2f, 28.0f);
        addBoxCollider(-30.0f, 0.0f, -43.9f, 15.0f, 4.2f, 0.3f);
        addBoxCollider(-30.0f, 0.0f, -16.1f, 15.0f, 4.2f, 0.3f);
        addBoxCollider(-22.5f, 0.0f, -37.6f, 0.3f, 4.2f, 12.8f);
        addBoxCollider(-22.5f, 0.0f, -22.4f, 0.3f, 4.2f, 12.8f);
        addBoxCollider(-34.2f, 0.0f, -30.0f, 1.4f, 1.1f, 7.5f);
        addBoxCollider(-19.0f, 0.0f, -43.6f, 7.0f, 1.1f, 0.4f);
        addBoxCollider(-19.0f, 0.0f, -16.4f, 7.0f, 1.1f, 0.4f);
        addBoxCollider(-15.7f, 0.0f, -37.5f, 0.4f, 1.1f, 12.2f);
        addBoxCollider(-15.7f, 0.0f, -22.5f, 0.4f, 1.1f, 12.2f);

        // ALL Cafe 2 interior & patio tables/chairs
        for (const auto& t : kCafe2Tables) {
            addBoxCollider(t[0], 0.0f, t[1], 1.30f, 0.85f, 2.35f);
        }
        for (float uz : kCafe2PatioZ) {
            addBoxCollider(-19.0f, 0.0f, uz, 1.30f, 0.85f, 2.35f);
        }

        // --- Middle Canopy ---
        addBoxCollider(-15.5f, 0.0f, -4.5f, 0.35f, 3.0f, 0.35f);
        addBoxCollider(-15.5f, 0.0f, 4.5f, 0.35f, 3.0f, 0.35f);
        addBoxCollider(-9.5f, 0.0f, -4.5f, 0.35f, 3.0f, 0.35f);
        addBoxCollider(-9.5f, 0.0f, 4.5f, 0.35f, 3.0f, 0.35f);
        addBoxCollider(-14.3f, 0.0f, 0.0f, 0.7f, 0.8f, 3.2f);
        addBoxCollider(-10.7f, 0.0f, 0.0f, 0.7f, 0.8f, 3.2f);
        addBoxCollider(-12.5f, 0.0f, 0.0f, 1.1f, 0.75f, 1.1f);
        addBoxCollider(-9.2f, 0.0f, -5.6f, 0.6f, 0.9f, 0.6f);

        // --- All Left-Side Props (flowers, plants, trees, benches, tables) ---
        for (const auto& p : leftProps_) {
            switch (p.kind) {
                case PropKind::Flower: addBoxCollider(p.x, 0.0f, p.z, 0.80f, 0.85f, 0.80f); break;
                case PropKind::PineTree:
                case PropKind::CypressTree:
                    addBoxCollider(p.x, 0.0f, p.z, 0.90f * p.param, 2.2f, 0.90f * p.param);
                    break;
                case PropKind::Bench:
                    if (p.flag)
                        addBoxCollider(p.x, 0.0f, p.z, 0.70f, 0.85f, p.param);
                    else
                        addBoxCollider(p.x, 0.0f, p.z, p.param, 0.85f, 0.70f);
                    break;
                case PropKind::TableSet: addBoxCollider(p.x, 0.0f, p.z, 1.35f, 0.85f, 2.40f); break;
            }
        }
        for (const auto& prop : rightProps_) {
            AABB box;
            box.min = {
                prop.x - prop.w * 0.5f,
                prop.y,
                prop.z - prop.d * 0.5f
            };
            box.max = {
                prop.x + prop.w * 0.5f,
                prop.y + prop.h,
                prop.z + prop.d * 0.5f
            };
            colliders_.push_back(box);
        }

        // --- 3 Right-Side Cafes (x in [22.5, 36.5], doors at x = 22.5 facing -x) ---
        for (float cz : {30.0f, 0.0f, -30.0f}) {
            addBoxCollider(36.5f, 0.0f, cz, 0.35f, 4.0f, 22.0f);          // Back (+x) wall
            addBoxCollider(29.5f, 0.0f, cz + 11.0f, 14.0f, 4.0f, 0.35f);  // +z side wall
            addBoxCollider(29.5f, 0.0f, cz - 11.0f, 14.0f, 4.0f, 0.35f);  // -z side wall
            addBoxCollider(22.5f, 0.0f, cz - 6.15f, 0.35f, 4.0f, 9.7f);   // Front (-x) left of door
            addBoxCollider(22.5f, 0.0f, cz + 6.15f, 0.35f, 4.0f, 9.7f);   // Front (-x) right of door
            addBoxCollider(33.5f, 0.0f, cz, 1.45f, 1.15f, 7.0f);          // Interior counter
            for (float tx : {25.3f, 28.0f}) {
                for (float dz : {-7.5f, -3.5f, 3.5f, 7.5f}) {
                    addBoxCollider(tx, 0.0f, cz + dz, 1.30f, 0.85f, 2.35f);
                }
            }
            if (cz > 20.0f) {
                // Roasted Beans: full counter/roaster footprint
                addBoxCollider(33.5f, 0.0f, cz, 1.55f, 2.20f, 8.2f);
            }
            if (std::abs(cz) < 1.0f) {
                // Campfire Cafe: 1-person tables, porch posts, and outdoor campfire ring
                for (float dz : {-7.5f, -4.0f, 4.0f, 7.5f}) {
                    addBoxCollider(21.15f, 0.0f, cz + dz, 1.45f, 1.00f, 1.05f);
                }
                for (float pz : {-9.4f, 9.4f}) {
                    addBoxCollider(17.9f, 0.0f, cz + pz, 0.45f, 3.00f, 0.45f);
                }
                addBoxCollider(15.1f, 0.0f, cz, 2.50f, 0.90f, 2.50f);
                addBoxCollider(15.1f, 0.0f, cz - 2.6f, 1.25f, 0.55f, 0.70f);
                addBoxCollider(15.1f, 0.0f, cz + 2.6f, 1.25f, 0.55f, 0.70f);
            }
            if (cz < -20.0f) {
                // Cozy Corner: front-corner post
                addBoxCollider(20.3f, 0.0f, cz - 9.9f, 0.55f, 3.10f, 0.55f);
            }
        }
    }

    void buildOpaqueScene(const PlotInfo& plot) {
        drawGroundAndRoad(plot);
        buildCafe1Opaque();
        buildCafe2Opaque();
        buildCanopyPavilion();
        buildLeftSideEnvironment();
        
        for (const auto& tree : rightTrees_) {
            if (tree.isPine) {
                drawPineTree(tree.x, tree.z, tree.scale);
            } else {
                drawCypressTree(tree.x, tree.z, tree.scale);
            }
        }

        for (size_t i = 0; i < rightProps_.size(); ++i) {
            const auto& prop = rightProps_[i];
            glPushMatrix();
            glTranslatef(prop.x, prop.y, prop.z);
            glRotatef(prop.yawDeg, 0.0f, 1.0f, 0.0f);

            {
                const Color3 tablePalette[3] = {kDarkCream, kCafe2Wood, kStonePathColor};
                const Color3 seatPalette[3]  = {kTimber, kDarkGreen, kCrimson};
                const Color3 backPalette[3]  = {kDarkGreen, kTimber, kDarkCream};

                const Color3 topCol  = tablePalette[i % 3];
                const Color3 seatCol = seatPalette[(i + 1) % 3];
                const Color3 backCol = backPalette[(i + 2) % 3];

                drawCafeTable(topCol);

                const float chairOffsets[4][3] = {
                    {-1.62f, -0.72f,  90.0f},
                    {-1.62f,  0.72f,  90.0f},
                    { 1.62f, -0.72f, -90.0f},
                    { 1.62f,  0.72f, -90.0f},
                };
                for (const auto& co : chairOffsets) {
                    glPushMatrix();
                    glTranslatef(co[0], 0.0f, co[1]);
                    glRotatef(co[2], 0.0f, 1.0f, 0.0f);
                    drawCafeChair(seatCol, backCol);
                    glPopMatrix();
                }

                if (prop.hasUmbrella) {
                    const float topY = 2.65f;
                    drawBox(0.0f, (topY + 0.78f) * 0.5f, 0.0f, 0.08f, topY - 0.78f, 0.08f, kTrunkBrown);
                    glPushMatrix();
                    rotateAroundPoint(0.0f, topY, 0.0f, 8.0f, 1.0f, 0.0f, 0.0f);
                    drawBox(0.0f, topY, 0.0f, 3.40f, 0.07f, 3.60f, backCol);
                    glPopMatrix();
                }
            }

            glPopMatrix();
        }
        drawRightCafeBuilding( 30.0f, 1, kDarkCream, kTimber,     kCrimson,   "ROASTED BEANS");
        drawRightCafeBuilding(  0.0f, 2, kCafe2Wood, kCanopyDark, kDarkGreen, "CAMPFIRE CAFE");
        drawRightCafeBuilding(-30.0f, 3, kDarkCream, kCanopyDark, kCrimson,   "THE COZY CORNER");
        
    }

    void buildCafe1Opaque() {
        drawParquetFloor(-37.4f, -22.6f, 16.2f, 43.8f, 0.03f);
        drawBox(-37.4f, 1.55f, 30.0f, 0.24f, 3.1f, 28.0f, kDarkCream);
        for (float z : {16.2f, 23.0f, 28.7f, 31.3f, 37.0f, 43.8f}) {
            drawBox(-22.5f, 1.55f, z, 0.25f, 3.1f, 0.25f, kCrimson);
        }
        drawBox(-22.5f, 2.95f, 30.0f, 0.25f, 0.3f, 2.8f, kCrimson);

        drawBox(-34.2f, 0.55f, 30.0f, 1.3f, 1.1f, 7.0f, kCrimson);
        drawBox(-34.2f, 1.12f, 30.0f, 1.45f, 0.08f, 7.2f, kDarkCream);

        for (const auto& t : kCafe1Tables) {
            drawTableAndChairs(t[0], 0.04f, t[1], kDarkCream, kTimber, kCrimson);
        }

        for (float px : {-37.0f, -29.5f, -22.5f}) {
            for (float pz : {16.6f, 43.4f}) {
                drawBox(px, 1.60f, pz, 0.42f, 3.20f, 0.42f, kTimber);
            }
        }

        drawBox(-28.65f, 3.12f, 30.0f, 17.7f, 0.16f, 28.0f, kTimber);
        drawParquetFloor(-37.4f, -22.6f, 16.2f, 43.8f, 3.22f);

        const float stairZ = 34.8f;
        const float stairStartX = -12.0f;
        const float stairEndX = -19.8f;
        const int steps = 12;
        const float stepRun = (stairStartX - stairEndX) / steps;
        const float stepRise = 3.20f / steps;
        for (int i = 0; i < steps; ++i) {
            float sx = stairStartX - (i + 0.5f) * stepRun;
            float sy = (i + 1) * stepRise;
            drawBox(sx, sy - 0.08f, stairZ, stepRun + 0.04f, 0.16f, 2.2f, kTimber);
        }

        drawBox(-37.4f, 5.20f, 30.0f, 0.24f, 4.0f, 28.0f, kDarkCream);
        drawBox(-30.0f, 5.20f, 43.9f, 15.0f, 4.0f, 0.24f, kDarkCream);
        drawBox(-30.0f, 5.20f, 16.1f, 15.0f, 4.0f, 0.24f, kDarkCream);
        for (float z : {16.2f, 28.7f, 31.3f, 43.8f}) {
            drawBox(-22.5f, 5.20f, z, 0.25f, 4.0f, 0.25f, kCrimson);
        }
        drawBox(-22.5f, 6.55f, 30.0f, 0.25f, 1.3f, 2.8f, kCrimson);
        drawBox(-28.65f, 7.35f, 30.0f, 18.4f, 0.35f, 28.8f, kCrimson);

        drawBox(-34.2f, 3.75f, 30.0f, 1.3f, 1.1f, 7.0f, kCrimson);
        drawBox(-34.2f, 4.32f, 30.0f, 1.45f, 0.08f, 7.2f, kDarkCream);

        for (const auto& t : kCafe1Tables) {
            drawTableAndChairs(t[0], 3.24f, t[1], kDarkCream, kDarkCream, kCrimson);
        }

        for (float z = 17.2f; z <= 42.8f; z += 2.2f) {
            if (z > 32.5f && z < 37.1f) continue;
            drawBox(-20.1f, 3.45f, z, 0.55f, 0.45f, 1.8f, kHedgeGreen);
            drawBox(-20.1f, 3.74f, z, 0.20f, 0.14f, 0.20f, {0.95f, 0.35f, 0.42f});
        }
    }

    void buildCafe2Opaque() {
        drawParquetFloor(-37.4f, -15.6f, -43.8f, -16.2f, 0.03f);

        drawBox(-37.4f, 0.70f, -30.0f, 0.24f, 1.4f, 28.0f, kCafe2Wood);
        drawBox(-37.4f, 2.80f, -30.0f, 0.24f, 2.8f, 28.0f, kDarkCream);
        drawBox(-30.0f, 0.70f, -43.9f, 15.0f, 1.4f, 0.24f, kCafe2Wood);
        drawBox(-30.0f, 2.80f, -43.9f, 15.0f, 2.8f, 0.24f, kDarkCream);

        for (float z : {-43.8f, -37.0f, -31.3f, -28.7f, -23.0f, -16.2f}) {
            drawBox(-22.5f, 2.10f, z, 0.24f, 4.2f, 0.24f, kCanopyDark);
        }
        for (float x : {-37.0f, -30.0f, -22.5f}) {
            drawBox(x, 2.10f, -16.2f, 0.24f, 4.2f, 0.24f, kCanopyDark);
        }

        drawBox(-26.5f, 4.30f, -30.0f, 22.5f, 0.26f, 29.0f, kCanopyDark);
        drawBox(-16.0f, 2.15f, -43.5f, 0.30f, 4.3f, 0.30f, kCanopyDark);
        drawBox(-16.0f, 2.15f, -16.5f, 0.30f, 4.3f, 0.30f, kCanopyDark);
        drawBox(-29.0f, 5.05f, -30.0f, 17.0f, 1.25f, 27.6f, kCafe2Wood);
        drawText3x5FacingPlusX("bib", -20.42f, 5.35f, -28.3f, 0.20f, 0.08f, kDarkCream);

        drawBox(-34.2f, 0.55f, -30.0f, 1.35f, 1.1f, 7.5f, kDarkGreen);
        drawBox(-34.2f, 1.13f, -30.0f, 1.50f, 0.08f, 7.7f, kCafe2Wood);
        drawBox(-34.2f, 1.42f, -28.0f, 0.55f, 0.50f, 0.90f, kMetalDark);

        for (const auto& t : kCafe2Tables) {
            drawTableAndChairs(t[0], 0.04f, t[1], kDarkCream, kCafe2Wood, kDarkGreen);
        }

        drawBox(-19.0f, 0.55f, -43.6f, 7.0f, 1.1f, 0.35f, kHedgeGreen);
        drawBox(-19.0f, 0.55f, -16.4f, 7.0f, 1.1f, 0.35f, kHedgeGreen);
        drawBox(-15.7f, 0.55f, -37.5f, 0.35f, 1.1f, 12.2f, kHedgeGreen);
        drawBox(-15.7f, 0.55f, -22.5f, 0.35f, 1.1f, 12.2f, kHedgeGreen);

        for (float uz : kCafe2PatioZ) {
            drawTableAndChairs(-19.0f, 0.04f, uz, kDarkCream, kCafe2Wood, kDarkGreen);
            drawCylinder(-19.0f, 0.78f, uz, 0.05f, 1.9f, 6, kCanopyDark);
            drawCone(-19.0f, 2.50f, uz, 1.65f, 0.55f, 6, kDarkCream);
        }

        drawBox(-14.6f, 1.05f, -26.2f, 0.14f, 2.1f, 1.6f, kCanopyDark);
        drawBox(-14.51f, 1.15f, -26.2f, 0.04f, 1.75f, 1.4f, kDarkGreen);
        drawText3x5FacingPlusX("1.ESPRESSO+CAKE", -14.47f, 1.80f, -25.60f, 0.020f, 0.02f, kDarkCream);
        drawText3x5FacingPlusX("2.LATTE+COOKIE", -14.47f, 1.50f, -25.60f, 0.020f, 0.02f, kDarkCream);
        drawText3x5FacingPlusX("3.MOCHA+MUFFIN", -14.47f, 1.20f, -25.60f, 0.020f, 0.02f, kDarkCream);
        drawText3x5FacingPlusX("4.TEA+TART", -14.47f, 0.90f, -25.60f, 0.020f, 0.02f, kDarkCream);
    }

    void buildCanopyPavilion() {
        drawBox(-12.5f, 0.03f, 0.0f, 7.0f, 0.06f, 10.2f, kStonePathColor);

        for (float px : {-15.5f, -9.5f}) {
            for (float pz : {-4.5f, 4.5f}) {
                drawBox(px, 1.50f, pz, 0.28f, 3.0f, 0.28f, kTimber);
            }
        }

        drawBox(-12.5f, 3.02f, 0.0f, 6.8f, 0.14f, 9.8f, kTimber);
        for (float bz = -4.2f; bz <= 4.2f; bz += 1.4f) {
            drawBox(-12.5f, 3.12f, bz, 7.2f, 0.10f, 0.16f, kCafe2Wood);
        }
        drawBox(-12.5f, 3.22f, 0.0f, 7.0f, 0.10f, 9.6f, kDarkCream);

        drawBench(-14.3f, 0.06f, 0.0f, 3.2f, true, false);
        drawBench(-10.7f, 0.06f, 0.0f, 3.2f, true, true);
        drawCylinder(-12.5f, 0.06f, 0.0f, 0.07f, 0.72f, 6, kTimber);
        drawBox(-12.5f, 0.78f, 0.0f, 1.05f, 0.06f, 1.05f, kDarkCream);
        drawCylinder(-9.2f, 0.06f, -5.6f, 0.28f, 0.85f, 6, kDarkGreen);
        drawCylinder(-9.2f, 0.91f, -5.6f, 0.30f, 0.08f, 6, kMetalDark);
    }

    void buildLeftSideEnvironment() {
        uint32_t flowerRng = 424242u;
        for (const auto& p : leftProps_) {
            switch (p.kind) {
                case PropKind::PineTree: drawPineTree(p.x, p.z, p.param); break;
                case PropKind::CypressTree: drawCypressTree(p.x, p.z, p.param); break;
                case PropKind::Bench: drawBench(p.x, kGroundY, p.z, p.param, p.flag); break;
                case PropKind::TableSet: drawTableAndChairs(p.x, kGroundY, p.z, kDarkCream, kTimber, kDarkGreen); break;
                case PropKind::Flower: drawFlowerCluster(p.x, p.z, flowerRng); break;
            }
        }
    }

    void buildGlassScene() {
        drawGlassBox(-22.5f, 1.55f, 22.4f, 0.08f, 2.8f, 12.2f);
        drawGlassBox(-22.5f, 1.55f, 37.6f, 0.08f, 2.8f, 12.2f);
        drawGlassBox(-30.0f, 1.55f, 43.8f, 14.6f, 2.8f, 0.08f);
        drawGlassBox(-30.0f, 1.55f, 16.2f, 14.6f, 2.8f, 0.08f);

        drawGlassBox(-22.5f, 5.15f, 22.4f, 0.08f, 3.6f, 12.2f);
        drawGlassBox(-22.5f, 5.15f, 37.6f, 0.08f, 3.6f, 12.2f);

        drawGlassBox(-22.5f, 2.10f, -37.6f, 0.08f, 3.9f, 12.2f);
        drawGlassBox(-22.5f, 2.10f, -22.4f, 0.08f, 3.9f, 12.2f);
        drawGlassBox(-30.0f, 2.10f, -16.2f, 14.6f, 3.9f, 0.08f);

        for (float cz : {30.0f, 0.0f, -30.0f}) {
            drawGlassBox(22.5f, 1.90f, cz - 6.1f, 0.08f, 2.0f, 9.0f);
            drawGlassBox(22.5f, 1.90f, cz + 6.1f, 0.08f, 2.0f, 9.0f);
        }
    }
};

}  // namespace team10

CITYLAB_REGISTER_ZONE(team10::MyZone);
