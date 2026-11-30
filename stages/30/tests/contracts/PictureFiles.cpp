// How the tests find a picture's file and read its PNG header, as
// PictureFiles.h says. A PNG is eight bytes of signature, then chunks, each
// its length in four bytes, from the highest, its four-letter type, its
// data and four bytes of checksum. The first is IHDR, whose data starts
// with the width and the height, each in four bytes, then the bit depth
// and the color type, a byte each
#include "PictureFiles.h"
#include <array>         // std::array, for bytes read
#include <cstdint>       // std::uint32_t, for a chunk's numbers
#include <cstddef>       // std::size_t, for how many bytes to read
#include <fstream>       // std::ifstream, for the file
#include <string>        // std::string, for paths and chunks' types
#include <string_view>   // std::string_view, for pictures' names
#include "screen/Pictures.h"

namespace
{

// The eight bytes every PNG starts with
constexpr std::array<unsigned char, 8> SIGNATURE = {137, 80, 78, 71,
                                                    13,  10, 26, 10};

// The number in these four bytes, from the highest, as PNG writes them
std::uint32_t numberIn(const unsigned char* bytes)
{
    return (std::uint32_t{bytes[0]} << 24) | (std::uint32_t{bytes[1]} << 16) |
           (std::uint32_t{bytes[2]} << 8) | std::uint32_t{bytes[3]};
}

// Reads this many bytes from the file, or says it couldn't
bool readBytes(std::ifstream& file, unsigned char* bytes, std::size_t count)
{
    file.read(reinterpret_cast<char*>(bytes),
              static_cast<std::streamsize>(count));
    return static_cast<std::size_t>(file.gcount()) == count;
}

}

std::string picturePath(std::string_view name)
{
    return std::string(PICTURES_DIR) + "/" + std::string(name) + ".png";
}

PngHeader readPngHeader(const std::string& path)
{
    PngHeader header;
    std::ifstream file(path, std::ios::binary);
    std::array<unsigned char, 8> start = {};
    if (!file || !readBytes(file, start.data(), start.size()) ||
        start != SIGNATURE)
    {
        return header;
    }

    // Each chunk's length and type, up to the pixels, in IDAT, or the end
    bool first = true;
    std::array<unsigned char, 8> chunk = {};
    while (readBytes(file, chunk.data(), chunk.size()))
    {
        const std::uint32_t length = numberIn(chunk.data());
        const std::string type(chunk.begin() + 4, chunk.end());
        if (first)
        {
            std::array<unsigned char, 13> ihdr = {};
            if (type != "IHDR" || length != ihdr.size() ||
                !readBytes(file, ihdr.data(), ihdr.size()))
            {
                return header;
            }
            header.png = true;
            header.width = static_cast<int>(numberIn(ihdr.data()));
            header.height = static_cast<int>(numberIn(ihdr.data() + 4));
            header.colorType = ihdr[9];
            file.seekg(4, std::ios::cur);
            first = false;
            continue;
        }
        if (type == "IDAT" || type == "IEND")
        {
            break;
        }
        if (type == "tRNS")
        {
            header.transparency = true;
        }
        file.seekg(static_cast<std::streamoff>(length) + 4, std::ios::cur);
    }
    return header;
}

bool canBeTransparent(const PngHeader& header)
{
    return header.colorType == 4 || header.colorType == 6 ||
           header.transparency;
}

void giveEveryPicture(screen::draw::RecordingCanvas& canvas)
{
    for (const screen::Picture& picture : screen::PICTURES)
    {
        canvas.addPicture(std::string(picture.name), picture.width,
                          picture.height);
    }
}
