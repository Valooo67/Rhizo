#pragma once
#include "rhizo/scene.hpp"
#include <cstdint>

namespace rhizo {
enum class PrimitiveType : uint32_t { Plane=0, Cube=1, UvSphere=2, Cylinder=3, Cone=4, Torus=5 };
bool make_primitive(PrimitiveType type, uint32_t segments, uint32_t rings,
                   Mesh& mesh, std::string& error);
}
