#include "contentBrowser.h"

#include "imgui/icons.h"
#include "textFile.h"
#include "textSearch.h"

#include <algorithm>
#include <cmath>
#include <string_view>
#include <system_error>
#include <tuple>

namespace bfrost::editor
{
    namespace
    {
        constexpr const char* CONTENT_FOLDER = "assetsSrc";
        constexpr const char* SETTINGS_FOLDER = "config";
        constexpr f64 RESCAN_SECONDS = 2.0;
        constexpr f32 BAR = 34.0F;
        constexpr f32 TILE_HEIGHT = 96.0F;

        struct FileKind
        {
        public:
            const char* Icon = icon::FILE;
            u32 Colour = 0;
            const char* Tag = "";
        };

        FileKind KindOfFile(const Look& look, const std::filesystem::path& file)
        {
            const std::string extension = file.extension().string();
            if (extension == ".glb")
            {
                return {.Icon = icon::CUBE, .Colour = look.Colours.Model, .Tag = "GLB"};
            }

            if (extension == ".ttf")
            {
                return {.Icon = icon::FONT, .Colour = look.Colours.Water, .Tag = "TTF"};
            }

            if (extension == ".png")
            {
                return {.Icon = icon::IMAGE, .Colour = look.Colours.Running, .Tag = "PNG"};
            }

            if (extension == ".wav")
            {
                return {.Icon = icon::SOUND, .Colour = look.Colours.Gate, .Tag = "WAV"};
            }

            const char* tag = extension == ".txt" ? "TXT" : extension == ".ini" ? "INI" : "";
            return {.Icon = icon::FILE, .Colour = look.Colours.Off, .Tag = tag};
        }

        usize FittingPart(const Look& look, const std::string& name, f32 width)
        {
            if (TextWidth(look, name.c_str(), look.Tag) <= width)
            {
                return name.size();
            }

            usize cut = 0;
            for (usize at = name.find_first_of("-_ ."); at != std::string::npos;
                 at = name.find_first_of("-_ .", at + 1))
            {
                if (TextWidth(look, name.substr(0, at + 1).c_str(), look.Tag) <= width)
                {
                    cut = at + 1;
                }
            }

            return cut > 0 ? cut : name.size();
        }

        void Name(const Look& look, const Box& tile, const std::string& name)
        {
            ImDrawList& list = *ImGui::GetWindowDrawList();
            const f32 width = tile.To.x - tile.From.x - 4.0F * look.Scale;
            const usize cut = FittingPart(look, name, width);
            f32 top = tile.From.y + 65.0F * look.Scale;
            list.PushClipRect(tile.From, tile.To, true);
            for (const std::string& part : {name.substr(0, cut), name.substr(cut)})
            {
                const f32 used = TextWidth(look, part.c_str(), look.Tag);
                Write(look, list,
                      {tile.From.x + std::max((tile.To.x - tile.From.x - used) * 0.5F, 2.0F * look.Scale), top},
                      look.Colours.Text, part.c_str(), look.Tag);
                top += 13.0F * look.Scale;
            }

            list.PopClipRect();
        }

        void Picture(const Look& look, const Box& thumb, const FileKind& kind, bool isFolder)
        {
            ImDrawList& list = *ImGui::GetWindowDrawList();
            list.AddRectFilledMultiColor(thumb.From, thumb.To, Paint(look.Colours.Hover), Paint(look.Colours.Hover),
                                         Paint(look.Colours.Header), Paint(look.Colours.Header));
            const char* glyph = isFolder ? icon::FOLDER : kind.Icon;
            const u32 colour = isFolder ? look.Colours.Folder : look.Colours.Dim;
            Write(
                look, list,
                {(thumb.From.x + thumb.To.x - TextWidth(look, glyph, 28.0F)) * 0.5F, thumb.From.y + 13.0F * look.Scale},
                colour, glyph, 28.0F);
            RoundCorners(list, thumb, 5.0F * look.Scale, look.Colours.Panel);
            if (isFolder)
            {
                return;
            }

            list.AddRectFilled({thumb.From.x + 2.0F * look.Scale, thumb.To.y - 2.0F * look.Scale},
                               {thumb.To.x - 2.0F * look.Scale, thumb.To.y}, Paint(kind.Colour), look.Scale);
            Write(
                look, list,
                {thumb.To.x - TextWidth(look, kind.Tag, look.Tag) - 3.0F * look.Scale, thumb.To.y - 15.0F * look.Scale},
                look.Colours.Soft, kind.Tag, look.Tag);
        }

