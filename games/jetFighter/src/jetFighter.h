#pragma once

#include <engine.h>

#include <memory>

namespace rimerun
{

    std::unique_ptr<bfrost::application::Game> CreateJetFighter();

}  // namespace rimerun
