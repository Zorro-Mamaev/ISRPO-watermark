#include "bmp_image.hpp"

#include <array>
#include <fstream>
#include <limits>
#include <stdexcept>

namespace bmp {
namespace {

// Заголовки BMP упакованы без выравнивающих байтов: 14 + 40 = 54 байта.
#pragma pack(push, 1)
struct BitmapFileHeader {
    std::uint16_t signature;
    std::uint32_t file_size;
    std::uint16_t reserved1;
    std::uint16_t reserved2;
    std::uint32_t pixel_data_offset;
};

struct BitmapInfoHeader {
    std::uint32_t header_size;
    std::int32_t width;
    std::int32_t height;
    std::uint16_t planes;
    std::uint16_t bits_per_pixel;
    std::uint32_t compression;
    std::uint32_t image_size;
    std::int32_t x_pixels_per_meter;
    std::int32_t y_pixels_per_meter;
    std::uint32_t colors_used;
    std::uint32_t important_colors;
};
#pragma pack(pop)

static_assert(sizeof(BitmapFileHeader) == 14,
              "BITMAPFILEHEADER must be exactly 14 bytes");
static_assert(sizeof(BitmapInfoHeader) == 40,
              "BITMAPINFOHEADER must be exactly 40 bytes");

constexpr std::uint16_t kBmpSignature = 0x4D42; // "BM" в little-endian
constexpr std::uint16_t kBitsPerPixel = 24;
constexpr std::uint32_t kUncompressed = 0;      // BI_RGB

bool calculate_row_layout(std::uint32_t width,
                          std::uint32_t& row_bytes,
                          std::uint32_t& padding,
                          std::uint32_t& row_stride) {
    if (width == 0 || width >
        (std::numeric_limits<std::uint32_t>::max() / 3U)) {
        return false;
    }

    row_bytes = width * 3U;
    padding = (4U - (row_bytes % 4U)) % 4U;
    row_stride = row_bytes + padding;
    return true;
}

void set_error(std::string* destination, const std::string& message) {
    if (destination != nullptr) {
        *destination = message;
    }
}

} // namespace

BmpImage::BmpImage(std::uint32_t width, std::uint32_t height,
                   Pixel fill_color)
    : width_(width), height_(height) {
    if (width == 0 || height == 0 ||
        static_cast<std::uint64_t>(width) * height >
            static_cast<std::uint64_t>(
                std::numeric_limits<std::size_t>::max() / sizeof(Pixel))) {
        throw std::invalid_argument("Invalid BMP image dimensions");
    }

    pixels_.assign(static_cast<std::size_t>(width) * height, fill_color);
}

Pixel& BmpImage::at(std::uint32_t x, std::uint32_t y) {
    if (x >= width_ || y >= height_) {
        throw std::out_of_range("BMP pixel coordinates are out of range");
    }
    return pixels_[static_cast<std::size_t>(y) * width_ + x];
}

const Pixel& BmpImage::at(std::uint32_t x, std::uint32_t y) const {
    if (x >= width_ || y >= height_) {
        throw std::out_of_range("BMP pixel coordinates are out of range");
    }
    return pixels_[static_cast<std::size_t>(y) * width_ + x];
}

bool BmpImage::load(const std::string& filename,
                    std::string* error_message) {
    std::ifstream input(filename, std::ios::binary);
    if (!input.is_open()) {
        set_error(error_message, "Cannot open input file: " + filename);
        return false;
    }

    BitmapFileHeader file_header{};
    BitmapInfoHeader info_header{};

    input.read(reinterpret_cast<char*>(&file_header), sizeof(file_header));
    if (!input) {
        set_error(error_message, "Cannot read BMP file header");
        return false;
    }

    if (file_header.signature != kBmpSignature) {
        set_error(error_message, "Invalid BMP signature (expected BM)");
        return false;
    }

    input.read(reinterpret_cast<char*>(&info_header), sizeof(info_header));
    if (!input) {
        set_error(error_message, "Cannot read BMP information header");
        return false;
    }

    if (info_header.header_size < sizeof(BitmapInfoHeader)) {
        set_error(error_message, "Unsupported BMP information header");
        return false;
    }
    if (info_header.width <= 0 || info_header.height == 0 ||
        info_header.height == std::numeric_limits<std::int32_t>::min()) {
        set_error(error_message, "Invalid BMP image dimensions");
        return false;
    }
    if (info_header.planes != 1 ||
        info_header.bits_per_pixel != kBitsPerPixel ||
        info_header.compression != kUncompressed) {
        set_error(error_message,
                  "Only uncompressed 24-bit BMP images are supported");
        return false;
    }

    const std::uint32_t new_width =
        static_cast<std::uint32_t>(info_header.width);
    const bool file_is_top_down = info_header.height < 0;
    const std::uint32_t new_height = static_cast<std::uint32_t>(
        file_is_top_down ? -info_header.height : info_header.height);

    std::uint32_t row_bytes = 0;
    std::uint32_t padding = 0;
    std::uint32_t row_stride = 0;
    if (!calculate_row_layout(new_width, row_bytes, padding, row_stride)) {
        set_error(error_message, "BMP row size is too large");
        return false;
    }

    const std::uint64_t pixel_count =
        static_cast<std::uint64_t>(new_width) * new_height;
    if (pixel_count > pixels_.max_size()) {
        set_error(error_message, "BMP image is too large to load");
        return false;
    }

    // bfOffBits может быть больше 54, поэтому переходим по смещению из заголовка.
    input.seekg(static_cast<std::streamoff>(file_header.pixel_data_offset),
                std::ios::beg);
    if (!input) {
        set_error(error_message, "Invalid BMP pixel data offset");
        return false;
    }

    std::vector<Pixel> loaded_pixels(
        static_cast<std::size_t>(pixel_count));
    std::vector<std::uint8_t> row(row_stride);

    for (std::uint32_t file_row = 0; file_row < new_height; ++file_row) {
        input.read(reinterpret_cast<char*>(row.data()), row_stride);
        if (!input) {
            set_error(error_message, "Unexpected end of BMP pixel data");
            return false;
        }

        // Положительная высота BMP означает bottom-up; отрицательная — top-down.
        const std::uint32_t memory_row =
            file_is_top_down ? file_row : (new_height - 1U - file_row);

        for (std::uint32_t x = 0; x < new_width; ++x) {
            const std::size_t byte_index = static_cast<std::size_t>(x) * 3U;
            Pixel pixel;
            pixel.blue = row[byte_index];
            pixel.green = row[byte_index + 1U];
            pixel.red = row[byte_index + 2U];
            loaded_pixels[static_cast<std::size_t>(memory_row) * new_width + x]
                = pixel;
        }
        // Padding находится в конце row и намеренно не попадает в массив пикселей.
    }

    width_ = new_width;
    height_ = new_height;
    pixels_ = std::move(loaded_pixels);
    set_error(error_message, "");
    return true;
}

bool BmpImage::save(const std::string& filename,
                    std::string* error_message) const {
    if (width_ == 0 || height_ == 0 ||
        pixels_.size() != static_cast<std::size_t>(width_) * height_) {
        set_error(error_message, "Cannot save an empty or invalid BMP image");
        return false;
    }

    std::uint32_t row_bytes = 0;
    std::uint32_t padding = 0;
    std::uint32_t row_stride = 0;
    if (!calculate_row_layout(width_, row_bytes, padding, row_stride)) {
        set_error(error_message, "BMP row size is too large");
        return false;
    }

    const std::uint64_t image_size_64 =
        static_cast<std::uint64_t>(row_stride) * height_;
    const std::uint64_t file_size_64 =
        sizeof(BitmapFileHeader) + sizeof(BitmapInfoHeader) + image_size_64;

    if (image_size_64 > std::numeric_limits<std::uint32_t>::max() ||
        file_size_64 > std::numeric_limits<std::uint32_t>::max() ||
        height_ > static_cast<std::uint32_t>(
                      std::numeric_limits<std::int32_t>::max())) {
        set_error(error_message, "BMP image is too large to save");
        return false;
    }

    BitmapFileHeader file_header{};
    file_header.signature = kBmpSignature;
    file_header.file_size = static_cast<std::uint32_t>(file_size_64);
    file_header.pixel_data_offset =
        sizeof(BitmapFileHeader) + sizeof(BitmapInfoHeader);

    BitmapInfoHeader info_header{};
    info_header.header_size = sizeof(BitmapInfoHeader);
    info_header.width = static_cast<std::int32_t>(width_);
    info_header.height = static_cast<std::int32_t>(height_);
    info_header.planes = 1;
    info_header.bits_per_pixel = kBitsPerPixel;
    info_header.compression = kUncompressed;
    info_header.image_size = static_cast<std::uint32_t>(image_size_64);

    std::ofstream output(filename, std::ios::binary);
    if (!output.is_open()) {
        set_error(error_message, "Cannot open output file: " + filename);
        return false;
    }

    output.write(reinterpret_cast<const char*>(&file_header),
                 sizeof(file_header));
    output.write(reinterpret_cast<const char*>(&info_header),
                 sizeof(info_header));

    const std::array<std::uint8_t, 3> zero_padding{0, 0, 0};
    for (std::uint32_t file_row = 0; file_row < height_; ++file_row) {
        // Сохраняем bottom-up: первой записывается нижняя строка изображения.
        const std::uint32_t memory_row = height_ - 1U - file_row;

        for (std::uint32_t x = 0; x < width_; ++x) {
            const Pixel& pixel =
                pixels_[static_cast<std::size_t>(memory_row) * width_ + x];

            const char bgr[3] = {
                static_cast<char>(pixel.blue),
                static_cast<char>(pixel.green),
                static_cast<char>(pixel.red)
            };
            output.write(bgr, sizeof(bgr));
        }

        if (padding != 0) {
            output.write(reinterpret_cast<const char*>(zero_padding.data()),
                         padding);
        }
    }

    if (!output) {
        set_error(error_message, "An error occurred while writing BMP file");
        return false;
    }

    set_error(error_message, "");
    return true;
}

} // namespace bmp
