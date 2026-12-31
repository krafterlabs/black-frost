#pragma once

#include <math/types/types.h>

namespace bfrost::raylib
{

        struct DrawConstants
        {
        public:
            Mat4 Mvp;
            Mat4 Model;
        };

        struct ViewConstants
        {
        public:
            Vec4 Eye;
        };

        struct ScreenConstants
        {
        public:
            Vec4 Forward;
            Vec4 Right;
            Vec4 Up;
            Vec4 Resolution;
        };

        static_assert(sizeof(DrawConstants) == 8 * sizeof(Vec4));
        static_assert(sizeof(ViewConstants) == sizeof(Vec4));
        static_assert(sizeof(ScreenConstants) == 4 * sizeof(Vec4));

}  // namespace bfrost::raylib
