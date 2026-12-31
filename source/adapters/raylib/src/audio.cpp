#include <base/diagnostics/logMacros.h>

#include <audio/audio.h>
#include <raylib.h>

#include <algorithm>
#include <utility>
#include <vector>

namespace bfrost::raylib
{
    namespace
    {
        constexpr u32 SAMPLE_BYTES = 2;
        constexpr f32 PEAK = 32767.0F;

        void Append(std::vector<unsigned char>& bytes, u32 value, u32 count)
        {
            for (u32 at = 0; at < count; ++at)
            {
                bytes.push_back(static_cast<unsigned char>(value >> (at * 8)));
            }
        }

        void Append(std::vector<unsigned char>& bytes, std::string_view tag)
        {
            bytes.insert(bytes.end(), tag.begin(), tag.end());
        }

        std::vector<unsigned char> Wave(std::span<const f32> samples, u32 rate)
        {
            const u32 size = static_cast<u32>(samples.size()) * SAMPLE_BYTES;
            std::vector<unsigned char> bytes;
            bytes.reserve(size + 44);
            Append(bytes, "RIFF");
            Append(bytes, size + 36, 4);
            Append(bytes, "WAVEfmt ");
            Append(bytes, 16, 4);
            Append(bytes, 1, 2);
            Append(bytes, 1, 2);
            Append(bytes, rate, 4);
            Append(bytes, rate * SAMPLE_BYTES, 4);
            Append(bytes, SAMPLE_BYTES, 2);
            Append(bytes, SAMPLE_BYTES * 8, 2);
            Append(bytes, "data");
            Append(bytes, size, 4);
            for (const f32 sample : samples)
            {
                const auto level = static_cast<i16>(std::clamp(sample, -1.0F, 1.0F) * PEAK);
                Append(bytes, static_cast<u16>(level), SAMPLE_BYTES);
            }

            return bytes;
        }

        struct Sound
        {
        public:
            std::vector<unsigned char> Bytes;
            Music Stream{};
        };

        class RaylibAudio final : public audio::Audio
        {
        public:
            explicit RaylibAudio(f32 volume)
            {
                InitAudioDevice();
                if (!IsAudioDeviceReady())
                {
                    BFROST_LOG_WARN(Engine, "audio device not opened");
                    return;
                }

                SetMasterVolume(std::clamp(volume, 0.0F, 1.0F));
            }

            ~RaylibAudio() override
            {
                for (const Sound& loaded : Sounds)
                {
                    UnloadMusicStream(loaded.Stream);
                }

                if (IsAudioDeviceReady())
                {
                    CloseAudioDevice();
                }
            }

            void SetVolume(f32 volume) override
            {
                SetMasterVolume(std::clamp(volume, 0.0F, 1.0F));
            }

            u32 Add(std::span<const f32> samples, u32 rate) override
            {
                if (samples.empty() || rate == 0)
                {
                    return 0;
                }

                return AddWave(Wave(samples, rate));
            }

            u32 AddWave(std::span<const unsigned char> wave) override
            {
                if (!IsAudioDeviceReady() || wave.empty())
                {
                    return 0;
                }

                Sound loaded{.Bytes{wave.begin(), wave.end()}};
                loaded.Stream =
                    LoadMusicStreamFromMemory(".wav", loaded.Bytes.data(), static_cast<int>(loaded.Bytes.size()));
                if (!IsMusicValid(loaded.Stream))
                {
                    BFROST_LOG_ERROR(Engine, "sound not loaded bytes={}", wave.size());
                    return 0;
                }

                Sounds.push_back(std::move(loaded));
                return static_cast<u32>(Sounds.size());
            }

            void Play(u32 sound) override
            {
                if (Sound* loaded = Find(sound))
                {
                    loaded->Stream.looping = false;
                    StopMusicStream(loaded->Stream);
                    PlayMusicStream(loaded->Stream);
                }
            }

            void Loop(u32 sound, f32 volume, f32 pitch) override
            {
                if (Sound* loaded = Find(sound))
                {
                    loaded->Stream.looping = true;
                    SetMusicVolume(loaded->Stream, std::max(volume, 0.0F));
                    SetMusicPitch(loaded->Stream, std::max(pitch, 0.01F));
                    if (!IsMusicStreamPlaying(loaded->Stream))
                    {
                        PlayMusicStream(loaded->Stream);
                    }
                }
            }

            void Update() override
            {
                for (const Sound& loaded : Sounds)
                {
                    UpdateMusicStream(loaded.Stream);
                }
            }

        private:
            Sound* Find(u32 sound)
            {
                return sound == 0 || sound > Sounds.size() ? nullptr : &Sounds[sound - 1];
            }

        private:
            std::vector<Sound> Sounds;
        };
    }  // namespace

}  // namespace bfrost::raylib

namespace bfrost::audio
{

    std::unique_ptr<Audio> Audio::Create(f32 volume)
    {
        return std::make_unique<raylib::RaylibAudio>(volume);
    }

}  // namespace bfrost::audio
