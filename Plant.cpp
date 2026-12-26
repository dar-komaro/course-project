#include "Plant.hpp"
#include "Exceptions.hpp"
#include <algorithm>
#include <utility>

namespace greenhouse {

    namespace {
        constexpr int kInitialPlantId = 1;
        constexpr int kMaxHealthIndex = 100;
        constexpr int kMinHealthIndex = 0;
        constexpr int kHealthRecoveryStep = 5;
        constexpr int kHealthDamageStep = 15;
        constexpr int kPreHarvestPhaseCount = 3;
        constexpr int kMinCyclesPerPhase = 1;
        constexpr int kMinGrowthDays = 2;

        constexpr int kTopGradeMinHealth = 80;
        constexpr int kFirstGradeMinHealth = 50;
    } // namespace


    int Plant::s_nextId = kInitialPlantId;

    std::string GrowthPhaseToString(GrowthPhase phase) {
        switch (phase) {
        case GrowthPhase::Seedling:     return "Рассада";
        case GrowthPhase::ActiveGrowth: return "Активный рост";
        case GrowthPhase::Flowering:    return "Цветение";
        case GrowthPhase::Fruiting:     return "Плодоношение";
        case GrowthPhase::Overripe:     return "Перезревшее";
        case GrowthPhase::Withered:     return "Увядшее";
        }
        return "Неизвестно";
    }
    Harvest::Harvest(std::string harvestDate,
        double weightKg,
        double totalCost,
        std::string grade)
        : m_harvestDate(std::move(harvestDate)),
        m_weightKg(weightKg),
        m_totalCost(totalCost),
        m_grade(std::move(grade)) {
        if (m_harvestDate.empty()) {
            throw GreenhouseException("Дата сбора урожая не может быть пустой.");
        }
        if (weightKg <= 0.0 || totalCost < 0.0) {
            throw GreenhouseException("Масса урожая должна быть больше нуля, а себестоимость — неотрицательной.");
        }
        if (m_grade.empty()) {
            throw GreenhouseException("Сортность урожая не может быть пустой.");
        }
    }

    std::string Harvest::DetermineGradeByHealth(int healthIndex) {
        if (healthIndex >= kTopGradeMinHealth) {
            return "Высший сорт";
        }
        if (healthIndex >= kFirstGradeMinHealth) {
            return "Первый сорт";
        }
        return "Второй сорт";
    }


    double Harvest::CalculateProfit(double marketPricePerKg) const noexcept {
        return (m_weightKg * marketPricePerKg) - m_totalCost;
    }

    Plant::Plant(std::string cropName, int growthDaysToHarvest)
        : m_id(s_nextId++),
        m_cropName(std::move(cropName)),
        m_growthDaysToHarvest(growthDaysToHarvest),
        m_cyclesPerPhase(std::max(kMinCyclesPerPhase, (growthDaysToHarvest* kPollsPerDay) / kPreHarvestPhaseCount)),
        m_healthIndex(kMaxHealthIndex),
        m_phase(GrowthPhase::Seedling),
        m_cyclesInCurrentPhase(0),
        m_accumulatedCost(0.0) {
        if (m_cropName.empty()) {
            throw GreenhouseException("Название культуры не может быть пустым.");
        }
        if (growthDaysToHarvest < kMinGrowthDays) {
            throw GreenhouseException("Срок созревания культуры должен быть не меньше 2 дней.");
        }
    }

    void Plant::UpdateHealth(const Microclimate& climate) {
        if (!IsAlive()) {
            return;
        }

        if (climate.IsWithinAcceptableRange()) {
            m_healthIndex = std::min(kMaxHealthIndex, m_healthIndex + kHealthRecoveryStep);
        }
        else {
            m_healthIndex = std::max(kMinHealthIndex, m_healthIndex - kHealthDamageStep);
            if (m_healthIndex == kMinHealthIndex) {
                m_phase = GrowthPhase::Withered;
            }
        }
    }

    void Plant::AdvanceGrowthPhase() {
        if (!IsAlive()) {
            return;
        }

        ++m_cyclesInCurrentPhase;

        if (m_cyclesInCurrentPhase < m_cyclesPerPhase) {
            return;
        }

        m_cyclesInCurrentPhase = 0;

        switch (m_phase) {
        case GrowthPhase::Seedling:
            m_phase = GrowthPhase::ActiveGrowth;
            break;
        case GrowthPhase::ActiveGrowth:
            m_phase = GrowthPhase::Flowering;
            break;
        case GrowthPhase::Flowering:
            m_phase = GrowthPhase::Fruiting;
            break;
        case GrowthPhase::Fruiting:
            m_phase = GrowthPhase::Overripe;
            break;
        case GrowthPhase::Overripe:
            m_phase = GrowthPhase::Withered;
            m_healthIndex = kMinHealthIndex;
            break;
        case GrowthPhase::Withered:
            break;
        }
    }

    void Plant::AddAccumulatedCost(double cost) {
        if (cost < 0.0) {
            throw GreenhouseException("Затраты на растение не могут быть отрицательными.");
        }
        m_accumulatedCost += cost;
    }

    void Plant::RestoreState(int healthIndex, GrowthPhase phase, int cyclesInPhase, double accumulatedCost) {
        if (healthIndex < kMinHealthIndex || healthIndex > kMaxHealthIndex ||
            cyclesInPhase < 0 || accumulatedCost < 0.0) {
            throw GreenhouseException("Повреждённые данные растения в файле сохранения.");
        }
        m_healthIndex = healthIndex;
        m_phase = phase;
        m_cyclesInCurrentPhase = cyclesInPhase;
        m_accumulatedCost = accumulatedCost;
    }

} // namespace greenhouse
