#pragma once

namespace greenhouse {

    class Consumables {
    public:
        Consumables(double initialWater,
            double tankCapacity,
            double initialFertilizer);

        void ConsumeWater(double amount);
        void ConsumeFertilizer(double amount);
        void AddExpense(double amount);
        void Replenish(double water, double fertilizer);
        void RestoreState(double waterLevel, double fertilizerLevel, double totalExpenses);

        [[nodiscard]] double GetWaterLevel() const noexcept { return m_waterLevel; }
        [[nodiscard]] double GetTankCapacity() const noexcept { return m_tankCapacity; }
        [[nodiscard]] double GetFertilizerLevel() const noexcept { return m_fertilizerLevel; }
        [[nodiscard]] double GetTotalExpenses() const noexcept { return m_totalExpenses; }

    private:
        double m_waterLevel;
        const double m_tankCapacity;
        double m_fertilizerLevel;
        double m_totalExpenses;
    };

} // namespace greenhouse
