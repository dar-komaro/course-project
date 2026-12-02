#pragma once
#include <concepts>
#include <stdexcept>

namespace greenhouse {

    // разрешаем только целые (int, long) и дробные (float, double) числа
    template <typename T>
    concept Numeric = std::integral<T> || std::floating_point<T>;

    // Свободная шаблонная функция с ограничением концептом Numeric
    template <Numeric T>
    [[nodiscard]] double CalculatePercent(T part, T whole) {
        if (whole == 0) {
            throw std::invalid_argument("Общее значение (whole) не может быть равно нулю");
        }
        return 100.0 * static_cast<double>(part) / static_cast<double>(whole);
    }

} // namespace greenhouse
