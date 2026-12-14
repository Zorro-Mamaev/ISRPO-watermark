#include "watermark.hpp"

#include <cstdint>
#include <filesystem>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

namespace {

bool EqualImages(const bmp::BmpImage& a, const bmp::BmpImage& b) {
    if (a.width() != b.width() || a.height() != b.height()) {
        return false;
    }

    for (std::uint32_t y = 0; y < a.height(); ++y) {
        for (std::uint32_t x = 0; x < a.width(); ++x) {
            const bmp::Pixel& p = a.at(x, y);
            const bmp::Pixel& q = b.at(x, y);

            if (p.red != q.red ||
                p.green != q.green ||
                p.blue != q.blue) {
                return false;
            }
        }
    }

    return true;
}

void CheckImages(const bmp::BmpImage& actual,
                 const bmp::BmpImage& expected,
                 const std::string& test_name) {
    if (!EqualImages(actual, expected)) {
        throw std::runtime_error(test_name + " failed");
    }

    std::cout << "[OK] " << test_name << '\n';
}

void SaveImage(const bmp::BmpImage& image,
               const std::filesystem::path& filename) {
    std::string error;

    if (!image.save(filename.string(), &error)) {
        throw std::runtime_error(
            "Cannot save " + filename.string() + ": " + error
        );
    }
}

void SaveTestCase(const std::filesystem::path& directory,
                  const std::string& name,
                  const bmp::BmpImage& original,
                  const bmp::BmpImage& watermark,
                  const bmp::BmpImage& expected,
                  const bmp::BmpImage& result) {
    SaveImage(original, directory / (name + "_original.bmp"));
    SaveImage(watermark, directory / (name + "_watermark.bmp"));
    SaveImage(expected, directory / (name + "_expected.bmp"));
    SaveImage(result, directory / (name + "_result.bmp"));
}

bool ThrowsInvalidArgument(const bmp::BmpImage& original,
                           const bmp::BmpImage& watermark,
                           double alpha) {
    try {
        bmp::ApplyWatermark(original, watermark, alpha);
    } catch (const std::invalid_argument&) {
        return true;
    }

    return false;
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        if (argc > 2 || (argc == 2 && std::string(argv[1]) != "--save")) {
            std::cerr << "Usage: watermark_test [--save]\n";
            return 1;
        }

        const bool save_images = (argc == 2);
        const std::filesystem::path output_dir = "watermark_test_output";

        if (save_images) {
            std::filesystem::create_directories(output_dir);
        }

        // 1. Проверяем смешивание цветов и alpha по умолчанию.
        {
            const bmp::BmpImage original(3, 2, {10, 101, 200});
            const bmp::BmpImage watermark(3, 2, {101, 50, 3});
            const bmp::BmpImage expected(3, 2, {41, 83, 131});

            const bmp::BmpImage result =
                bmp::ApplyWatermark(original, watermark);

            if (save_images) {
                SaveTestCase(output_dir, "color_blending",
                             original, watermark, expected, result);
            }

            CheckImages(result, expected, "Default alpha color blending");
        }

        // 2. Маленький знак размещается в правом нижнем углу.
        {
            const bmp::BmpImage original(6, 6, {20, 40, 180});
            bmp::BmpImage watermark(2, 2);

            watermark.at(0, 0) = {240, 30, 30};
            watermark.at(1, 0) = {250, 220, 20};
            watermark.at(0, 1) = {0, 255, 250};
            watermark.at(1, 1) = {255, 0, 255};

            bmp::BmpImage expected = original;
            expected.at(4, 4) = {130, 35, 105};
            expected.at(5, 4) = {135, 130, 100};
            expected.at(4, 5) = {10, 147, 215};
            expected.at(5, 5) = {137, 20, 217};

            const bmp::BmpImage result =
                bmp::ApplyWatermark(original, watermark, 0.5);

            if (save_images) {
                SaveTestCase(output_dir, "bottom_right",
                             original, watermark, expected, result);
            }

            CheckImages(result, expected, "Bottom-right placement");
        }

        // 3. Контрастный водяной знак размещается по центру.
        {
            const bmp::BmpImage original(120, 80, {20, 40, 180});
            bmp::BmpImage watermark(70, 50);
            bmp::BmpImage expected = original;

            for (std::uint32_t y = 0; y < 50; ++y) {
                for (std::uint32_t x = 0; x < 70; ++x) {
                    const bool first_color = ((x / 8) + (y / 8)) % 2 == 0;

                    watermark.at(x, y) = first_color
                        ? bmp::Pixel{240, 30, 30}
                        : bmp::Pixel{250, 220, 20};

                    expected.at(x + 25, y + 15) = first_color
                        ? bmp::Pixel{130, 35, 105}
                        : bmp::Pixel{135, 130, 100};
                }
            }

            const bmp::BmpImage result =
                bmp::ApplyWatermark(original, watermark, 0.5);

            if (save_images) {
                SaveTestCase(output_dir, "center",
                             original, watermark, expected, result);
            }

            CheckImages(result, expected, "Center placement");
        }

        // 4. Большой водяной знак обрезается по границам оригинала.
        {
            const bmp::BmpImage original(4, 4, {10, 20, 30});
            bmp::BmpImage watermark(6, 6);
            bmp::BmpImage expected = original;

            for (std::uint32_t y = 0; y < 6; ++y) {
                for (std::uint32_t x = 0; x < 6; ++x) {
                    watermark.at(x, y) = {
                        static_cast<std::uint8_t>(20 * x + 3 * y),
                        static_cast<std::uint8_t>(15 * y + 4 * x),
                        static_cast<std::uint8_t>(10 * x + 5 * y)
                    };
                }
            }

            // В оригинал попадает центральная область watermark:
            // координаты от (1, 1) до (4, 4).
            for (std::uint32_t y = 0; y < 4; ++y) {
                for (std::uint32_t x = 0; x < 4; ++x) {
                    const bmp::Pixel& mark = watermark.at(x + 1, y + 1);
                    const bmp::Pixel& base = original.at(x, y);

                    expected.at(x, y) = {
                        static_cast<std::uint8_t>(
                            (static_cast<unsigned int>(base.red) + mark.red) / 2),
                        static_cast<std::uint8_t>(
                            (static_cast<unsigned int>(base.green) + mark.green) / 2),
                        static_cast<std::uint8_t>(
                            (static_cast<unsigned int>(base.blue) + mark.blue) / 2)
                    };
                }
            }

            const bmp::BmpImage result =
                bmp::ApplyWatermark(original, watermark, 0.5);

            if (save_images) {
                SaveTestCase(output_dir, "cropping",
                             original, watermark, expected, result);
            }

            CheckImages(result, expected, "Cropping oversized watermark");
        }

        // 5. Проверяем обработку некорректных аргументов.
        {
            const bmp::BmpImage image(2, 2, {100, 100, 100});
            const bmp::BmpImage empty_image;

            if (!ThrowsInvalidArgument(image, image, -0.1)) {
                throw std::runtime_error("Alpha below zero test failed");
            }
            std::cout << "[OK] Alpha below zero\n";

            if (!ThrowsInvalidArgument(image, image, 1.1)) {
                throw std::runtime_error("Alpha above one test failed");
            }
            std::cout << "[OK] Alpha above one\n";

            if (!ThrowsInvalidArgument(
                    image, image,
                    std::numeric_limits<double>::quiet_NaN())) {
                throw std::runtime_error("NaN alpha test failed");
            }
            std::cout << "[OK] NaN alpha\n";

            if (!ThrowsInvalidArgument(image, empty_image, 0.35)) {
                throw std::runtime_error("Empty watermark test failed");
            }
            std::cout << "[OK] Empty watermark\n";
        }

        std::cout << "\nAll watermark tests passed\n";

        if (save_images) {
            std::cout << "BMP files saved to: "
                      << output_dir.string() << '\n';
        }
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }

    return 0;
}
