#pragma once

#include "view/models.h"

#include <initializer_list>

namespace rimerun
{

    void Triangle(Model& model, const bfrost::Vec3& a, const bfrost::Vec3& b, const bfrost::Vec3& c,
                  bfrost::Color tint);
    void Hull(Model& model, std::initializer_list<bfrost::Vec3> points,
              std::initializer_list<std::initializer_list<bfrost::usize>> faces, bfrost::Color tint);
    void Spike(Model& model, const bfrost::Vec3& half, bfrost::Color tint);

}  // namespace rimerun