        void Separator(const Look& look)
        {
            ImGui::SameLine(0.0F, 6.0F * look.Scale);
            const ImVec2 at = ImGui::GetCursorScreenPos();
            Write(look, *ImGui::GetWindowDrawList(), {at.x, at.y + 7.0F * look.Scale}, look.Colours.Dim, icon::RIGHT,
                  look.Tag);
            ImGui::Dummy({TextWidth(look, icon::RIGHT, look.Tag), 24.0F * look.Scale});
            ImGui::SameLine(0.0F, 6.0F * look.Scale);
        }

        void Root(const Look& look, const std::string& name)
        {
            const ImVec2 from = ImGui::GetCursorScreenPos();
            ImGui::Dummy({TextWidth(look, name.c_str()), 24.0F * look.Scale});
            Write(look, *ImGui::GetWindowDrawList(), {from.x, from.y + 5.5F * look.Scale}, look.Colours.Dim,
                  name.c_str());
            Separator(look);
        }

        bool Crumb(const Look& look, const std::string& name, bool isLast)
        {
            const ImVec2 from = ImGui::GetCursorScreenPos();
            const f32 width = TextWidth(look, name.c_str());
            const bool isPressed = ImGui::InvisibleButton(name.c_str(), {width, 24.0F * look.Scale});
            ImDrawList& list = *ImGui::GetWindowDrawList();
            const u32 colour = isLast || ImGui::IsItemHovered() ? look.Colours.Text : look.Colours.Soft;
            Write(look, list, {from.x, from.y + 5.5F * look.Scale}, colour, name.c_str());
            if (!isLast)
            {
                Separator(look);
            }

            return isPressed;
        }

        bool Arrow(const Look& look, const char* id, const char* glyph, bool isEnabled)
        {
            const ImVec2 from = ImGui::GetCursorScreenPos();
            const Box box{from, {from.x + 24.0F * look.Scale, from.y + 24.0F * look.Scale}};
            const bool isPressed = ImGui::InvisibleButton(id, {24.0F * look.Scale, 24.0F * look.Scale});
            ImDrawList& list = *ImGui::GetWindowDrawList();
            Fill(list, box, look.Colours.Header, 4.0F * look.Scale);
            Write(look, list, {from.x + 8.0F * look.Scale, from.y + 6.0F * look.Scale},
                  isEnabled ? look.Colours.Text : look.Colours.Off, glyph, look.Small);
            return isPressed && isEnabled;
        }
    }  // namespace

    ContentBrowser::ContentBrowser() : History(CONTENT_FOLDER) {}

    void ContentBrowser::Load()
    {
        Loaded = History.Current();
        Items.clear();
        std::error_code unreadable;
        for (std::filesystem::directory_iterator entry(Loaded, unreadable);
             !unreadable && entry != std::filesystem::directory_iterator{}; entry.increment(unreadable))
        {
            std::error_code unknown;
            Items.push_back({entry->path().filename().string(), entry->is_directory(unknown)});
        }

        std::ranges::sort(Items, {}, [](const Item& item) { return std::tuple{!item.IsFolder, item.Name}; });
        Tree.clear();
        for (const char* root : {CONTENT_FOLDER, SETTINGS_FOLDER})
        {
            Tree.push_back({.Folder = root});
            std::error_code unwalkable;
            for (std::filesystem::recursive_directory_iterator entry(root, unwalkable);
                 !unwalkable && entry != std::filesystem::recursive_directory_iterator{}; entry.increment(unwalkable))
            {
                std::error_code unknown;
                if (entry->is_directory(unknown))
                {
                    Tree.push_back({.Folder = entry->path(), .Depth = static_cast<u32>(entry.depth()) + 1});
                }
            }
        }

        std::ranges::sort(Tree, {}, &Branch::Folder);
    }

