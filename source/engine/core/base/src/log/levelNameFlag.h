#pragma once

#include <spdlog/pattern_formatter.h>

#include <memory>

namespace bfrost::detail {

    class LevelNameFlag final : public spdlog::custom_flag_formatter {
    public:
        void format(const spdlog::details::log_msg& message, const std::tm& time, spdlog::memory_buf_t& out) override;

        [[nodiscard]] std::unique_ptr<spdlog::custom_flag_formatter> clone() const override;
    };

}  // namespace bfrost::detail
