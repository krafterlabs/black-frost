#include "newGame.h"

#include <doctest/doctest.h>

namespace
{
    TEST_CASE("TheGameCanBeMade")
    {
        const auto game = newgame::CreateGame();

        const bool isMade = game != nullptr;

        CHECK(isMade);
    }

}  // namespace
