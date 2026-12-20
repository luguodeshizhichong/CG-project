#pragma once
#include "Geometry.hpp"

namespace render::primitive {
Geometry plane();                       // Unit square in XZ, normal +Y.
Geometry box();                         // Unit cube centered on the origin.
Geometry cylinder(unsigned sides = 16); // Radius 0.5, height 1 along Y.
} // namespace render::primitive
