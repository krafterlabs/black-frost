#pragma once

#include <base/types.h>

#include <array>
#include <filesystem>
#include <string>
#include <vector>

namespace bfrost::imgui
{

    class LogPanel
    {
    public:
        void Show();

    private:
        std::vector<std::string> Lines;
        u64 Read = 0;
    };

    class ContentBrowser
    {
    public:
        void Show();

    private:
        struct Item
        {
        public:
            std::string Name;
            bool IsFolder = false;
        };

        void Open(const std::filesystem::path& folder);
        void ShowTile(const Item& item, std::filesystem::path& next) const;

    private:
        std::filesystem::path Folder;
        std::vector<Item> Items;
        std::array<char, 64> Search{};
    };

}  // namespace bfrost::imgui
