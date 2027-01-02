#pragma once

#include "game/rimeGame.h"
#include "jetFighter.h"
#include "view/scenery.h"

#include <application/application.h>
#include <base/buildConfig.h>

#include <assets/assetPack.h>
#include <assets/packFormat.h>
#include <doctest/doctest.h>
#include <testing/fakeAudio.h>
#include <testing/fakeWindow.h>
#include <testing/meshPack.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>
#include <set>
#include <string>
#include <vector>

namespace rimerun::testing
{
    using bfrost::f32;
    using bfrost::u32;
    using bfrost::platform::Button;

    constexpr u32 LAND_IDS = 100'000;
    constexpr u32 BODY = 3;
    constexpr u32 FLAME = 4;
    constexpr u32 NEXT_GATE = 5;
    constexpr u32 OTHER_GATE = 6;
    constexpr u32 CRASH_SOUND = 2;
    constexpr u32 GUN_SOUND = 3;
    constexpr u32 MOVE_SOUND = 9;
    constexpr u32 CONFIRM_SOUND = 10;
    constexpr u32 COUNT_SOUND = 11;
    constexpr u32 GO_SOUND = 12;
    constexpr u32 GATE_SOUND = 13;
    constexpr u32 FINISH_SOUND = 14;
    constexpr u32 LOSE_SOUND = 15;
    constexpr u32 WIND_SOUND = 16;
    constexpr u32 MENU_MUSIC = 17;
    constexpr u32 FLIGHT_MUSIC = 18;
    constexpr int PAST_THE_COUNTDOWN = 200;
    constexpr bfrost::u64 FRAME_MICROSECONDS = 16'667;

    struct Screen
    {
    public:
        std::vector<std::string> Texts;
        std::map<u32, bfrost::Transform> Meshes;
        std::set<u32> Drawn;
        std::vector<std::size_t> Shapes;
        std::size_t LookValues = 0;
        std::size_t FontBytes = 0;
        bool HasBothShaders = false;
        u32 MeshCount = 0;
        u32 LandCount = 0;
        bfrost::renderer::Camera View;
    };

    class RecordingRenderer final : public bfrost::renderer::Renderer
    {
    public:
        explicit RecordingRenderer(Screen& screen) : Seen(screen) {}

        u32 AddMesh(std::span<const bfrost::Vec3> corners, std::span<const bfrost::Color> tints) override
        {
            REQUIRE(corners.size() == tints.size());
            if (std::ranges::any_of(tints, [](const bfrost::Color& tint)
                                    { return tint.A == TERRAIN_MARK || tint.A == FOLIAGE_MARK; }))
            {
                return ++Seen.LandCount + LAND_IDS;
            }

            Seen.Shapes.push_back(corners.size());
            return ++Seen.MeshCount;
        }

        void SetShaders(const bfrost::renderer::GameShaders& shaders) override
        {
            Seen.LookValues = shaders.Values.size();
            Seen.HasBothShaders = shaders.SurfaceCode != nullptr && shaders.BackgroundCode != nullptr;
        }

        bool SetFont(std::span<const unsigned char> font) override
        {
            Seen.FontBytes = font.size();
            return true;
        }

        u32 AddImage(std::span<const unsigned char>) override
        {
            return 1;
        }

        void DrawImage(u32, bfrost::Vec2, bfrost::Vec2) override {}

        void BeginFrame(const bfrost::renderer::Camera& camera) override
        {
            Seen.View = camera;
            Seen.Texts.clear();
            Seen.Drawn.clear();
        }

        void DrawBox(const bfrost::Transform&, bfrost::Color) override {}

        void DrawMesh(u32 mesh, const bfrost::Transform& transform) override
        {
            Seen.Meshes[mesh] = transform;
            Seen.Drawn.insert(mesh);
        }

        void EndWorld() override {}

        bfrost::f32 PixelDensity() const override
        {
            return 1.0F;
        }

        bfrost::Vec2 ScreenSize() const override
        {
            return {1280.0F, 720.0F};
        }

        void DrawText(std::string_view text, bfrost::Vec2, f32, bfrost::Color) override
        {
            Seen.Texts.emplace_back(text);
        }

        void DrawRect(bfrost::Vec2, bfrost::Vec2, bfrost::Color) override {}

        bfrost::u32 SetPixels(bfrost::u32, bfrost::Extent2, std::span<const unsigned char>) override
        {
            return 0;
        }

        void DrawTriangles(bfrost::u32, std::span<const bfrost::renderer::Corner>, std::span<const bfrost::u16>,
                           bfrost::Vec2, bfrost::Vec2) override
        {
        }

        bfrost::renderer::FrameStats Stats() const override
        {
            return {};
        }

        std::string_view Backend() const override
        {
            return "recording";
        }

        void EndFrame() override {}

    private:
        Screen& Seen;
    };

    inline void Append(std::vector<unsigned char>& bytes, bfrost::u64 value, int size)
    {
        for (int part = 0; part < size; ++part)
        {
            bytes.push_back(static_cast<unsigned char>(value >> (part * 8)));
        }
    }

