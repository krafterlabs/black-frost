#pragma once

#include <base/types.h>

#include <filesystem>
#include <vector>

namespace bfrost::editor
{

    class FolderHistory
    {
    public:
        explicit FolderHistory(const std::filesystem::path& first);

        const std::filesystem::path& Current() const [[clang::lifetimebound]];
        bool CanGoBack() const;
        bool CanGoForward() const;
        void Visit(const std::filesystem::path& folder);
        void Back();
        void Forward();

    private:
        std::vector<std::filesystem::path> Visited;
        usize At = 0;
    };

}  // namespace bfrost::editor
