#pragma once
#include <array>
#include <vector>

struct Room;
namespace Runner
{
// One closed query surface per destructible section. Positions are in
// simulation metres. The lower ring overlaps the permanent slab by 0.25 mm.
// The shoulder turns inward below the pile to leave the rounded upper edge
// and its grip normals to the visible fabric.
struct BedSection
{
    // UE object-type queries bypass a component's channel responses.
    // Exclude the player-only closure from sight, attacks and acoustic rays.
    static constexpr unsigned char QueryMask=1;
    int id;
    std::array<float,3> lo,hi;
    std::vector<std::array<float,3>> vertices;
    std::vector<int> indices;
    int ringSize() const { return int(vertices.size()/3); }
    bool contains(float x,float y,float z) const;
};
std::vector<BedSection> BuildBedSections(const Room& room);
}
