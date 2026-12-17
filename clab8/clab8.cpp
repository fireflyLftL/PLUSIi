#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <type_traits>
#include <variant>

#pragma pack(push, 1)
struct BmpFirst30Bytes {
    std::uint8_t signature[2], fileSize[4], reserved1[2], reserved2[2], pixelOffset[4];
    std::uint8_t dibSize[4];
    // In a CORE header bytes 18–25 instead hold 16-bit width, height,
    // planes and depth. Decode them separately below.
    std::uint8_t width[4], height[4], planes[2], bitsPerPixel[2];
};
#pragma pack(pop)

#pragma pack(push, 1)
struct PngFirst30Bytes {
    std::uint8_t signature[8], ihdrLength[4];
    char ihdrType[4];
    std::uint8_t width[4], height[4];
    std::uint8_t bitDepth, colorType, compression, filter, interlace;
    std::uint8_t firstCrcByte;
};
#pragma pack(pop)

#pragma pack(push, 1)
struct GifFirst30Bytes {
    char signature[3], version[3];
    std::uint8_t width[2], height[2];
    std::uint8_t packedFields, backgroundColorIndex, pixelAspectRatio;
    // May start with a global color table, or with the first block.
    std::uint8_t followingBytes[17];
};
#pragma pack(pop)

static_assert(sizeof(BmpFirst30Bytes) == 30, "BMP header prefix must be 30 bytes");
static_assert(sizeof(PngFirst30Bytes) == 30, "PNG header prefix must be 30 bytes");
static_assert(sizeof(GifFirst30Bytes) == 30, "GIF header prefix must be 30 bytes");

using Header = std::variant<BmpFirst30Bytes, PngFirst30Bytes, GifFirst30Bytes>;
using Bytes = std::array<std::uint8_t, 30>;

template<class T>
T unpack(const Bytes& bytes) {
    static_assert(std::is_trivially_copyable_v<T> && sizeof(T) == 30);
    T out{};
    std::memcpy(&out, bytes.data(), sizeof(out));
    return out;
}

std::uint32_t le(const std::uint8_t* p, unsigned count) {
    std::uint32_t v = 0;
    for (unsigned i = 0; i < count; ++i)
        v |= std::uint32_t(p[i]) << (8 * i);
    return v;
}

std::uint32_t be32(const std::uint8_t* p) {
    return (std::uint32_t(p[0]) << 24) | (std::uint32_t(p[1]) << 16)
         | (std::uint32_t(p[2]) << 8) | std::uint32_t(p[3]);
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <image>\n";
        return 1;
    }

    std::ifstream file(argv[1], std::ios::binary);
    if (!file) {
        std::cerr << "Cannot open file: " << argv[1] << '\n';
        return 1;
    }

    Bytes bytes{};
    if (!file.read(reinterpret_cast<char*>(bytes.data()), bytes.size())) {
        std::cerr << "Cannot read the first 30 bytes\n";
        return 1;
    }

    Header header;
    constexpr std::uint8_t pngSignature[] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    if (std::memcmp(bytes.data(), pngSignature, sizeof pngSignature) == 0) {
        auto png = unpack<PngFirst30Bytes>(bytes);
        if (be32(png.ihdrLength) != 13 || std::memcmp(png.ihdrType, "IHDR", 4) != 0) {
            std::cerr << "Invalid PNG IHDR header\n";
            return 1;
        }
        header = png;
    } else if (bytes[0] == 'B' && bytes[1] == 'M') {
        auto bmp = unpack<BmpFirst30Bytes>(bytes);
        auto dib = le(bmp.dibSize, 4);
        if (dib != 12 && dib < 40) {
            std::cerr << "Unsupported BMP DIB header\n";
            return 1;
        }
        header = bmp;
    } else if (std::memcmp(bytes.data(), "GIF87a", 6) == 0 ||
               std::memcmp(bytes.data(), "GIF89a", 6) == 0) {
        header = unpack<GifFirst30Bytes>(bytes);
    } else {
        std::cerr << "Unknown image format\n";
        return 1;
    }

    const auto activeIndex = header.index();  // GDB breakpoint: next line
    (void)activeIndex;
    const bool valid = std::visit([](const auto& h) {
        using T = std::decay_t<decltype(h)>;
        std::uint32_t width, height;
        if constexpr (std::is_same_v<T, PngFirst30Bytes>) {
            width = be32(h.width);
            height = be32(h.height);
            if (width > 0x7FFF'FFFFu || height > 0x7FFF'FFFFu) return false;
        } else if constexpr (std::is_same_v<T, BmpFirst30Bytes>) {
            if (le(h.dibSize, 4) == 12) {
                width = le(h.width, 2);
                height = le(h.width + 2, 2);
            } else {
                width = le(h.width, 4);
                const auto rawHeight = le(h.height, 4);
                if (width > 0x7FFF'FFFFu || rawHeight == 0x8000'0000u) return false;
                // Negative BMP height marks top-down storage.
                height = (rawHeight & 0x8000'0000u) ? 0u - rawHeight : rawHeight;
            }
        } else {
            width = le(h.width, 2);
            height = le(h.height, 2);
        }
        if (width == 0 || height == 0) return false;
        std::cout << "width = " << width << "\nheight = " << height << '\n';
        return true;
    }, header);

    if (!valid) {
        std::cerr << "Invalid image dimensions\n";
        return 1;
    }
}
