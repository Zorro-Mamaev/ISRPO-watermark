#include "bmp_image.hpp"
#include "watermark.hpp"

#include <cmath>
#include <exception>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc != 4 && argc != 5) {
        std::cerr << "Usage: " << argv[0]
                  << " <original.bmp> <watermark.bmp> <output.bmp> [alpha]\n";
        return 1;
    }

    double alpha = 0.35;

    if (argc == 5) {
        try {
            std::string value = argv[4];
            std::size_t pos = 0;
            alpha = std::stod(value, &pos);

            if (pos != value.size() || !std::isfinite(alpha) ||
                alpha < 0.0 || alpha > 1.0) {
                std::cerr << "Alpha must be a number between 0 and 1\n";
                return 1;
            }
        } catch (const std::exception&) {
            std::cerr << "Alpha must be a number between 0 and 1\n";
            return 1;
        }
    }

    try {
        bmp::BmpImage original;
        bmp::BmpImage watermark;
        std::string error;

        if (!original.load(argv[1], &error)) {
            std::cerr << "Cannot load original image: " << error << '\n';
            return 1;
        }

        if (!watermark.load(argv[2], &error)) {
            std::cerr << "Cannot load watermark: " << error << '\n';
            return 1;
        }

        bmp::BmpImage result = bmp::ApplyWatermark(original, watermark, alpha);

        if (!result.save(argv[3], &error)) {
            std::cerr << "Cannot save result: " << error << '\n';
            return 1;
        }

        std::cout << "Result saved to: " << argv[3] << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
