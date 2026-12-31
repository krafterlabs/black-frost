#include "textFile.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <fstream>
#include <string_view>
#include <system_error>

namespace bfrost::editor
{

    bool IsTextFile(const std::filesystem::path& file)
    {
        std::string extension = file.extension().string();
        for (char& letter : extension)
        {
            letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
        }

        constexpr std::array<std::string_view, 4> texts{".txt", ".ini", ".md", ".json"};
        return std::ranges::find(texts, extension) != texts.end();
    }

    TextFile ReadTextFile(const std::filesystem::path& file)
    {
        std::error_code unreadable;
        std::ifstream in;
        if (std::filesystem::is_regular_file(file, unreadable))
        {
            in.open(file, std::ios::binary);
        }

        if (!in.is_open())
        {
            return {.Problem = "This file cannot be read."};
        }

        std::string bytes(TEXT_LIMIT + 1, '\0');
        in.read(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        bytes.resize(static_cast<usize>(in.gcount()));
        TextFile text{.IsCut = bytes.size() > TEXT_LIMIT};
        bytes.resize(std::min(bytes.size(), TEXT_LIMIT));
        if (bytes.find('\0') != std::string::npos)
        {
            return {.Problem = "This is not a text file."};
        }

        std::string line;
        for (const char letter : bytes)
        {
            if (letter == '\n')
            {
                text.Lines.push_back(std::move(line));
                line.clear();
            }
            else if (letter == '\t')
            {
                line += "    ";
            }
            else if (letter != '\r')
            {
                const auto code = static_cast<unsigned char>(letter);
                line += code < 0x20U || code == 0x7FU ? ' ' : letter;
            }
        }

        if (!line.empty())
        {
            text.Lines.push_back(std::move(line));
        }

        return text;
    }

}  // namespace bfrost::editor
