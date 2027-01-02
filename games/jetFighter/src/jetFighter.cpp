#include "jetFighter.h"

#include "game/rimeGame.h"

#include <memory>

namespace rimerun
{

    std::unique_ptr<bfrost::application::Game> CreateJetFighter()
    {
        return std::make_unique<RimeGame>();
    }

}  // namespace rimerun

namespace bfrost::application
{

    std::unique_ptr<Game> CreateGame()
    {
        return rimerun::CreateJetFighter();
    }

}  // namespace bfrost::application
