#pragma once

#include "flight/flight.h"

#include <engine.h>

namespace rimerun
{

    struct Bindings
    {
    public:
        void Bind(bfrost::application::InputActions& input);
        Controls Read(const bfrost::application::InputActions& input) const;

        bfrost::application::ActionId Confirm;
        bfrost::application::ActionId Pause;
        bfrost::application::ActionId Restart;
        bfrost::application::ActionId View;
        bfrost::application::ActionId GrabMouse;
        bfrost::application::ActionId Turn;
        bfrost::application::ActionId Climb;
        bfrost::application::ActionId Roll;
        bfrost::application::ActionId Boost;
        bfrost::application::ActionId Brake;
    };

}  // namespace rimerun
