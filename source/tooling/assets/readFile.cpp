#include "tooling/assets/readFile.h"

#include <fstream>
#include <iterator>
#include <system_error>

namespace bfrost::tooling
{

    std::optional<std::string> ReadFile(const std::filesystem::path& path)
    {
        std::error_code unreadable;
        std::ifstream file(path, std::ios::binary);
        if (!file || std::filesystem::is_directory(path, unreadable))
        {
            return std::nullopt;
        }

        return std::string{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    }

}  // namespace bfrost::tooling
