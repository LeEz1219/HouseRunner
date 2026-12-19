#pragma once
#include "common.hpp"
#include <vector>

// World-space transforms for the character rigs, in metres.
struct Beast {
    int model = 0;
    float size = 1.f, radius = .00345f;
    bool secondary = false;
    float flight = 0.f; // deployment blend, normalized
    bool hover = false;
    std::vector<Instance> parts;
    V feet[6]{};
    V root{}, right{}, forward{}, up{};

    // Rear clearance and vertical velocity are already normalized by size.
    void update(Pose pose, float dt, float clearance = .016f, float verticalVelocity = 0.f);

private:
    double age = 0, phase = 0, stance = 0;
    float hoverBlend = 0;
};
