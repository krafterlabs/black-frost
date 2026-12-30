#include "log/rotatingFile.h"

#include <format>
#include <string>
#include <system_error>

namespace bfrost::detail
{

    RotatingFile::RotatingFile(std::filesystem::path path, usize maxBytes, u32 files)
        : Path(std::move(path)),
          MaxBytes(maxBytes),
          Files(files)
    {
        Rotate();
    }

    void RotatingFile::sink_it_(const spdlog::details::log_msg& message)
    {
        spdlog::memory_buf_t line;
        formatter_->format(message, line);
        if (Bytes > 0 && Bytes + line.size() > MaxBytes)
        {
            Rotate();
        }

        Stream.write(line.data(), static_cast<std::streamsize>(line.size()));
        Bytes += line.size();
    }

    void RotatingFile::flush_()
    {
        Stream.flush();
    }

    void RotatingFile::Rotate()
    {
        Stream.close();
        std::error_code error;
        const std::uintmax_t written = std::filesystem::file_size(Path, error);
        if (!error && written > 0)
        {
            for (u32 number = Files; number > 0; --number)
            {
                std::filesystem::rename(Numbered(number - 1), Numbered(number), error);
            }
        }

        Stream.open(Path, std::ios::binary | std::ios::trunc);
        Bytes = 0;
    }

    std::filesystem::path RotatingFile::Numbered(u32 number) const
    {
        if (number == 0)
        {
            return Path;
        }

        std::filesystem::path numbered = Path;
        numbered.replace_filename(std::format("{}.{}{}", Path.stem().string(), number, Path.extension().string()));
        return numbered;
    }

}  // namespace bfrost::detail
