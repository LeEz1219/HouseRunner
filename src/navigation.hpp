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
public:
    Navigation();
    ~Navigation();
    void prepare(const Room& room);
    bool ready()const{return bool(grid);}
    bool plan(const Room& room,V from,V clue,bool fly,float climb,PathPlan& track,bool hops=false);
    bool passable(const Room& room,V position);
};
