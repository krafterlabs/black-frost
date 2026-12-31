#include "folderHistory.h"

namespace bfrost::editor
{

    FolderHistory::FolderHistory(const std::filesystem::path& first) : Visited{first} {}

    const std::filesystem::path& FolderHistory::Current() const
    {
        return Visited[At];
    }

    bool FolderHistory::CanGoBack() const
    {
        return At > 0;
    }

    bool FolderHistory::CanGoForward() const
    {
        return At + 1 < Visited.size();
    }

    void FolderHistory::Visit(const std::filesystem::path& folder)
    {
        if (folder == Current())
        {
            return;
        }

        Visited.resize(At + 1);
        Visited.push_back(folder);
        ++At;
    }

    void FolderHistory::Back()
    {
        At -= CanGoBack() ? 1 : 0;
    }

    void FolderHistory::Forward()
    {
        At += CanGoForward() ? 1 : 0;
    }

}  // namespace bfrost::editor
