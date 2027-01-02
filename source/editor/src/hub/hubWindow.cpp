#include "hubWindow.h"

#include "imgui/fonts.h"
#include "imgui/host.h"
#include "imgui/widgets.h"
#include "job.h"
#include "projects.h"

#include <array>
#include <string>
#include <utility>

namespace bfrost::editor
{
    namespace
    {
        using NameField = std::array<char, 80>;

        class Hub final : public application::EditorWindow
        {
        public:
            Hub(const EditorSettings& settings, std::filesystem::path root)
                : Settings(settings),
                  Style(ApplyTheme(ImGui::GetStyle(), Settings)),
                  Root(std::move(root)),
                  Projects(ListProjects(Root))
            {
                LoadFonts();
            }

            Extent2 PictureSize(Vec2) const override
            {
                return {1, 1};
            }

            bool IsTyping() const override
            {
                return true;
            }

            application::EditorRequests TakeRequests() override
            {
                return std::exchange(Requests, {});
            }

            bool Draw(world::World&, const application::DebugReport& report, u32,
                      const application::DebugPointer& pointer, renderer::Renderer& renderer) override
            {
                Layer.Begin(pointer, report.Screen, report.PixelDensity, report.FrameSeconds);
                Running.Update();
                ShowScreen();
                Layer.End(renderer);
                return true;
            }

        private:
            void ShowScreen()
            {
                const ImGuiViewport& screen = *ImGui::GetMainViewport();
                ImGui::SetNextWindowPos(screen.WorkPos);
                ImGui::SetNextWindowSize(screen.WorkSize);
                // NOLINTNEXTLINE(bugprone-signed-bitwise): Dear ImGui's flags are int
                constexpr ImGuiWindowFlags flags =
                    ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings;
                if (ImGui::Begin("Projects", nullptr, flags))
                {
                    ImGui::TextUnformatted("Blackfrost projects");
                    ImGui::TextDisabled("Closing this window also closes an editor opened from it.");
                    ImGui::Separator();
                    ShowProjects();
                    ShowNew();
                    ShowDelete();
                    ShowLog();
                }

                ImGui::End();
            }

            void ShowProjects()
            {
                if (Projects.empty())
                {
                    ImGui::TextDisabled("No project in games/ yet.");
                }

                for (const ProjectEntry& project : Projects)
                {
                    ImGui::PushID(project.Name.c_str());
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextUnformatted(project.Name.c_str());
                    ImGui::SameLine(ImGui::GetFontSize() * 14.0F);
                    ImGui::BeginDisabled(Running.State() == JobState::Running);
                    if (ImGui::Button("Open"))
                    {
                        Running.Start(OpenCommand(Root, project.Folder), Settings.LogLines);
                    }

                    ImGui::SameLine();
                    if (ImGui::Button("Delete"))
                    {
                        Doomed = project.Folder;
                        Typed = {};
                        Notice.clear();
                    }

                    ImGui::EndDisabled();
                    ImGui::SameLine();
                    ImGui::TextDisabled("%s", project.Folder.string().c_str());
                    ImGui::PopID();
                }
            }

            void ShowNew()
            {
                ImGui::Separator();
                ImGui::SetNextItemWidth(ImGui::GetFontSize() * 14.0F);
                ImGui::InputTextWithHint("##name", "Name of a new game", Wanted.data(), Wanted.size());
                ImGui::SameLine();
                ImGui::BeginDisabled(Running.State() == JobState::Running);
                if (ImGui::Button("New project"))
                {
                    const NewCommand wanted = NewProject(Root, Wanted.data());
                    Notice = wanted.Problem;
                    if (Notice.empty())
                    {
                        Wanted = {};
                        Running.Start(wanted.Words, Settings.LogLines);
                        Failure = "The project was not made; see the log below.";
                    }
                }

                ImGui::EndDisabled();

                if (!Notice.empty())
                {
                    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(Paint(Style.Colours.Warning)), "%s",
                                       Notice.c_str());
                }
            }

            void ShowDelete()
            {
                if (Doomed.empty())
                {
                    return;
                }

                ImGui::Separator();
                ImGui::Text("Move to the Trash: %s", Doomed.string().c_str());
                ImGui::SetNextItemWidth(ImGui::GetFontSize() * 14.0F);
                ImGui::InputTextWithHint("##typed", "Type the folder name", Typed.data(), Typed.size());
                ImGui::SameLine();
                const std::string refused = WhyNotTrash(Root, Doomed, Typed.data());
                ImGui::BeginDisabled(!refused.empty() || Running.State() == JobState::Running);
                const bool isAgreed = ImGui::Button("Move to Trash");
                ImGui::EndDisabled();
                ImGui::SameLine();
                const bool isCancelled = ImGui::Button("Cancel");
                ImGui::TextDisabled("%s", refused.c_str());
                if (isAgreed)
                {
                    Running.Start({"trash", Doomed.string()}, Settings.LogLines);
                    Failure = "The Trash refused it; nothing was removed by the hub.";
                }

                if (isAgreed || isCancelled)
                {
                    Doomed.clear();
                }
            }

            void ShowLog()
            {
                if (!Failure.empty() && Running.State() != JobState::Running)
                {
                    Notice = Running.State() == JobState::Done ? "" : Failure;
                    Failure.clear();
                    Projects = ListProjects(Root);
                }

                ImGui::Separator();
                if (ImGui::BeginChild("log", {0.0F, 0.0F}, ImGuiChildFlags_Borders))
                {
                    for (const std::string& line : Running.Lines())
                    {
                        ImGui::TextUnformatted(line.c_str());
                    }
                }

                ImGui::EndChild();
            }

        private:
            Host Layer;
            EditorSettings Settings;
            Look Style;
            std::filesystem::path Root;
            std::vector<ProjectEntry> Projects;
            Job Running;
            application::EditorRequests Requests;
            std::filesystem::path Doomed;
            std::string Notice;
            std::string Failure;
            NameField Wanted{};
            NameField Typed{};
        };
    }  // namespace

    std::unique_ptr<application::EditorWindow> MakeHub(const EditorSettings& settings,
                                                       const std::filesystem::path& root)
    {
        return std::make_unique<Hub>(settings, root);
    }

}  // namespace bfrost::editor
