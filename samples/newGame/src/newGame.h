#pragma once

#include <engine.h>

#include <memory>

namespace newgame
{

    std::unique_ptr<bfrost::application::Game> CreateGame();

}  // namespace newgame
