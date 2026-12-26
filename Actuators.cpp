#include "Actuators.hpp"
#include "Exceptions.hpp"
#include <algorithm>
#include <utility>

namespace greenhouse {

    namespace {
        constexpr int kInitialActuatorCode = 1;
        constexpr double kMaxHumidityPercent = 100.0;

        constexpr double kWaterLitersPerUnit = 5.0;
        constexpr double kPumpEnergyPerUnit = 0.2;
        constexpr double kHumidityGainPerUnit = 4.0;

        constexpr double kHeatingEnergyPerUnit = 1.5;
        constexpr double kTempGainPerUnit = 1.5;

        constexpr double kCoolingEnergyPerUnit = 1.1;
        constexpr double kTempDropPerUnit = 1.5;

        constexpr double kLightingEnergyPerUnit = 0.8;
        constexpr double kLightGainPerUnit = 150.0;

        constexpr double kFertilizerKgPerUnit = 0.25;
        constexpr double kDispenserEnergyPerUnit = 0.15;
        constexpr double kFertilizerGainPerUnit = 1.0;
    } // namespace

    int BaseActuator::s_nextCode = kInitialActuatorCode;

    BaseActuator::BaseActuator(std::string name)
        : m_code(s_nextCode++),
        m_name(std::move(name)),
        m_isOperational(true) {
        if (m_name.empty()) {
            throw GreenhouseException("Название исполнительной системы не может быть пустым.");
        }
    }

    void BaseActuator::EnsureReady() const {
        if (!m_isOperational) {
            throw GreenhouseException("Исполнительная система «" + m_name + "» неисправна и требует обслуживания.");
        }
    }

    WateringSystem::WateringSystem()
        : BaseActuator("Система полива") {
    }

    double WateringSystem::ExecuteCorrection(double intensity,
        Microclimate& climate,
        Consumables& consumables,
        const Tariff& tariff) {
        EnsureReady();
        if (intensity <= 0.0) {
            throw GreenhouseException("Интенсивность полива должна быть больше нуля.");
        }

        const double waterNeeded = intensity * kWaterLitersPerUnit;
        const double energyNeeded = intensity * kPumpEnergyPerUnit;

        consumables.ConsumeWater(waterNeeded);

        const double cost = tariff.CalculateWorkCost(waterNeeded, energyNeeded, 0.0);
        consumables.AddExpense(cost);

        const double newHumidity = std::min(kMaxHumidityPercent,
            climate.GetCurrentHumidity() + (intensity * kHumidityGainPerUnit));
        climate.UpdateReading("humidity", newHumidity);

        return cost;
    }

    HeatingSystem::HeatingSystem()
        : BaseActuator("Система обогрева") {
    }

    double HeatingSystem::ExecuteCorrection(double intensity,
        Microclimate& climate,
        Consumables& consumables,
        const Tariff& tariff) {
        EnsureReady();
        if (intensity <= 0.0) {
            throw GreenhouseException("Интенсивность обогрева должна быть больше нуля.");
        }

        const double energyNeeded = intensity * kHeatingEnergyPerUnit;
        const double cost = tariff.CalculateWorkCost(0.0, energyNeeded, 0.0);
        consumables.AddExpense(cost);

        const double newTemp = climate.GetCurrentTemperature() + (intensity * kTempGainPerUnit);
        climate.UpdateReading("temperature", newTemp);

        return cost;
    }

    CoolingSystem::CoolingSystem()
        : BaseActuator("Система охлаждения") {
    }

    double CoolingSystem::ExecuteCorrection(double intensity,
        Microclimate& climate,
        Consumables& consumables,
        const Tariff& tariff) {
        EnsureReady();
        if (intensity <= 0.0) {
            throw GreenhouseException("Интенсивность охлаждения должна быть больше нуля.");
        }

        const double energyNeeded = intensity * kCoolingEnergyPerUnit;
        const double cost = tariff.CalculateWorkCost(0.0, energyNeeded, 0.0);
        consumables.AddExpense(cost);

        const double newTemp = climate.GetCurrentTemperature() - (intensity * kTempDropPerUnit);
        climate.UpdateReading("temperature", newTemp);

        return cost;
    }

    LightingSystem::LightingSystem()
        : BaseActuator("Система освещения") {
    }

    double LightingSystem::ExecuteCorrection(double intensity,
        Microclimate& climate,
        Consumables& consumables,
        const Tariff& tariff) {
        EnsureReady();
        if (intensity <= 0.0) {
            throw GreenhouseException("Интенсивность освещения должна быть больше нуля.");
        }

        const double energyNeeded = intensity * kLightingEnergyPerUnit;
        const double cost = tariff.CalculateWorkCost(0.0, energyNeeded, 0.0);
        consumables.AddExpense(cost);

        const double newLight = climate.GetCurrentLight() + (intensity * kLightGainPerUnit);
        climate.UpdateReading("light", newLight);

        return cost;
    }

    FertilizerSystem::FertilizerSystem()
        : BaseActuator("Система внесения удобрений") {
    }

    double FertilizerSystem::ExecuteCorrection(double intensity,
        Microclimate& climate,
        Consumables& consumables,
        const Tariff& tariff) {
        EnsureReady();
        if (intensity <= 0.0) {
            throw GreenhouseException("Интенсивность подачи удобрений должна быть больше нуля.");
        }

        const double fertilizerNeeded = intensity * kFertilizerKgPerUnit;
        const double energyNeeded = intensity * kDispenserEnergyPerUnit;

        consumables.ConsumeFertilizer(fertilizerNeeded);

        const double cost = tariff.CalculateWorkCost(0.0, energyNeeded, fertilizerNeeded);
        consumables.AddExpense(cost);

        const double newFertilizer = climate.GetCurrentFertilizer() + (intensity * kFertilizerGainPerUnit);
        climate.UpdateReading("fertilizer", newFertilizer);

        return cost;
    }

} // namespace greenhouse
