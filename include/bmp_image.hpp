#ifndef BMP_IMAGE_HPP
#define BMP_IMAGE_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace bmp {

// Цвет пикселя в памяти хранится в привычном порядке RGB.
// В BMP при чтении/записи порядок байтов будет преобразован в BGR.
struct Pixel {
    std::uint8_t red = 0;
    std::uint8_t green = 0;
    std::uint8_t blue = 0;
};

class BmpImage {
public:
    BmpImage() = default;
    BmpImage(std::uint32_t width, std::uint32_t height,
             Pixel fill_color = Pixel{});

    // Загружает несжатое 24-битное BMP. Пиксели после загрузки
    // всегда располагаются в памяти сверху вниз (top-down).
    // При ошибке возвращает false и записывает описание в error_message.
    bool load(const std::string& filename,
              std::string* error_message = nullptr);

    // Сохраняет изображение как стандартный несжатый 24-битный BMP.
    // Для совместимости файл записывается в формате bottom-up.
    bool save(const std::string& filename,
              std::string* error_message = nullptr) const;

    std::uint32_t width() const noexcept { return width_; }
    std::uint32_t height() const noexcept { return height_; }
    std::uint16_t bit_depth() const noexcept { return 24; }

    std::vector<Pixel>& pixels() noexcept { return pixels_; }
    const std::vector<Pixel>& pixels() const noexcept { return pixels_; }

    // Доступ к пикселю по координатам: (0, 0) — левый верхний угол.
    Pixel& at(std::uint32_t x, std::uint32_t y);
    const Pixel& at(std::uint32_t x, std::uint32_t y) const;

private:
    std::uint32_t width_ = 0;
    std::uint32_t height_ = 0;
    std::vector<Pixel> pixels_;
};

} // namespace bmp

#endif // BMP_IMAGE_HPP