    std::filesystem::path ContentBrowser::Show(const Look& look, const std::string& project)
    {
        std::filesystem::path opened;
        if (Loaded != History.Current() || ImGui::GetTime() - LoadedAt >= RESCAN_SECONDS)
        {
            LoadedAt = ImGui::GetTime();
            Load();
        }

        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0.0F, 0.0F});
        ShowBar(look, project);
        if (ImGui::BeginChild("tree", {look.Sizes.FolderTreeWidth * look.Scale, 0.0F}))
        {
            ShowTree(look);
        }

        ImGui::EndChild();
        ImGui::SameLine();
        const ImVec2 edge = ImGui::GetCursorScreenPos();
        ImGui::GetWindowDrawList()->AddLine(edge, {edge.x, edge.y + ImGui::GetContentRegionAvail().y},
                                            Paint(look.Colours.Line), look.Scale);
        ImGui::SetCursorScreenPos({edge.x + 4.0F * look.Scale, edge.y});
        if (ImGui::BeginChild("tiles"))
        {
            opened = ShowTiles(look);
        }

        ImGui::EndChild();
        ImGui::PopStyleVar();
        return opened;
    }

    void ContentBrowser::ShowBar(const Look& look, const std::string& project)
    {
        const ImVec2 from = ImGui::GetCursorScreenPos();
        const f32 width = ImGui::GetContentRegionAvail().x;
        ImGui::SetCursorScreenPos({from.x + look.Sizes.Padding * look.Scale, from.y + 5.0F * look.Scale});
        if (Arrow(look, "back", icon::LEFT, History.CanGoBack()))
        {
            History.Back();
        }

        ImGui::SameLine(0.0F, 6.0F * look.Scale);
        if (Arrow(look, "forward", icon::RIGHT, History.CanGoForward()))
        {
            History.Forward();
        }

        ImGui::SameLine(0.0F, 10.0F * look.Scale);
        const std::filesystem::path current = History.Current();
        Root(look, project);
        std::filesystem::path walked;
        for (const std::filesystem::path& part : current)
        {
            walked /= part;
            if (Crumb(look, part.string(), walked == current))
            {
                History.Visit(walked);
            }
        }

        ImGui::SameLine(0.0F, 10.0F * look.Scale);
        const f32 room = from.x + width - look.Sizes.Padding * look.Scale - ImGui::GetCursorScreenPos().x;
        SearchField(look, "Search assets", Search, std::max(room, 80.0F * look.Scale), 24.0F * look.Scale);
        const f32 bottom = from.y + BAR * look.Scale;
        ImGui::GetWindowDrawList()->AddLine({from.x, bottom}, {from.x + width, bottom}, Paint(look.Colours.Line),
                                            look.Scale);
        ImGui::SetCursorScreenPos({from.x, bottom + look.Scale});
        ImGui::Dummy({0.0F, 0.0F});
    }

    void ContentBrowser::ShowTree(const Look& look)
    {
        ImDrawList& list = *ImGui::GetWindowDrawList();
        ImGui::Dummy({0.0F, 4.0F * look.Scale});
        for (const Branch& branch : Tree)
        {
            const ImVec2 from = ImGui::GetCursorScreenPos();
            const f32 width = ImGui::GetContentRegionAvail().x;
            const Box row{from, {from.x + width, from.y + look.Sizes.RowHeight * look.Scale}};
            ImGui::PushID(branch.Folder.c_str());
            const bool isPressed = ImGui::InvisibleButton("branch", {width, look.Sizes.RowHeight * look.Scale});
            ImGui::PopID();
            const bool isCurrent = branch.Folder == History.Current();
            if (isCurrent || ImGui::IsItemHovered())
            {
                Fill(list, row, look.Colours.Hover);
            }

            if (isCurrent)
            {
                Fill(list, {from, {from.x + 2.0F * look.Scale, row.To.y}}, look.Colours.Accent);
            }

            const f32 left = from.x + (look.Sizes.Padding + 14.0F * static_cast<f32>(branch.Depth)) * look.Scale;
            Write(look, list, {left, Centred(look, from.y, look.Sizes.RowHeight, look.Text)}, look.Colours.Folder,
                  icon::FOLDER);
            const std::string name = branch.Folder.filename().string();
            Write(look, list, {left + 20.0F * look.Scale, Centred(look, from.y, look.Sizes.RowHeight, look.Text)},
                  look.Colours.Text, name.c_str());
            if (isPressed)
            {
                History.Visit(branch.Folder);
            }
        }
    }

    std::filesystem::path ContentBrowser::ShowTiles(const Look& look)
    {
        std::filesystem::path opened;
        ImGui::Dummy({0.0F, 4.0F * look.Scale});
        if (Items.empty())
        {
            ImGui::TextDisabled("Nothing in this folder.");
        }

        const f32 room = ImGui::GetContentRegionAvail().x;
        const f32 columns = std::max(std::floor(room / ((look.Sizes.TileWidth + 3.0F) * look.Scale)), 1.0F);
        const f32 width = std::floor(room / columns - 3.0F * look.Scale);
        u32 shown = 0;
        for (const Item& item : Items)
        {
            if (!Holds(item.Name, Search.data()))
            {
                continue;
            }

            if (shown % static_cast<u32>(columns) != 0)
            {
                ImGui::SameLine(0.0F, 3.0F * look.Scale);
            }

            if (ShowTile(look, item, width))
            {
                opened = Loaded / item.Name;
            }

            ++shown;
        }

        return opened;
    }

    bool ContentBrowser::ShowTile(const Look& look, const Item& item, f32 width)
    {
        bool isOpened = false;
        const ImVec2 from = ImGui::GetCursorScreenPos();
        const Box tile{from, {from.x + width, from.y + TILE_HEIGHT * look.Scale}};
        ImGui::PushID(item.Name.c_str());
        if (ImGui::InvisibleButton("tile", {width, TILE_HEIGHT * look.Scale}))
        {
            Picked = item.Name;
        }

        ImGui::PopID();
        ImDrawList& list = *ImGui::GetWindowDrawList();
        const bool isPicked = Picked == item.Name;
        if (isPicked)
        {
            list.AddRectFilled(tile.From, tile.To, Paint(look.Colours.Accent, 0.12F), 6.0F * look.Scale);
            Edge(list, tile, look.Colours.Accent, 6.0F * look.Scale);
        }
        else if (ImGui::IsItemHovered())
        {
            Fill(list, tile, look.Colours.Hover, 6.0F * look.Scale);
        }

        if (ImGui::IsItemHovered())
        {
            const bool isText = !item.IsFolder && IsTextFile(item.Name);
            ImGui::SetTooltip("%s%s", item.Name.c_str(), isText ? "\nDouble-click to view" : "");
            if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
            {
                if (item.IsFolder)
                {
                    History.Visit(Loaded / item.Name);
                }

                isOpened = isText;
            }
        }

        const f32 left = from.x + (width - 78.0F * look.Scale) * 0.5F;
        const Box thumb{{left, from.y + 4.0F * look.Scale}, {left + 78.0F * look.Scale, from.y + 62.0F * look.Scale}};
        Picture(look, thumb, KindOfFile(look, item.Name), item.IsFolder);
        Name(look, tile, item.Name);
        return isOpened;
    }

}  // namespace bfrost::editor
