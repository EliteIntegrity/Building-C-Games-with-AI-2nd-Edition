// How the platform takes the program's folder out of what it says, as
// ProgramFolder.h says.
#include "ProgramFolder.h"
#include <cctype>    // std::tolower, to compare names ignoring case
#include <cstddef>   // std::size_t, for places in the text
#include <SDL3/SDL.h>
#include "Browser.h"

namespace platform
{

namespace
{

// Whether two characters are the same, ignoring case, and with either
// separator the same as the other
bool sameIn(char a, char b)
{
    const auto plain = [](char c)
    {
        return c == '\\' ? '/'
                         : static_cast<char>(
                               std::tolower(static_cast<unsigned char>(c)));
    };
    return plain(a) == plain(b);
}

// Whether this text, at this place, starts with this name, as sameIn()
// compares them
bool namedAt(const std::string& text, std::size_t at, const std::string& name)
{
    if (name.empty() || text.size() - at < name.size())
    {
        return false;
    }
    for (std::size_t i = 0; i < name.size(); ++i)
    {
        if (!sameIn(text[at + i], name[i]))
        {
            return false;
        }
    }
    return true;
}

}

std::string withoutFolder(const std::string& text, std::string folder)
{
    if (folder.empty())
    {
        return text;
    }
    if (folder.back() != '\\' && folder.back() != '/')
    {
        folder += '/';
    }
    std::string left;
    for (std::size_t at = 0; at < text.size();)
    {
        if (namedAt(text, at, folder))
        {
            at += folder.size();
        }
        else
        {
            left += text[at++];
        }
    }
    return left;
}

std::string programFolder()
{
    if (inBrowser())
    {
        return "";
    }
    const char* folder = SDL_GetBasePath();
    return folder == nullptr ? "" : folder;
}

}
