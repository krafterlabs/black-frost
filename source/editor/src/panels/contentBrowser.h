#pragma once

#include "folderHistory.h"
#include "imgui/widgets.h"

#include <array>
#include <filesystem>
#include <string>
#include <vector>

namespace bfrost::editor
{

    class ContentBrowser
    {
    public:
        ContentBrowser();

        std::filesystem::path Show(const Look& look, const std::string& project);

    private:
        struct Item
        {
        public:
            std::string Name;
            bool IsFolder = false;
        };

        struct Branch
        {
        public:
            std::filesystem::path Folder;
            u32 Depth = 0;
        };

        void Load();
        void ShowBar(const Look& look, const std::string& project);
        void ShowTree(const Look& look);
        std::filesystem::path ShowTiles(const Look& look);
        bool ShowTile(const Look& look, const Item& item, f32 width);

    private:
        FolderHistory History;
        std::filesystem::path Loaded;
        f64 LoadedAt = 0.0;
        std::vector<Item> Items;
        std::vector<Branch> Tree;
        std::string Picked;
        std::array<char, 64> Search{};
    };

}  // namespace bfrost::editor
