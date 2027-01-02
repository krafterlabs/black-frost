#include "jetFighter.h"

#include <runtime/run.h>

int main()
{
    return bfrost::runtime::Run("Rime Run", bfrost::application::CreateGame());
}
