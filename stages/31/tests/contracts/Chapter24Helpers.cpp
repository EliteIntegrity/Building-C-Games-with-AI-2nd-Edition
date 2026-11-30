// The helpers for Chapter 24's tests, as Chapter24Helpers.h gives them. A
// WebP is RIFF's twelve bytes, then a chunk of VP8X, VP8L or VP8, each with
// its size in its own way; a JPEG is segments, one of them a frame's, SOF,
// which gives its height and width
#include "Chapter24Helpers.h"
#include <algorithm>     // std::min, for a file's first bytes
#include <cstdint>      // std::uint32_t, for numbers in a file's bytes
#include <cstdlib>       // std::system, to run the script
#include <filesystem>    // std::filesystem, for pages and copies
#include <fstream>       // std::ifstream and std::ofstream, for files
#include <iterator>      // std::istreambuf_iterator, to read what was said
#include <regex>         // std::regex, to read the script's line
#include "PictureFiles.h"

namespace fs = std::filesystem;

namespace
{

// The game's own size, at which the title's copy and the caves' are made
constexpr Size SCREEN_COPY = {1280, 720};

// The most of a file's first bytes the headers need
constexpr std::size_t FIRST_BYTES = 32;

// The number in these bytes, from the lowest, as RIFF writes them
std::uint32_t lowFirst(const unsigned char* bytes, int count)
{
    std::uint32_t number = 0;
    for (int at = count - 1; at >= 0; --at)
    {
        number = (number << 8) | bytes[at];
    }
    return number;
}

// The number in these two bytes, from the highest, as JPEG writes them
int highFirst(const std::vector<unsigned char>& bytes, std::size_t at)
{
    return (bytes[at] << 8) | bytes[at + 1];
}

// The whole of a file, or nothing if it can't be read
std::vector<unsigned char> bytesOf(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    return std::vector<unsigned char>(std::istreambuf_iterator<char>(file),
                                      std::istreambuf_iterator<char>());
}

// What a WebP's first chunk says, from the file's first bytes
CopyHeader webpHeader(const std::vector<unsigned char>& bytes)
{
    CopyHeader header;
    if (bytes.size() < 30)
    {
        return header;
    }
    const std::string chunk(bytes.begin() + 12, bytes.begin() + 16);
    const unsigned char* data = bytes.data() + 20;
    if (chunk == "VP8X")
    {
        header.alpha = (data[0] & 0x10) != 0;
        header.size = {static_cast<int>(lowFirst(data + 4, 3)) + 1,
                       static_cast<int>(lowFirst(data + 7, 3)) + 1};
    }
    else if (chunk == "VP8L" && data[0] == 0x2f)
    {
        const std::uint32_t bits = lowFirst(data + 1, 4);
        header.size = {static_cast<int>(bits & 0x3fff) + 1,
                       static_cast<int>((bits >> 14) & 0x3fff) + 1};
        header.alpha = ((bits >> 28) & 1) != 0;
    }
    else if (chunk == "VP8 " && data[3] == 0x9d && data[4] == 0x01 &&
             data[5] == 0x2a)
    {
        header.size = {static_cast<int>(lowFirst(data + 6, 2) & 0x3fff),
                       static_cast<int>(lowFirst(data + 8, 2) & 0x3fff)};
    }
    else
    {
        return header;
    }
    header.form = "webp";
    return header;
}

// What a JPEG's frame says, read segment by segment up to its frame
CopyHeader jpegHeader(const std::vector<unsigned char>& bytes)
{
    CopyHeader header;
    std::size_t at = 2;
    while (at + 9 < bytes.size() && bytes[at] == 0xff)
    {
        const unsigned char marker = bytes[at + 1];
        if (marker == 0xd9 || marker == 0xda)
        {
            break;
        }
        const bool frame = marker >= 0xc0 && marker <= 0xcf &&
                           marker != 0xc4 && marker != 0xc8 &&
                           marker != 0xcc;
        if (frame)
        {
            header.form = "jpg";
            header.size = {highFirst(bytes, at + 7), highFirst(bytes, at + 5)};
            return header;
        }
        at += 2 + static_cast<std::size_t>(highFirst(bytes, at + 2));
    }
    return header;
}

// This text in quotes, for a command line
std::string inQuotes(const std::string& text)
{
    return "\"" + text + "\"";
}

// The number the script's line gives in this place, or -1
long long fromLine(const Measured& measured, int place)
{
    static const std::regex LINE(
        "The title's download is ([0-9]+) bytes, "
        "(of at most|more than) ([0-9]+)");
    std::smatch found;
    if (!std::regex_search(measured.said, found, LINE))
    {
        return -1;
    }
    return std::stoll(found[place].str());
}

}

