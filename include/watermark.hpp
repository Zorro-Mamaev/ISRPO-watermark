#ifndef WATERMARK_HPP
#define WATERMARK_HPP

#include "bmp_image.hpp"

namespace bmp {
    // Накладывает водяной знак watermark на изображение original.
    // Позиция определяется автоматически по размерам изображений.
    // alpha - коэффициент непрозрачности водяного знака.
    // Допустимый диапазон - [0, 1], рекомендуемый - [0.3, 0.5].
    // При некорректных аргументах выбрасывает std::invalid_argument.
    // Возвращает новое изображение, не изменяя исходные.
    BmpImage ApplyWatermark(
        const BmpImage& original,
        const BmpImage& watermark,
        double alpha = 0.35
    );
} // namespace bmp

#endif // WATERMARK_HPP
