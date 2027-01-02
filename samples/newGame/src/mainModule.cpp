#include "newGame.h"

#include <runtime/run.h>

int main()
{
    return bfrost::runtime::Run("New game", bfrost::application::CreateGame());
}
