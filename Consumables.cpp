#include "Consumables.hpp"
#include "Exceptions.hpp"
#include <algorithm>

namespace greenhouse {

    Consumables::Consumables(double initialWater,
        double tankCapacity,
        double initialFertilizer)
        : m_waterLevel(initialWater),
        m_tankCapacity(tankCapacity),
        m_fertilizerLevel(initialFertilizer),
        m_totalExpenses(0.0) {
        if (tankCapacity <= 0.0) {
            throw GreenhouseException("Вместимость бака должна быть больше нуля.");
        }
        if (initialWater < 0.0 || initialWater > tankCapacity) {
            throw GreenhouseException("Начальный объём воды выходит за пределы вместимости бака.");
        }
        if (initialFertilizer < 0.0) {
            throw GreenhouseException("Начальный запас удобрений не может быть отрицательным.");
        }
    }

    void Consumables::ConsumeWater(double amount) {
        if (amount < 0.0) {
            throw GreenhouseException("Расход воды не может быть отрицательным.");
        }
        if (m_waterLevel <= 0.0 || m_waterLevel < amount) {
            throw EmptyTankException("Недостаточно воды в баке для выполнения операции.");
        }
        m_waterLevel -= amount;
    }

    void Consumables::ConsumeFertilizer(double amount) {
        if (amount < 0.0) {
            throw GreenhouseException("Расход удобрений не может быть отрицательным.");
        }
        if (m_fertilizerLevel <= 0.0 || m_fertilizerLevel < amount) {
            throw EmptyTankException("Недостаточно удобрений в дозаторе.");
        }
        m_fertilizerLevel -= amount;
    }

    void Consumables::AddExpense(double amount) {
        if (amount < 0.0) {
            throw GreenhouseException("Сумма затрат не может быть отрицательной.");
        }
        m_totalExpenses += amount;
    }

    void Consumables::Replenish(double water, double fertilizer) {
        if (water < 0.0 || fertilizer < 0.0) {
            throw GreenhouseException("Объёмы пополнения не могут быть отрицательными.");
        }
        m_waterLevel = std::min(m_tankCapacity, m_waterLevel + water);
        m_fertilizerLevel += fertilizer;
    }

    void Consumables::RestoreState(double waterLevel, double fertilizerLevel, double totalExpenses) {
        if (waterLevel < 0.0 || waterLevel > m_tankCapacity ||
            fertilizerLevel < 0.0 || totalExpenses < 0.0) {
            throw GreenhouseException("Повреждённые данные ресурсов в файле сохранения.");
        }
        m_waterLevel = waterLevel;
        m_fertilizerLevel = fertilizerLevel;
        m_totalExpenses = totalExpenses;
    }

} // namespace greenhouse
