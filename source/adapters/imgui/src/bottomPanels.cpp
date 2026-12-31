#include "bottomPanels.h"

#include <base/diagnostics/log.h>

#include <imgui.h>

#include <algorithm>
#include <string_view>
#include <system_error>
#include <tuple>
#include <utility>

namespace bfrost::imgui
{
    namespace
    {
        constexpr std::string_view CONTENT_FOLDER = "assetsSrc";
        constexpr f32 TILE_WIDTH = 108.0F;
        constexpr f32 PICTURE_HEIGHT = 52.0F;

        ImVec4 ColourOf(std::string_view line)
        {
            if (line.find(": ERROR: ") != std::string_view::npos || line.find(": CRITICAL: ") != std::string_view::npos)
            {
                return {0.95F, 0.38F, 0.34F, 1.0F};
            }

            if (line.find(": WARN: ") != std::string_view::npos)
            {
                return {0.93F, 0.74F, 0.30F, 1.0F};
            }

            return ImGui::GetStyleColorVec4(line.find(": TRACE: ") != std::string_view::npos ? ImGuiCol_TextDisabled
                                                                                             : ImGuiCol_Text);
        }

        void DrawFolder(ImDrawList& list, ImVec2 at, f32 width, f32 height)
        {
            list.AddRectFilled(at, {at.x + width * 0.45F, at.y + height * 0.3F}, IM_COL32(62, 86, 98, 255), 3.0F);
            list.AddRectFilled({at.x, at.y + height * 0.14F}, {at.x + width, at.y + height},
                               IM_COL32(88, 120, 134, 255), 4.0F);
        }

        void DrawFile(ImDrawList& list, ImVec2 at, f32 width, f32 height, const char* kind)
        {
            const f32 sheet = width * 0.66F;
            const f32 left = at.x + (width - sheet) * 0.5F;
            list.AddRectFilled({left, at.y}, {left + sheet, at.y + height}, IM_COL32(48, 48, 50, 255), 4.0F);
            const ImVec2 size = ImGui::CalcTextSize(kind);
            list.AddText({left + (sheet - size.x) * 0.5F, at.y + (height - size.y) * 0.5F},
                         IM_COL32(190, 190, 192, 255), kind);
        }
    }  // namespace

    void LogPanel::Show()
    {
        const u64 written = Log::Instance().Written();
        const bool hasNewLines = std::exchange(Read, written) != written;
        if (hasNewLines)
        {
            Lines = Log::Instance().Lines();
        }

        const bool isAtEnd = ImGui::GetScrollY() >= ImGui::GetScrollMaxY();
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(Lines.size()));
        while (clipper.Step())
        {
            for (int at = clipper.DisplayStart; at < clipper.DisplayEnd; ++at)
            {
                const std::string& line = Lines[static_cast<usize>(at)];
                ImGui::PushStyleColor(ImGuiCol_Text, ColourOf(line));
                ImGui::TextUnformatted(line.data(), line.data() + line.size());
                ImGui::PopStyleColor();
            }
        }

        if (hasNewLines && isAtEnd)
        {
            ImGui::SetScrollHereY(1.0F);
        }
    }

    void ContentBrowser::Open(const std::filesystem::path& folder)
    {
        Folder = folder;
        Items.clear();
        std::error_code unreadable;
        for (std::filesystem::directory_iterator entry(Folder, unreadable);
             !unreadable && entry != std::filesystem::directory_iterator{}; entry.increment(unreadable))
        {
            std::error_code unknown;
            Items.push_back({entry->path().filename().string(), entry->is_directory(unknown)});
        }

        std::ranges::sort(Items, {}, [](const Item& item) { return std::tuple{!item.IsFolder, item.Name}; });
    }

    void ContentBrowser::Show()
    {
        if (Folder.empty())
        {
            Open(CONTENT_FOLDER);
        }

        std::filesystem::path next;
        if (Folder != CONTENT_FOLDER)
        {
            if (ImGui::ArrowButton("back", ImGuiDir_Left))
            {
                next = Folder.parent_path();
            }

            ImGui::SameLine();
        }

        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(Folder.generic_string().c_str());
        ImGui::SameLine(std::max(ImGui::GetContentRegionAvail().x * 0.5F, 200.0F));
        ImGui::SetNextItemWidth(-1.0F);
        ImGui::InputTextWithHint("##search", "Search...", Search.data(), Search.size());
        ImGui::Separator();

        if (ImGui::BeginChild("tiles"))
        {
            if (Items.empty())
            {
                ImGui::TextDisabled("Nothing in this folder.");
            }

            const std::string_view search{Search.data()};
            const f32 right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
            for (const Item& item : Items)
            {
                if (!search.empty() && item.Name.find(search) == std::string::npos)
                {
                    continue;
                }

                ShowTile(item, next);
                if (ImGui::GetItemRectMax().x + TILE_WIDTH + ImGui::GetStyle().ItemSpacing.x < right)
                {
                    ImGui::SameLine();
                }
            }
        }

        ImGui::EndChild();
        if (!next.empty())
        {
            Open(next);
        }
    }

    void ContentBrowser::ShowTile(const Item& item, std::filesystem::path& next) const
    {
        const ImVec2 at = ImGui::GetCursorScreenPos();
        const ImVec2 size{TILE_WIDTH, PICTURE_HEIGHT + ImGui::GetTextLineHeight() + 12.0F};
        ImGui::PushID(item.Name.c_str());
        ImGui::InvisibleButton("tile", size);
        ImDrawList& list = *ImGui::GetWindowDrawList();
        if (ImGui::IsItemHovered())
        {
            list.AddRectFilled(at, {at.x + size.x, at.y + size.y}, ImGui::GetColorU32(ImGuiCol_HeaderHovered), 4.0F);
            ImGui::SetTooltip("%s", item.Name.c_str());
            if (item.IsFolder && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
            {
                next = Folder / item.Name;
            }
        }

        const ImVec2 picture{at.x + 14.0F, at.y + 6.0F};
        if (item.IsFolder)
        {
            DrawFolder(list, picture, size.x - 28.0F, PICTURE_HEIGHT);
        }
        else
        {
            const std::string kind = std::filesystem::path(item.Name).extension().string();
            DrawFile(list, picture, size.x - 28.0F, PICTURE_HEIGHT, kind.c_str());
        }

        const f32 width = ImGui::CalcTextSize(item.Name.c_str()).x;
        const f32 top = at.y + PICTURE_HEIGHT + 9.0F;
        list.PushClipRect(at, {at.x + size.x, at.y + size.y}, true);
        list.AddText({at.x + std::max((size.x - width) * 0.5F, 2.0F), top}, ImGui::GetColorU32(ImGuiCol_Text),
                     item.Name.c_str());
        list.PopClipRect();
        ImGui::PopID();
    }

}  // namespace bfrost::imgui
