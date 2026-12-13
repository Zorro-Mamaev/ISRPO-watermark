#include "bmp_image.hpp"

#include <cstdio>
#include <iostream>
#include <string>

int main() {
    const std::string test_file = "bmp_image_round_trip_test.bmp";
    bmp::BmpImage original(3, 2);

    // Ширина 3 даёт 9 байт пикселей в строке и 3 padding-байта.
    original.at(0, 0) = {255, 0, 0};     // красный, верхний левый
    original.at(1, 0) = {0, 255, 0};     // зелёный
    original.at(2, 0) = {0, 0, 255};     // синий
    original.at(0, 1) = {255, 255, 255};
    original.at(1, 1) = {0, 0, 0};
    original.at(2, 1) = {12, 34, 56};

    std::string error;
    if (!original.save(test_file, &error)) {
        std::cerr << "Save test failed: " << error << '\n';
        return 1;
    }

    bmp::BmpImage loaded;
    if (!loaded.load(test_file, &error)) {
        std::cerr << "Load test failed: " << error << '\n';
        std::remove(test_file.c_str());
        return 1;
    }

    bool passed = loaded.width() == 3 && loaded.height() == 2 &&
                  loaded.bit_depth() == 24;

    for (std::uint32_t y = 0; y < 2; ++y) {
        for (std::uint32_t x = 0; x < 3; ++x) {
            const bmp::Pixel& expected = original.at(x, y);
            const bmp::Pixel& actual = loaded.at(x, y);
            passed = passed &&
                     expected.red == actual.red &&
                     expected.green == actual.green &&
                     expected.blue == actual.blue;
        }
    }

    std::remove(test_file.c_str());

    if (!passed) {
        std::cerr << "BMP round-trip test failed\n";
        return 1;
    }

    std::cout << "BMP round-trip test passed\n";
    return 0;
}
