#pragma once

#include "view/sounds.h"

namespace rimerun
{

    std::vector<bfrost::f32> MoveSamples();
    std::vector<bfrost::f32> ConfirmSamples();
    std::vector<bfrost::f32> CountSamples();
    std::vector<bfrost::f32> GoSamples();
    std::vector<bfrost::f32> GateSamples();
    std::vector<bfrost::f32> FinishSamples();
    std::vector<bfrost::f32> LoseSamples();
    std::vector<bfrost::f32> WindSamples();
    std::vector<bfrost::f32> MenuMusicSamples();
    std::vector<bfrost::f32> FlightMusicSamples();

}  // namespace rimerun
