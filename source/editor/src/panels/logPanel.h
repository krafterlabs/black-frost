#pragma once

#include <base/types.h>

#include <string>
#include <vector>

namespace bfrost::editor
{

    class LogPanel
    {
    public:
        void Show();

    private:
        std::vector<std::string> Lines;
        u64 Read = 0;
    };

}  // namespace bfrost::editor
