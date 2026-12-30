#include <base/diagnostics/log.h>

#include <doctest/doctest.h>

namespace
{

    constexpr bool IS_TRACE_EXPECTED = BFROST_OPTIMIZED == 0;

    TEST_CASE("LogDefaultLevelIsTraceInDebugAndInfoOtherwise")
    {
        const bfrost::Log& log = bfrost::Log::Instance();

        const bool isEngineTraced = log.IsEnabled(bfrost::Channel::Engine, bfrost::LogLevel::Trace);
        const bool isBaseTraced = log.IsEnabled(bfrost::Channel::Base, bfrost::LogLevel::Trace);
        const bool isGameTraced = log.IsEnabled(bfrost::Channel::Game, bfrost::LogLevel::Trace);

        CHECK(isEngineTraced == IS_TRACE_EXPECTED);
        CHECK(isBaseTraced == IS_TRACE_EXPECTED);
        CHECK(isGameTraced == IS_TRACE_EXPECTED);
        CHECK(log.IsEnabled(bfrost::Channel::Game, bfrost::LogLevel::Info));
    }

}  // namespace
