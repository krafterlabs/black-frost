#include "panels/folderHistory.h"
#include "panels/logLines.h"
#include "settings.h"
#include "textSearch.h"

#include <doctest/doctest.h>

#include <vector>

namespace
{
    using bfrost::editor::Area;
    using bfrost::editor::EditorSettings;
    using bfrost::editor::FolderHistory;
    using bfrost::editor::PanelId;
    using Tabs = std::vector<PanelId>;
    using bfrost::editor::LogFilter;
    using bfrost::editor::LogLine;
    using bfrost::editor::Severity;

    EditorSettings Read(std::string_view text)
    {
        bfrost::Config file;
        file.LoadText(text);
        return bfrost::editor::ReadEditorSettings(file);
    }

    const Tabs& TabsOf(const EditorSettings& settings, Area area)
    {
        return settings.Layout.Areas[static_cast<std::size_t>(area)];
    }

    TEST_CASE("LayoutDefaultsAreTheDesignsLayout")
    {
        const EditorSettings settings = Read("");

        CHECK(TabsOf(settings, Area::LeftTop) == Tabs{PanelId::Hierarchy});
        CHECK(TabsOf(settings, Area::LeftBottom) == Tabs{PanelId::Properties});
        CHECK(TabsOf(settings, Area::Centre) == Tabs{PanelId::Scene, PanelId::Game});
        CHECK(TabsOf(settings, Area::BottomLeft) == Tabs{PanelId::Content});
        CHECK(TabsOf(settings, Area::BottomRight) == Tabs{PanelId::Console, PanelId::Statistics});
        CHECK(settings.Layout.Front == Tabs{PanelId::Console, PanelId::Game});
        CHECK(settings.Layout.Hidden.empty());
        CHECK(settings.Layout.ToolbarHeight == 46.0F);
        CHECK(settings.Layout.StatusHeight == 24.0F);
        CHECK(settings.Layout.RowHeight == 22.0F);
        CHECK(settings.Layout.HasToolbar);
        CHECK(settings.Layout.HasShadows);
    }

    TEST_CASE("LayoutPanelsGoWhereTheFileSaysInItsOrder")
    {
        const EditorSettings settings = Read("[panels]\nleftTop = game,hierarchy\ncentre = scene\nhidden = statistics\n"
                                             "[bars]\ntoolbar = false\nstatusHeight = 30\n[look]\nshadows = false\n");

        CHECK(TabsOf(settings, Area::LeftTop) == Tabs{PanelId::Game, PanelId::Hierarchy});
        CHECK(TabsOf(settings, Area::Centre) == Tabs{PanelId::Scene});
        CHECK(settings.Layout.Hidden == Tabs{PanelId::Statistics});
        CHECK_FALSE(settings.Layout.HasToolbar);
        CHECK(settings.Layout.StatusHeight == 30.0F);
        CHECK_FALSE(settings.Layout.HasShadows);
    }

    TEST_CASE("LayoutBadNamesAreIgnoredAndALostPanelGoesBackToItsUsualArea")
    {
        const EditorSettings settings =
            Read("[panels]\nleftTop = hierarchy, boat, hierarchy\nleftBottom = hierarchy\nbottomLeft =\n"
                 "[sizes]\nrowHeight = 900\npanelGap = -3\n");

        CHECK(TabsOf(settings, Area::LeftTop) == Tabs{PanelId::Hierarchy});
        CHECK(TabsOf(settings, Area::LeftBottom) == Tabs{PanelId::Properties});
        CHECK(TabsOf(settings, Area::BottomLeft) == Tabs{PanelId::Content});
        CHECK(settings.Layout.RowHeight == 40.0F);
        CHECK(settings.Layout.PanelGap == 0.0F);
    }

    TEST_CASE("TextSearchIgnoresCaseAndAnEmptySearchHoldsEverything")
    {
        const std::string_view name = "Jet.glb";

        const bool isFound = bfrost::editor::Holds(name, "jET");
        const bool isEmptyFound = bfrost::editor::Holds("", "");
        const bool isStrangerFound = bfrost::editor::Holds(name, "boat");

        CHECK(isFound);
        CHECK(isEmptyFound);
        CHECK_FALSE(isStrangerFound);
    }

