#pragma once

#include <math/types/types.h>

#include <raylib.h>

namespace bfrost::raylib
{

    class Picture
    {
    public:
        Picture() = default;
        ~Picture();

        Picture(Picture&&) = delete;

        bool Open(Extent2 size);
        void Close();

        const Texture2D& Texture() const [[clang::lifetimebound]]
        {
            return Target.texture;
        }

        const RenderTexture2D& Frame() const [[clang::lifetimebound]]
        {
            return Target;
        }

        bool IsOpen() const
        {
            return IsDrawing;
        }

    private:
        RenderTexture2D Target{};
        bool IsDrawing = false;
    };

}  // namespace bfrost::raylib
