#pragma once
#include "motion.hpp"
#include <limits>

// Plans contain only travel and investigation points. The solver never
// receives a reference to the player, camera, scent field or targeting logic.
struct PathPlan {
    std::vector<V> points;
    size_t next=0;
    uint64_t generation=0;
    V destination{},avoid{};
    float reconsider=0,stall=0,best=100,avoidFor=0;
    int failures=0;
    bool valid=false;
    void clear(){
        points.clear();next=0;valid=false;stall=0;best=100;
    }
};
class Navigation {
    struct Grid;
    std::unique_ptr<Grid> grid;
    bool cross(const Room& room,V from,V clue,float climb,PathPlan& track);
public:
    Navigation();
    ~Navigation();
    void prepare(const Room& room);
    bool ready()const{return bool(grid);}
    bool plan(const Room& room,V from,V clue,bool fly,float climb,PathPlan& track,bool hops=false);
    bool passable(const Room& room,V position);
    // The roof slab spans 2.12 to 2.18 m. Anything centred above this
    // height has left the apartment.
    static constexpr float roofline=2.15f;
    // A flyer may search above the ceiling at this point, because a broken
    // roof panel leads there. False while the roof is intact.
    bool overhead(const Room& room,V at);
    // Check a complete route from the living room to the closest roof
    // approach. The caller can check the last segment against the live mesh.
    bool follows(const Room& room,V at,V* approach=nullptr);
};
