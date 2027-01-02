#include "tooling/assets/readFile.h"

#include <algorithm>
#include <cctype>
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

    bool IsPrivate(const std::filesystem::path& path)
    {
        std::string name = path.filename().string();
        std::ranges::transform(name, name.begin(),
                               [](unsigned char letter) { return static_cast<char>(std::tolower(letter)); });
        return name == "user.ini" || name == "editoruser.ini" || name.starts_with(".env") || name.ends_with(".pem") ||
               name.ends_with(".key") || name.ends_with(".p12");
    }

}  // namespace bfrost::tooling
