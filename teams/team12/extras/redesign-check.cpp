// Standalone regression check. Link the team objects and the CityLab core/SDK.
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "citylab/CityLab.h"
#include "engine/Collision.h"
#include "engine/VertexCount.h"
#include "framework/PlatformWindow.h"
#include "Celebration.h"
#include "Roof.h"

namespace {
citylab::detail::ZoneFactory factory = nullptr;

void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

class TestContext final : public citylab::Context {
public:
    TestContext() {
        plotInfo.width = 160.0f;
        plotInfo.depth = 100.0f;
        plotInfo.gateWidth = 10.0f;
    }

    const std::string& teamId() const override { return id; }
    const citylab::PlotInfo& plot() const override { return plotInfo; }
    const citylab::Frame& frame() const override { return now; }
    std::string assetPath(const std::string& name) const override { return "teams/team12/" + name; }
    GLuint loadTexture(const std::string&, const citylab::TextureOptions&) override { return textures.empty() ? 0 : textures.back(); }
    GLuint createTexture(int width, int height, const unsigned char* pixels,
                         const citylab::TextureOptions&) override {
        auto& texture = textures.emplace_back(0);
        glGenTextures(1,&texture);
        glBindTexture(GL_TEXTURE_2D,texture);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
        return texture;
    }
    void addCollider(const glm::vec3& low, const glm::vec3& high) override { world.add({low,high}); }
    void log(const std::string& message) const override { std::cout << message << '\n'; }
    ~TestContext() override { if (!textures.empty()) glDeleteTextures(static_cast<GLsizei>(textures.size()),textures.data()); }

    citylab::CollisionWorld world;
    citylab::Frame now;

private:
    const std::string id = "team12";
    citylab::PlotInfo plotInfo;
    std::vector<GLuint> textures;
};

void walk(const TestContext& ctx, std::initializer_list<glm::vec2> points) {
    auto point = points.begin();
    glm::vec3 feet{point->x,0,point->y};
    for (++point; point != points.end(); ++point) {
        const glm::vec2 start{feet.x,feet.z};
        const auto displacement = *point-start;
        const int steps = std::max(1,static_cast<int>(std::ceil(glm::length(displacement)/.08f)));
        for (int i = 0; i < steps; ++i) feet = ctx.world.move(feet,displacement/static_cast<float>(steps));
        if (glm::distance(glm::vec2{feet.x,feet.z},*point) >= .12f) {
            std::cerr << "Blocked walk towards " << point->x << ',' << point->y
                      << " at " << feet.x << ',' << feet.z << '\n';
            throw std::runtime_error("pedestrian approach");
        }
    }
}

float shot(team12::MatchAnimation& match, team12::StadiumCelebration& celebration,
           team12::Shot attempt, team12::Scorer expected, float dt) {
    float first = -1;
    const int steps = static_cast<int>(std::ceil(8.7f/dt));
    for (int i = 0; i < steps; ++i) {
        const auto event = match.update(dt,i == 0 ? attempt : team12::Shot::None);
        celebration.update(dt,event);
        if (event.scorer != team12::Scorer::None) {
            require(first < 0 && event.scorer == expected,"wrong scorer or duplicate score event");
            first = (i+1)*dt-event.age;
            require(celebration.active() && celebration.strength() > 0,"goal did not start celebration");
        }
    }
    require((first >= 0) == (expected != team12::Scorer::None),"incorrect goal classification");
    require(!celebration.active() && celebration.strength() == 0,"did not restore normal state");
    return first;
}
}  // namespace

namespace citylab::detail {
bool registerZone(const char*, ZoneFactory fn) {
    factory = fn;
    return true;
}
}

