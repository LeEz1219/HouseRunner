#pragma once
#include "beast.hpp"

// Blender workshop exports in the hero's local millimetre coordinate system.
namespace Insignia {
 void load(const char* path="assets/insignia.bin");
 unsigned ornamentCount(int model);
 // Call once after Beast::update. Negative ages disable each layer.
 // Traits loop every two seconds. The one-second ultimate plays once.
 void apply(Beast& hero,float traitAge,float ultimateAge=-1.f);
}
