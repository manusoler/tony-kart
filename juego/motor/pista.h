#pragma once
#include "catalogo.h"
namespace kart {
struct Sample {
    V3 p;
    float yaw = 0, grade = 0, curve = 0;
    V right() const { return fwd(yaw).right(); }
    V3 pos(float d = 0, float y = 0) const { return p + at(right() * d, y); }
    Pose frame(float d = 0, float y = 0) const { return Pose{pos(d, y)}.yaw(yaw).pitch(atanf(grade)); }
};
struct Feature {
    float s, d, half;
};
struct Branch {
    float center = 0, span = 0, side = 1;
    float bump(float s) const { return smooth((1 - fabsf(s - center) / span) * 1.8f); }
    bool divider(float s) const { return fabsf(s - center) < span * .29f; }
};
struct Track {
    int id = -1;
    float length = 0, half = 6.9f;
    vector<Sample> samples;
    V lo{}, hi{};
    array<Feature, 3> jumps{}, pads{};
    array<Feature, 15> boxes{};
    Branch shortcut;
    void create(int index);
    float local(float s) const { return s - length * floorf(s / length); }
    float delta(float a, float b) const { return local(a - b + .5f * length) - .5f * length; }
    Sample get(float s) const;
    float width(float s, float side) const {
        return half + (side * shortcut.side > 0 ? 6.6f * shortcut.bump(local(s)) : 0);
    }
    float rampHeight(float s, float d) const;
    float curvature(float s, float ahead) const { return wrap(get(s + ahead).yaw - get(s).yaw) / ahead; }
};
} // namespace kart