    TEST_CASE("LogLineSplitsIntoTimeSourceLevelAndMessage")
    {
        const std::string_view text = "[bfrost::Audio] 12:04:32.518: WARN: wind.wav not found: silent";

        const LogLine line = bfrost::editor::ParseLine(text);

        CHECK(line.Level == Severity::Warning);
        CHECK(line.Time == "12:04:32");
        CHECK(line.Source == "audio");
        CHECK(line.Message == "wind.wav not found: silent");
    }

    TEST_CASE("LogLineCountsCriticalAsAnErrorAndTraceAsInformation")
    {
        const LogLine critical = bfrost::editor::ParseLine("[bfrost::Engine] 01:02:03.000: CRITICAL: gone");
        const LogLine trace = bfrost::editor::ParseLine("[bfrost::Engine] 01:02:03.000: TRACE: step");

        CHECK(critical.Level == Severity::Error);
        CHECK(trace.Level == Severity::Info);
    }

    TEST_CASE("LogLineOfAnUnknownShapeIsKeptWholeAsTheMessage")
    {
        const LogLine broken = bfrost::editor::ParseLine("[half a line");
        const LogLine empty = bfrost::editor::ParseLine("");

        CHECK(broken.Message == "[half a line");
        CHECK(broken.Time.empty());
        CHECK(broken.Source.empty());
        CHECK(empty.Message.empty());
    }

    TEST_CASE("LogFilterHidesALevelAndSearchesSourceAndMessage")
    {
        const LogLine line = bfrost::editor::ParseLine("[bfrost::Audio] 12:04:32.518: WARN: wind.wav not found");

        const bool isShown = bfrost::editor::Passes(line, {});
        const bool isHidden = !bfrost::editor::Passes(line, {.ShowsWarnings = false});
        const bool isFoundBySource = bfrost::editor::Passes(line, {.Search = "AUDIO"});
        const bool isFoundByMessage = bfrost::editor::Passes(line, {.Search = "Wind"});
        const bool isStrangerFound = bfrost::editor::Passes(line, {.Search = "boat"});

        CHECK(isShown);
        CHECK(isHidden);
        CHECK(isFoundBySource);
        CHECK(isFoundByMessage);
        CHECK_FALSE(isStrangerFound);
    }

    TEST_CASE("LogCountsEachLevel")
    {
        const std::vector<LogLine> lines{
            {.Level = Severity::Info}, {.Level = Severity::Error}, {.Level = Severity::Error}};

        const bfrost::editor::LogCounts counts = bfrost::editor::CountOf(lines);

        CHECK(counts.Info == 1);
        CHECK(counts.Warnings == 0);
        CHECK(counts.Errors == 2);
    }

    TEST_CASE("FolderHistoryStartsWithNowhereToGo")
    {
        FolderHistory history{"assetsSrc"};

        history.Back();
        history.Forward();

        CHECK_FALSE(history.CanGoBack());
        CHECK_FALSE(history.CanGoForward());
        CHECK(history.Current() == "assetsSrc");
    }

    TEST_CASE("FolderHistoryGoesBackAndForwardAndForgetsTheWayOnAfterANewVisit")
    {
        FolderHistory history{"assetsSrc"};
        history.Visit("assetsSrc/jet");

        history.Back();
        const bool canReturn = history.CanGoForward();
        history.Forward();
        const bool isReturned = history.Current() == "assetsSrc/jet";
        history.Back();
        history.Visit("assetsSrc/village");

        CHECK(canReturn);
        CHECK(isReturned);
        CHECK_FALSE(history.CanGoForward());
        CHECK(history.Current() == "assetsSrc/village");
    }

    TEST_CASE("FolderHistoryIgnoresAVisitToTheFolderItIsIn")
    {
        FolderHistory history{"assetsSrc"};

        history.Visit("assetsSrc");

        CHECK_FALSE(history.CanGoBack());
    }
}  // namespace
