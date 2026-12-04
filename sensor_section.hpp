#pragma once
#include "sensor.hpp"
#include <concepts>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace greenhouse {

    // T может быть самим BaseSensor или любым его наследником
    template <typename T>
        requires std::derived_from<T, BaseSensor>
    class SensorSection {
    private:
        std::string m_title{};
        std::vector<std::unique_ptr<T>> m_items{};

    public:
        explicit SensorSection(std::string_view title)
            : m_title{ title }
        {
        }

        // Обычный метод 1: добавить датчик в секцию
        void Add(std::unique_ptr<T> sensor) {
            if (!sensor) {
                throw std::invalid_argument("Нельзя добавить пустой указатель на датчик");
            }
            m_items.push_back(std::move(sensor));
        }

        // Обычный метод 2: количество датчиков в секции
        [[nodiscard]] std::size_t Size() const noexcept {
            return m_items.size();
        }

        // Обычный метод 3: доступ по индексу с проверкой границ (возвращает точную ссылку T&)
        T& operator[](std::size_t index) {
            return *m_items.at(index);
        }

        const T& operator[](std::size_t index) const {
            return *m_items.at(index);
        }

        // Обычный метод 4: провести замер на всех датчиках секции
        void InspectAll() {
            std::cout << "[Секция \"" << m_title << "\"] Проверка датчиков (" << m_items.size() << " шт.):\n";
            for (const auto& item : m_items) {
                item->TakeMeasurement();
            }
        }

        // Изъять все датчики из секции (нужно для переноса в другую секцию)
        std::vector<std::unique_ptr<T>> ReleaseAll() {
            return std::exchange(m_items, {});
        }

        // Шаблонный метод со своим параметром U (перенос датчиков из совместимой секции)
        template <typename U>
            requires std::derived_from<U, T>
        void TakeAll(SensorSection<U>& other) {
            for (auto& item : other.ReleaseAll()) {
                m_items.push_back(std::move(item));
            }
        }
    };

} // namespace greenhouse
