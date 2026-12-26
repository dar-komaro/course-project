#pragma once

#include "Microclimate.hpp"
#include <string>

namespace greenhouse {

    enum class GrowthPhase {
        Seedling,     // Рассада
        ActiveGrowth, // Активный рост
        Flowering,    // Цветение
        Fruiting,     // Плодоношение
        Overripe,     // Перезревшее
        Withered      // Увядшее
    };

    [[nodiscard]] std::string GrowthPhaseToString(GrowthPhase phase);

    class Harvest {
    public:
        Harvest(std::string harvestDate,
            double weightKg,
            double totalCost,
            std::string grade = "Высший сорт");

        [[nodiscard]] static std::string DetermineGradeByHealth(int healthIndex);
        [[nodiscard]] double CalculateProfit(double marketPricePerKg) const noexcept;

        [[nodiscard]] const std::string& GetHarvestDate() const noexcept { return m_harvestDate; }
        [[nodiscard]] double GetWeightKg() const noexcept { return m_weightKg; }
        [[nodiscard]] double GetTotalCost() const noexcept { return m_totalCost; }
        [[nodiscard]] const std::string& GetGrade() const noexcept { return m_grade; }

    private:
        const std::string m_harvestDate;
        const double m_weightKg;
        double m_totalCost;
        std::string m_grade;
    };

    class Plant {
    public:
        static constexpr int kPollsPerDay = 2;

        Plant(std::string cropName, int growthDaysToHarvest);

        void UpdateHealth(const Microclimate& climate);
        void AdvanceGrowthPhase();
        void AddAccumulatedCost(double cost);
        void RestoreState(int healthIndex, GrowthPhase phase, int cyclesInPhase, double accumulatedCost);

        [[nodiscard]] bool IsReadyForHarvest() const noexcept { return m_phase == GrowthPhase::Fruiting; }
        [[nodiscard]] bool IsAlive() const noexcept { return m_healthIndex > 0 && m_phase != GrowthPhase::Withered; }
        [[nodiscard]] bool CanBeRemoved() const noexcept {
            return m_phase == GrowthPhase::Overripe || m_phase == GrowthPhase::Withered || m_healthIndex <= 0;
        }

        [[nodiscard]] int GetId() const noexcept { return m_id; }
        [[nodiscard]] const std::string& GetCropName() const noexcept { return m_cropName; }
        [[nodiscard]] int GetHealthIndex() const noexcept { return m_healthIndex; }
        [[nodiscard]] GrowthPhase GetPhase() const noexcept { return m_phase; }
        [[nodiscard]] double GetAccumulatedCost() const noexcept { return m_accumulatedCost; }
        [[nodiscard]] int GetGrowthDaysToHarvest() const noexcept { return m_growthDaysToHarvest; }
        [[nodiscard]] int GetCyclesPerPhase() const noexcept { return m_cyclesPerPhase; }
        [[nodiscard]] int GetCyclesInCurrentPhase() const noexcept { return m_cyclesInCurrentPhase; }

    private:
        static int s_nextId;

        const int m_id;
        const std::string m_cropName;
        const int m_growthDaysToHarvest;
        const int m_cyclesPerPhase;
        int m_healthIndex;
        GrowthPhase m_phase;
        int m_cyclesInCurrentPhase;
        double m_accumulatedCost;
    };

} // namespace greenhouse
