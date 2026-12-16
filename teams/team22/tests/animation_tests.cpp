// Standalone CPU regression tests. No OpenGL context or city window required.
#include "Motion.h"
#include "RoutePath.h"
#include "ShutterTrack.h"
#include "WaterSpray.h"
#include "WashPose.h"
#include <cassert>
#include <iostream>
#include <limits>
#include <sstream>

using namespace team22;
bool near(float a, float b, float eps=.002f) { return std::abs(a-b)<eps; }

void easingAndBarrier() {
    assert(eased(0)==0 && eased(1)==1 && near(eased(.5f),.5f));
    assert(eased(-1)==0 && eased(2)==1);
    BarrierMotion b;
    b.toggle(); b.update(1.1f);
    assert(near(b.angle(),39));
    const auto middle=b.angle();
    b.toggle(); b.update(0);
    assert(b.angle()==middle);
    b.update(2.2f); assert(near(b.angle(),0));
    b.toggle(); b.update(2.2f); assert(near(b.angle(),78));
    b.reset(); assert(b.angle()==0);
    assert(repeatingEase(0,12,0,2.5f,6)==0);
    assert(repeatingEase(12,12,0,2.5f,6)==0);
}

void route() {
    const RoutePath r;
    assert(r.length()>30);
    const auto& c=r.curves();
    for (int i=0; i<RoutePath::pieces; ++i) {
        const auto& a=c[i]; const auto& b=c[(i+1)%RoutePath::pieces];
        assert(glm::length(a[3]-b[0])<.001f);
        assert(glm::length(tangent(a,1)-tangent(b,0))<.001f);
    }
    assert(glm::length(point(c[0],.5f)-glm::vec2(-27.5f,31.4375f))<.002f);
    const auto start=r.pose(0), loop=r.pose(r.cycleSeconds());
    assert(glm::length(start.position-loop.position)<.001f);
    assert(glm::length(start.forward-loop.forward)<.001f);
    assert(near(float(loop.traveledMeters),r.length()));
    assert(glm::length(r.pose(-1).position-start.position)<.001f);
    int stops=0, freeSamples=0;
    float minSpeed=100, maxSpeed=0;
    for (double t=0; t<r.cycleSeconds(); t+=.01) {
        const auto a=r.pose(t), b=r.pose(t+.01);
        assert(glm::length(a.forward)>1.f);
        assert(a.position.x>-31 && a.position.x<-6 && a.position.y>27 && a.position.y<42);
        assert(b.traveledMeters+1e-4>=a.traveledMeters);
        if (a.stopped && b.stopped) {
            assert(glm::length(a.position-b.position)<.001f);
            assert(a.braking && a.speed==0);
            ++stops;
        }
        if (a.speed>4.999f && b.speed>4.999f) {
            const float speed=glm::length(a.position-b.position)/.01f;
            minSpeed=std::min(speed,minSpeed);
            maxSpeed=std::max(speed,maxSpeed);
            ++freeSamples;
        }
    }
    assert(stops>=295 && stops<=305 && freeSamples>500);
    assert(minSpeed>4.8f && maxSpeed<5.2f);
    std::cout<<"route "<<r.length()<<" m; free speed "<<minSpeed<<".."<<maxSpeed<<" m/s\n";
}

void shutter() {
    ShutterTrack track;
    std::istringstream input("0 0\n3 1\n7 1\n11 0\n13 0\n");
    assert(track.load(input));
    assert(near(track.position(1.5),.5f));
    assert(track.position(13)==0);
    for(const char* bad : {"0 0 0 1 7 1 11 0 13 0", "0 0 3 2 7 1 11 0 13 0",
                           "0 0 3 1 7 1 11 0 13 1", "0 0 3 1 7 1 11 0 13 0 trailing"}) {
        std::istringstream data(bad);
        assert(!track.load(data));
        assert(near(track.position(1.5),.5f));
    }
}

void water() {
    WaterSpray::Drop manual{{0,2.88f,0},{0,-2,0},0,1};
    WaterSpray::integrate(manual,.1f); WaterSpray::integrate(manual,.1f);
    assert(glm::length(manual.p-glm::vec3(.0085f,2.3819f,.0024f))<.0001f);
    assert(glm::length(manual.velocity-glm::vec3(.17f,-3.962f,.048f))<.0001f);
    WaterSpray s; s.reset();
    const auto first=s.drops();
    for(int i=0;i<1200;++i) {
        s.update(1.f/60);
        assert(s.drops().size()==144);
        for(const auto& d:s.drops()) {
            assert(d.age>=0 && d.age<d.life && d.p.y>.08f);
            assert(d.life>=.43f && d.life<=.52f && std::isfinite(d.p.x));
        }
    }
    s.reset();
    for(std::size_t i=0;i<first.size();++i)
        assert(glm::length(first[i].p-s.drops()[i].p)==0);
    s.update(std::numeric_limits<float>::quiet_NaN());
    assert(glm::length(first[0].p-s.drops()[0].p)==0);
}

void washPose() {
    float minShoulder=100, maxShoulder=-100, minElbow=100, maxElbow=-100;
    for (double t=0;t<=18;t+=.01) {
        const auto p=WashPose::at(t, .5f);
        minShoulder=std::min(minShoulder,p.shoulder);
        maxShoulder=std::max(maxShoulder,p.shoulder);
        minElbow=std::min(minElbow,p.elbow);
        maxElbow=std::max(maxElbow,p.elbow);
        const float elbowY=2.79f+1.82f*std::sin(glm::radians(p.shoulder));
        const float tipY=elbowY+1.38f*std::sin(glm::radians(p.shoulder+p.elbow));
        assert(elbowY+.21f<4.065f && tipY+.21f<4.065f);
        assert(tipY-1.f>0.f);
    }
    assert(maxShoulder-minShoulder>37.9f && maxElbow-minElbow>35.9f);
    const auto p=WashPose::at(0,0);
    assert(near(p.fans[0],0) && near(p.fans[1],23) &&
           near(p.fans[2],0) && near(p.fans[3],-23));
    assert(near(WashPose::at(36,0).shoulder,p.shoulder));
}

int main() {
    easingAndBarrier(); route(); shutter(); water(); washPose();
    std::cout<<"phase 2 CPU regression checks: PASS\n";
}