int main() try {
    PlatformWindow window(640,360,"Stadium regression check",0);
    TestContext ctx;
    const auto layout = team12::makeStadiumLayout(ctx.plot());
    const auto pitch = team12::makePitch(layout);
    team12::MatchAnimation match;
    match.init(layout,pitch);
    using team12::Scorer;
    using team12::Shot;
    float previous = 0;
    for (float dt : {.1f,.008f}) {
        team12::StadiumCelebration celebration;
        match.reset();
        const float first = shot(match,celebration,Shot::Bayern,Scorer::Bayern,dt);
        if (previous > 0) require(std::abs(previous-first) < .001f,"timestep changed goal timing");
        previous = first;
        shot(match,celebration,Shot::Barcelona,Scorer::Barcelona,dt);
        shot(match,celebration,Shot::Bayern,Scorer::Bayern,dt);
        shot(match,celebration,Shot::Post,Scorer::None,dt);
        shot(match,celebration,Shot::Crossbar,Scorer::None,dt);
        shot(match,celebration,Shot::Wide,Scorer::None,dt);
        require(celebration.bayern() == 10 && celebration.barcelona() == 3,"incorrect final score");
    }
    std::cout << "Goals, post, crossbar, wide and recovery pass (dt=0.1 and 0.008 s)\n";

    auto zone = factory();
    zone->init(ctx);
    require(ctx.world.size() <= 400,"collider budget");
    walk(ctx,{{0,54},{0,37.55f},{-18,37.55f},{-18,23}});
    walk(ctx,{{0,42},{0,36},{59,36},{59,28},{57.5f,28}});
    walk(ctx,{{0,42},{0,36},{43,36},{43,-23},{48.7f,-23}});
    walk(ctx,{{43,-23},{43,-37},{54.9f,-37},{54.9f,-39}});
    walk(ctx,{{43,-23},{18.5f,-23}});
    walk(ctx,{{0,46},{6.8f,47.13f},{7.8f,47.13f}});
    for (float x : {68.25f,70.15f}) {
        walk(ctx,{{x,-23},{x,16.9f},{58.0f,16.9f}});
    }
    std::cout << "Approach routes pass for stadium, shop, parking, operations, tunnel, tickets and parking turnaround\n";

    const auto roof = team12::makeStadiumRoof(layout,ctx);
    for (const auto scorer : {Scorer::Bayern,Scorer::Barcelona}) {
        team12::StadiumCelebration celebration;
        celebration.update(0,{scorer,0});
        team12::ScoreText score, announcement;
        team12::updateScoreboard(roof,celebration,score,announcement);
        require(!score.empty() && !roof.timer.empty() && !announcement.empty(),"missing scoreboard region");
        for (const auto& glyph : announcement) {
            for (const auto& point : glyph.corners) {
                require(point.y >= 8.86f-.001f && point.y <= 10.14f+.001f,"announcement outside strip");
            }
        }
        for (const auto& glyph : roof.timer) {
            for (const auto& point : glyph.corners) {
                require(point.y >= 10.75f-.001f && point.y <= 12.47f+.001f,"timer outside region");
            }
        }
    }
    std::cout << "Scoreboard timer and both goal messages stay in disjoint regions\n";

    long peak = 0;
    ctx.now.daylight = 0.0f;
    for (const int kick : {'b','n'}) {
        zone->reset();
        ctx.now.time = 0;
        zone->onKey('p');
        zone->onKey('g');
        zone->onKey(kick);
        for (int i = 0; i < 180; ++i) {
            ctx.now.dt = .1f;
            ctx.now.time += ctx.now.dt;
            zone->update(ctx.now);
            if (i%2 != 0) continue;
            const auto measure = citylab::measureDrawing([&] { zone->draw(ctx); });
            if (measure.overflow || measure.vertices > 100000) {
                std::cerr << "Vertex budget exceeded: " << measure.vertices << '\n';
                throw std::runtime_error("draw exceeds vertex budget");
            }
            require(glGetError() == GL_NO_ERROR,"OpenGL error");
            peak = std::max(peak,measure.vertices);
        }
    }
    std::cout << "Peak sampled with curve enabled and goal celebration: " << peak << " vertices\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
