#pragma once

#include "Actuators.hpp"
#include "Consumables.hpp"
#include "EventLog.hpp"
#include "Microclimate.hpp"
#include "Plant.hpp"
#include "Sensors.hpp"
#include "Tariff.hpp"
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace greenhouse {

    struct ClimatePreferences {
        double temperature;
        double humidity;
        double light;
        double fertilizer;
    };

    class Greenhouse {
    public:
        static constexpr std::size_t kMaxPlantSlots = 4;
        static constexpr int kFirstDay = 1;

        Greenhouse(std::string name, const Tariff& tariff);

        void RunControlCycle();
        void PlantCrop(const std::string& cropName,
            int growthDaysToHarvest,
            const ClimatePreferences& preferences);
        [[nodiscard]] Harvest CollectHarvest(int plantId, const std::string& harvestDate, double weightKg);
        void RemovePlant(int plantId);

        void ServiceEquipment(double addWater, double addFertilizer);
        void ToggleSensorMode(int inventoryId);
        void SetAllSensorsMode(bool ecoMode);
        void RunActuatorManually(int actuatorCode, double intensity);
        void SetTargetMicroclimate(double temp, double humidity, double light, double fertilizer);

        void SaveState(const std::string& filePath = "greenhouse_state.txt") const;
        bool LoadState(const std::string& filePath = "greenhouse_state.txt");
        void ResetState(const std::string& filePath = "greenhouse_state.txt");

        [[nodiscard]] const std::string& GetName() const noexcept { return m_name; }
        [[nodiscard]] int GetCurrentCycle() const noexcept { return m_currentCycle; }
        [[nodiscard]] int GetCurrentDay() const noexcept { return (m_currentCycle / Plant::kPollsPerDay) + kFirstDay; }
        [[nodiscard]] const Microclimate& GetMicroclimate() const noexcept { return *m_microclimate; }
        [[nodiscard]] const Consumables& GetConsumables() const noexcept { return *m_consumables; }
        [[nodiscard]] const EventLog& GetEventLog() const noexcept { return *m_eventLog; }
        [[nodiscard]] const std::vector<std::unique_ptr<Plant>>& GetPlants() const noexcept { return m_plants; }
        [[nodiscard]] const std::vector<std::unique_ptr<BaseSensor>>& GetSensors() const noexcept { return m_sensors; }
        [[nodiscard]] const std::vector<std::unique_ptr<BaseActuator>>& GetActuators() const noexcept { return m_actuators; }

    private:
        void InitializeDefaultEquipment();
        void ValidatePhysicalBounds(const ClimatePreferences& prefs) const;
        [[nodiscard]] bool IsCompatibleWithCurrentTarget(const ClimatePreferences& prefs) const noexcept;
        void ApplyNaturalEnvironmentDrift();
        void DistributeCycleCost(double cycleCost);

        std::string m_name;
        int m_currentCycle;
        const Tariff& m_tariff;

        std::unique_ptr<Microclimate> m_microclimate;
        std::unique_ptr<Consumables> m_consumables;
        std::unique_ptr<EventLog> m_eventLog;

        std::vector<std::unique_ptr<Plant>> m_plants;
        std::vector<std::unique_ptr<BaseSensor>> m_sensors;
        std::vector<std::unique_ptr<BaseActuator>> m_actuators;

        std::function<void(BaseSensor&, EventLog&, int)> m_onLowBatteryCallback;
    };

} // namespace greenhouse
