#include "log/levelNameFlag.h"

#include <string_view>

namespace bfrost::detail
{
    namespace
    {
        std::string_view NameOf(spdlog::level::level_enum level)
        {
            switch (level)
            {
            case spdlog::level::info:
                return "INFO";
            case spdlog::level::warn:
                return "WARN";
            case spdlog::level::err:
                return "ERROR";
            case spdlog::level::critical:
                return "CRITICAL";
            default:
                return "TRACE";
            }
        }

    }  // namespace

    void LevelNameFlag::format(const spdlog::details::log_msg& message, const std::tm&, spdlog::memory_buf_t& out)
    {
        const std::string_view name = NameOf(message.level);
        out.append(name.data(), name.data() + name.size());
    }

    std::unique_ptr<spdlog::custom_flag_formatter> LevelNameFlag::clone() const
    {
        return std::make_unique<LevelNameFlag>();
    }

}  // namespace bfrost::detail
