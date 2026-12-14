#include "watermark.hpp"
#include <stdexcept>
#include <cstdint>

namespace bmp {
namespace {

bool IsEmpty(const BmpImage& image) {
    return image.width() == 0 || image.height() == 0;
}

// Формула original + alpha * (watermark - original) эквивалентна
// (1 - alpha) * original + alpha * watermark, но требует меньше
// операций с плавающей точкой. Дробная часть результата отбрасывается.
std::uint8_t MixChannel(std::uint8_t original,
                           std::uint8_t watermark,
                           double alpha) {

    return static_cast<std::uint8_t>(
        original + alpha * (watermark - original)
    );
}

std::uint32_t min(std::uint32_t a, std::uint32_t b) {
    return (a < b ? a : b);
}

Pixel MixColors(const Pixel& original, const Pixel& watermark, double alpha) {
    return {
        MixChannel(original.red, watermark.red, alpha),
        MixChannel(original.green, watermark.green, alpha),
        MixChannel(original.blue, watermark.blue, alpha),
    };
}

} // namespace

BmpImage ApplyWatermark(const BmpImage& original,
                        const BmpImage& watermark,
                        double alpha) {
    if (!(alpha >= 0.0 && alpha <= 1.0)) {
        throw std::invalid_argument("Alpha must be in [0, 1] range");
    }

    if (IsEmpty(original) || IsEmpty(watermark)) {
        throw std::invalid_argument("Invalid or empty BMP image");
    }

    const std::uint32_t W = original.width();
    const std::uint32_t H = original.height();
    const std::uint32_t w = watermark.width();
    const std::uint32_t h = watermark.height();

    BmpImage result = original;

    std::uint32_t top, bottom, left, right;
    std::uint32_t watermark_top = 0, watermark_left = 0;

    const std::uint32_t overlap_width = min(W, w);
    const std::uint32_t overlap_height = min(H, h);

    // Если хотя бы один размер водяного знака составляет не менее 50%
    // соответствующего размера оригинала, размещаем его по центру,
    // иначе - в правом нижнем углу.
    if (w >= W - W / 2 || h >= H - H / 2) {
        top = (H - overlap_height) / 2;
        left = (W - overlap_width) / 2;

        bottom = top + overlap_height;
        right = left + overlap_width;

        watermark_top = (h - overlap_height) / 2;
        watermark_left = (w - overlap_width) / 2;
    } else {
        top = H - h;
        bottom = H;
        left = W - w;
        right = W;
    }

    // Смешиваем цвета в области пересечения изображений.
    // За её пределами сохраняются исходные цвета пикселей.
    for (std::uint32_t y = top; y < bottom; ++y) {
        for (std::uint32_t x = left; x < right; ++x) {
            result.at(x, y) = MixColors(
                original.at(x, y),
                watermark.at(
                    watermark_left + (x - left),
                    watermark_top + (y - top)
                ),
                alpha
            );
        }
    }

    return result;
}

} // namespace bmp