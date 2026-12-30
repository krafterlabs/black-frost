#pragma once

#include <base/types.h>

#include <spdlog/sinks/base_sink.h>

#include <filesystem>
#include <fstream>
#include <mutex>

namespace bfrost::detail
{

    class RotatingFile final : public spdlog::sinks::base_sink<std::mutex>
    {
    public:
        RotatingFile(std::filesystem::path path, usize maxBytes, u32 files);

    private:
        void sink_it_(const spdlog::details::log_msg& message) override;
        void flush_() override;

        void Rotate();
        std::filesystem::path Numbered(u32 number) const;

    private:
        std::filesystem::path Path;
        usize MaxBytes = 0;
        usize Bytes = 0;
        u32 Files = 0;
        std::ofstream Stream;
    };

}  // namespace bfrost::detail
