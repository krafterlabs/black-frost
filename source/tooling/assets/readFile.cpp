#include "tooling/assets/readFile.h"

#include <fstream>
#include <iterator>

namespace bfrost::tooling
{

    std::optional<std::string> ReadFile(const std::filesystem::path& path)
    {
        std::ifstream file(path, std::ios::binary);
        if (!file)
        {
            return std::nullopt;
        }

        return std::string{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    }

}  // namespace bfrost::tooling
