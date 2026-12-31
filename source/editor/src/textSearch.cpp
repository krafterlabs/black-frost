#include "textSearch.h"

#include <algorithm>
#include <cctype>

namespace bfrost::editor
{

    bool Holds(std::string_view text, std::string_view search)
    {
        const auto isSame = [](char first, char second)
        {
            return std::tolower(static_cast<unsigned char>(first)) == std::tolower(static_cast<unsigned char>(second));
        };

        return search.empty() || !std::ranges::search(text, search, isSame).empty();
    }

}  // namespace bfrost::editor