Size copySize(const screen::Picture& picture)
{
    const std::string_view name = picture.name;
    if (name == screen::TITLE_PICTURE || name.substr(0, 6) == "caves/")
    {
        return SCREEN_COPY;
    }
    return {picture.width / 2, picture.height / 2};
}

std::string copiesFolder()
{
    return WEB_PICTURES_DIR;
}

std::vector<std::string> copiesOf(std::string_view name)
{
    std::vector<std::string> found;
    for (const std::string_view ending : COPY_ENDINGS)
    {
        const std::string path =
            copiesFolder() + "/" + std::string(name) + std::string(ending);
        if (fs::is_regular_file(path))
        {
            found.push_back(path);
        }
    }
    return found;
}

CopyHeader readCopyHeader(const std::string& path)
{
    const PngHeader png = readPngHeader(path);
    if (png.png)
    {
        CopyHeader header;
        header.form = "png";
        header.size = {png.width, png.height};
        header.alpha = canBeTransparent(png);
        return header;
    }
    std::vector<unsigned char> bytes = bytesOf(path);
    if (bytes.size() >= 12 && std::string(bytes.begin(), bytes.begin() + 4) ==
                                  "RIFF" &&
        std::string(bytes.begin() + 8, bytes.begin() + 12) == "WEBP")
    {
        bytes.resize(std::min(bytes.size(), FIRST_BYTES));
        return webpHeader(bytes);
    }
    if (bytes.size() >= 2 && bytes[0] == 0xff && bytes[1] == 0xd8)
    {
        return jpegHeader(bytes);
    }
    return CopyHeader{};
}

std::string freshPage(const std::string& name)
{
    const fs::path page = fs::path(DOWNLOAD_WORK_DIR) / name;
    std::error_code ignored;
    fs::remove_all(page, ignored);
    fs::create_directories(page);
    return page.generic_string();
}

void writeUnshrinkable(const std::string& page, const std::string& file,
                       std::size_t bytes, unsigned seed)
{
    const fs::path path = fs::path(page) / file;
    fs::create_directories(path.parent_path());
    std::string text(bytes, '\0');
    std::uint32_t state = seed * 2654435761U + 1;
    for (char& byte : text)
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        byte = static_cast<char>(state >> 24);
    }
    std::ofstream(path, std::ios::binary) << text;
}

void writeZeros(const std::string& page, const std::string& file,
                std::size_t bytes)
{
    const fs::path path = fs::path(page) / file;
    fs::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary) << std::string(bytes, '\0');
}

Measured measure(const std::string& page, long long most)
{
    // What the script says goes in a file beside the page, not in it. The
    // line starts with a command of no quotes, so Windows' own command
    // prompt keeps every quote after it, as a POSIX shell does
    const std::string said = page + ".said.txt";
    std::string command = "cd . && " + inQuotes(CMAKE_PROGRAM) + " " +
                          inQuotes("-DPAGE=" + page);
    if (most >= 0)
    {
        command += " " + inQuotes("-DMOST=" + std::to_string(most));
    }
    command += " -P " + inQuotes(DOWNLOAD_CHECK) + " > " + inQuotes(said) +
               " 2>&1";
    Measured measured;
    measured.code = std::system(command.c_str());
    const std::vector<unsigned char> bytes = bytesOf(said);
    measured.said.assign(bytes.begin(), bytes.end());
    return measured;
}

long long reportedBytes(const Measured& measured)
{
    return fromLine(measured, 1);
}

long long reportedLimit(const Measured& measured)
{
    return fromLine(measured, 3);
}

bool passed(const Measured& measured)
{
    return measured.code == 0 &&
           measured.said.find("bytes, of at most ") != std::string::npos &&
           reportedBytes(measured) <= reportedLimit(measured);
}

bool over(const Measured& measured)
{
    return measured.code != 0 &&
           measured.said.find("bytes, more than ") != std::string::npos &&
           reportedBytes(measured) > reportedLimit(measured);
}
