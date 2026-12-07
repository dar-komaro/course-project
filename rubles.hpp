#pragma once
#include <compare>
#include <iomanip>
#include <iostream>

namespace greenhouse {

    class Rubles {
    private:
        long long m_kopecks{ 0 };

    public:
        Rubles() = default;

        explicit Rubles(long long rubles, int kopecks = 0)
            : m_kopecks{ rubles * 100 + kopecks }
        {
        }

        // Составные операторы — методы класса (меняют сам объект)
        Rubles& operator+=(Rubles other) {
            m_kopecks += other.m_kopecks;
            return *this;
        }

        Rubles& operator*=(int count) {
            m_kopecks *= count;
            return *this;
        }

        // Бинарные операторы — свободные функции
        friend Rubles operator+(Rubles left, Rubles right) {
            left += right;
            return left;
        }

        friend Rubles operator*(Rubles price, int count) {
            price *= count;
            return price;
        }

        friend Rubles operator*(int count, Rubles price) {
            return price * count;
        }

        auto operator<=>(const Rubles&) const = default;

        // Дружественный оператор вывода в поток (имеет доступ к m_kopecks)
        friend std::ostream& operator<<(std::ostream& out, Rubles money) {
            long long rub = money.m_kopecks / 100;
            long long kop = std::abs(money.m_kopecks % 100);
            return out << rub << ","
                << std::setw(2) << std::setfill('0') << kop
                << std::setfill(' ') << " руб.";
        }
    };

} // namespace greenhouse