    inline std::vector<unsigned char> JetAndFontPack()
    {
        namespace assets = bfrost::assets;
        const std::vector<unsigned char> jet = bfrost::testing::MeshPack();
        const std::vector<unsigned char> font{'f', 'o', 'n', 't'};
        const bfrost::u64 fontName = assets::HashName("Rajdhani-SemiBold.ttf");
        std::vector<unsigned char> blob = assets::Deflate(font);
        assets::Scramble(blob, fontName);

        const std::size_t jetBlob = assets::PACK_HEADER_SIZE + assets::PACK_ENTRY_SIZE;
        const std::size_t first = assets::PACK_HEADER_SIZE + (2 * assets::PACK_ENTRY_SIZE);
        std::vector<unsigned char> pack(jet.begin(), jet.begin() + 8);
        Append(pack, 2, 4);
        pack.insert(pack.end(), jet.begin() + 12, jet.begin() + 20);
        Append(pack, first, 4);
        pack.insert(pack.end(), jet.begin() + 24, jet.begin() + static_cast<std::ptrdiff_t>(jetBlob));
        Append(pack, fontName, 8);
        Append(pack, first + jet.size() - jetBlob, 4);
        Append(pack, blob.size(), 4);
        Append(pack, font.size(), 4);
        Append(pack, assets::Checksum(font), 4);
        pack.insert(pack.end(), jet.begin() + static_cast<std::ptrdiff_t>(jetBlob), jet.end());
        pack.insert(pack.end(), blob.begin(), blob.end());
        return pack;
    }

    class Session
    {
    public:
        explicit Session(bool isFocused = true, bool isInFreeFlight = true)
            : App({.Window = std::make_unique<FakeWindow>(WindowState),
                   .Renderer = std::make_unique<RecordingRenderer>(Seen),
                   .Audio = std::make_unique<FakeAudio>(Mixer),
                   .Assets = bfrost::assets::AssetPack::LoadFromMemory(JetAndFontPack())},
                  rimerun::CreateJetFighter())
        {
            WindowState.IsFocused = isFocused;
            Play(LOADING_FRAMES + 1);
            if (isInFreeFlight)
            {
                Tap(Button::S);
                Tap(Button::S);
                Tap(Button::Enter);
            }
        }

        void FlyTheCourse(int frames)
        {
            for (int frame = 0; frame < frames && !Shows("FINISH"); ++frame)
            {
                SteerAtTheNextGate();
                Play(1);
            }

            WindowState.Down.clear();
        }

        void Play(int frames)
        {
            for (int frame = 0; frame < frames; ++frame)
            {
                WindowState.Microseconds += FRAME_MICROSECONDS;
                REQUIRE(App.Frame());
            }
        }

        void PlayUntilShown(std::string_view words, int frames)
        {
            for (int frame = 0; frame < frames && !Shows(words); ++frame)
            {
                Play(1);
            }
        }

        void Tap(Button button)
        {
            WindowState.Down.insert(button);
            Play(1);
            WindowState.Down.erase(button);
            Play(1);
        }

        void Hold(Button button, int frames)
        {
            WindowState.Down.insert(button);
            Play(frames);
            WindowState.Down.erase(button);
        }

        std::ptrdiff_t Heard(u32 sound) const
        {
            return std::ranges::count(Mixer.Played, sound);
        }

        bool Shows(std::string_view words) const
        {
            return std::ranges::any_of(Seen.Texts, [words](const std::string& text)
                                       { return text.find(words) != std::string::npos; });
        }

        std::string After(std::string_view label) const
        {
            const auto last = std::ranges::find(Seen.Texts.rbegin(), Seen.Texts.rend(), label);
            return last == Seen.Texts.rbegin() || last == Seen.Texts.rend() ? std::string{} : *std::prev(last);
        }

        std::size_t FontBytes() const
        {
            return Seen.FontBytes;
        }

        bfrost::Vec3 JetPosition() const
        {
            return Seen.Meshes.at(BODY).Position;
        }

        std::size_t ShapeSize(std::size_t at) const
        {
            return Seen.Shapes.at(at);
        }

        std::size_t LookValues() const
        {
            return Seen.LookValues;
        }

        bool HasBothShaders() const
        {
            return Seen.HasBothShaders;
        }

        const FakeMixer& Audio() const [[clang::lifetimebound]]
        {
            return Mixer;
        }

        bfrost::Vec3 CameraPosition() const
        {
            return Seen.View.Position;
        }

        f32 Size(u32 mesh) const
        {
            return Seen.Drawn.contains(mesh) ? Seen.Meshes.at(mesh).Scale.x : 0.0F;
        }

        u32 MeshCount() const
        {
            return Seen.MeshCount;
        }

        FakeWindowState& Window() [[clang::lifetimebound]]
        {
            return WindowState;
        }

        bool Frame()
        {
            return App.Frame();
        }

    private:
        void SteerAtTheNextGate()
        {
            const bfrost::Transform& jet = Seen.Meshes.at(Seen.Drawn.contains(BODY) ? BODY : Seen.MeshCount - 1U);
            const bfrost::Vec3 to = Seen.Meshes.at(NEXT_GATE).Position - jet.Position;
            const bfrost::Vec3 ahead = jet.Rotation * bfrost::Vec3{0.0F, 0.0F, -1.0F};
            const f32 turn =
                std::remainder(std::atan2(to.x, -to.z) - std::atan2(ahead.x, -ahead.z), 2.0F * std::numbers::pi_v<f32>);
            const f32 climb = std::atan2(to.y, std::hypot(to.x, to.z)) - std::asin(ahead.y);
            WindowState.Down.clear();
            if (std::abs(turn) > 0.03F)
            {
                WindowState.Down.insert(turn > 0.0F ? Button::D : Button::A);
            }

            if (std::abs(climb) > 0.03F)
            {
                WindowState.Down.insert(climb > 0.0F ? Button::W : Button::S);
            }
        }

    private:
        FakeWindowState WindowState;
        Screen Seen;
        FakeMixer Mixer;
        bfrost::application::Application App;
    };
}  // namespace rimerun::testing
