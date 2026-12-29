#pragma once
#include "sdl.hpp"
#include "../RunnerFrame.h"

inline thread_local Runner::Encoder* activeEncoder=nullptr;
inline Runner::Encoder& encoder(){return *activeEncoder;}
