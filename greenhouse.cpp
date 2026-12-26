#include "Greenhouse.hpp"
#include "Exceptions.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <utility>

namespace greenhouse {

    namespace {
        constexpr double kDefaultTemp = 22.0;
        constexpr double kDefaultHumidity = 65.0;
        constexpr double kDefaultLight = 600.0;
        constexpr double kDefaultFertilizer = 10.0;

        constexpr double kMinValidTemp = -50.0;
        constexpr double kMaxValidTemp = 60.0;
        constexpr double kMaxValidHumidity = 100.0;
        constexpr double kMaxValidFertilizer = 100.0;

        constexpr double kMaxTempDiff = 2.5;
        constexpr double kMaxHumidityDiff = 7.0;
        constexpr double kMaxLightDiff = 100.0;
        constexpr double kMaxFertilizerDiff = 1.5;

        constexpr double kInitialWater = 120.0;
        constexpr double kTankCapacity = 200.0;
        constexpr double kInitialFertilizer = 25.0;

        constexpr double kLowBatteryThreshold = 20.0;

        constexpr double kHumidityDeviationTrigger = -5.0;
        constexpr double kTempLowTrigger = -2.0;
        constexpr double kTempHighTrigger = 2.0;
        constexpr double kLightDeviationTrigger = -80.0;
        constexpr double kFertilizerDeviationTrigger = -1.0;

        constexpr double kHumidityStepDivisor = 4.0;
        constexpr double kTempStepDivisor = 1.5;
        constexpr double kLightStepDivisor = 150.0;
        constexpr double kFertilizerStepDivisor = 1.0;
        constexpr double kMinCorrectionIntensity = 1.0;

        constexpr double kNaturalHumidityDrop = 4.5;
        constexpr double kNaturalTempDrift = 0.8;
        constexpr double kNaturalLightDrop = 50.0;
        constexpr double kNaturalFertilizerDrop = 0.6;

        constexpr int kDisplayPrecision = 1;
    } // namespace

    Greenhouse::Greenhouse(std::string name, const Tariff& tariff)
        : m_name(std::move(name)),
        m_currentCycle(0),
        m_tariff(tariff),
        m_microclimate(std::make_unique<Microclimate>(
            kDefaultTemp, kDefaultHumidity, kDefaultLight, kDefaultFertilizer)),
        m_consumables(std::make_unique<Consumables>(
            kInitialWater, kTankCapacity, kInitialFertilizer)),
        m_eventLog(std::make_unique<EventLog>()) {
        if (m_name.empty()) {
            throw GreenhouseException("Название теплицы не может быть пустым.");
        }

        InitializeDefaultEquipment();

        m_onLowBatteryCallback = [](BaseSensor& sensor, EventLog& log, int cycle) {
            if (sensor.GetBatteryLevel() > 0.0 &&
                sensor.GetBatteryLevel() < kLowBatteryThreshold &&
                sensor.GetCurrentModeName() != "Экономный") {
                sensor.SetStrategy(std::make_unique<EcoMode>());
                log.AddEntry(cycle,
                    "Низкий заряд датчика «" + sensor.GetName() +
                    "» (<20%). Автоматически включён Экономный режим.",
                    true);
            }
            };

        if (m_eventLog->GetAllEntries().empty()) {
            m_eventLog->AddEntry(m_currentCycle, "Теплица «" + m_name + "» готова к работе (слотов: 4).");
        }
    }

    void Greenhouse::InitializeDefaultEquipment() {
        m_sensors.clear();
        m_sensors.push_back(std::make_unique<TemperatureSensor>());
        m_sensors.push_back(std::make_unique<HumiditySensor>());
        m_sensors.push_back(std::make_unique<LightSensor>());
        m_sensors.push_back(std::make_unique<FertilizerSensor>());

        m_actuators.clear();
        m_actuators.push_back(std::make_unique<WateringSystem>());
        m_actuators.push_back(std::make_unique<HeatingSystem>());
        m_actuators.push_back(std::make_unique<CoolingSystem>());
        m_actuators.push_back(std::make_unique<LightingSystem>());
        m_actuators.push_back(std::make_unique<FertilizerSystem>());
    }

    void Greenhouse::ValidatePhysicalBounds(const ClimatePreferences& prefs) const {
        if (prefs.temperature < kMinValidTemp || prefs.temperature > kMaxValidTemp ||
            prefs.humidity < 0.0 || prefs.humidity > kMaxValidHumidity ||
            prefs.light < 0.0 ||
            prefs.fertilizer < 0.0 || prefs.fertilizer > kMaxValidFertilizer) {
            throw GreenhouseException("Введены физически некорректные параметры микроклимата.");
        }
    }

    bool Greenhouse::IsCompatibleWithCurrentTarget(const ClimatePreferences& prefs) const noexcept {
        return std::abs(prefs.temperature - m_microclimate->GetTargetTemperature()) <= kMaxTempDiff &&
            std::abs(prefs.humidity - m_microclimate->GetTargetHumidity()) <= kMaxHumidityDiff &&
            std::abs(prefs.light - m_microclimate->GetTargetLight()) <= kMaxLightDiff &&
            std::abs(prefs.fertilizer - m_microclimate->GetTargetFertilizer()) <= kMaxFertilizerDiff;
    }

    void Greenhouse::PlantCrop(const std::string& cropName,
        int growthDaysToHarvest,
        const ClimatePreferences& preferences) {
        if (cropName.empty()) {
            throw GreenhouseException("Название культуры не может быть пустым.");
        }

        ValidatePhysicalBounds(preferences);

        if (m_plants.size() >= kMaxPlantSlots) {
            m_eventLog->AddEntry(m_currentCycle,
                "Отказ высадки «" + cropName + "»: все 4 слота заняты.",
                true);
            throw GreenhouseException("В теплице нет свободных посадочных слотов (максимум 4).");
        }

        if (m_plants.empty()) {
            m_plants.push_back(std::make_unique<Plant>(cropName, growthDaysToHarvest));

            m_microclimate->SetTargetValues(preferences.temperature,
                preferences.humidity,
                preferences.light,
                preferences.fertilizer);
            m_microclimate->UpdateReading("temperature", preferences.temperature);
            m_microclimate->UpdateReading("humidity", preferences.humidity);
            m_microclimate->UpdateReading("light", preferences.light);
            m_microclimate->UpdateReading("fertilizer", preferences.fertilizer);

            m_eventLog->AddEntry(m_currentCycle,
                "Высажена первая культура «" + cropName + "» (код #" +
                std::to_string(m_plants.back()->GetId()) +
                "). Параметры микроклимата обновлены под неё.");
        }
        else {
            if (!IsCompatibleWithCurrentTarget(preferences)) {
                const std::string reason =
                    "Невозможно высадить данную культуру («" + cropName +
                    "»), так как она погибнет из-за различия микроклимата с уже растущими растениями.";
                m_eventLog->AddEntry(m_currentCycle, reason, true);
                throw GreenhouseException(reason);
            }

            m_plants.push_back(std::make_unique<Plant>(cropName, growthDaysToHarvest));
            m_eventLog->AddEntry(m_currentCycle,
                "Высажена культура «" + cropName + "» (код #" +
                std::to_string(m_plants.back()->GetId()) +
                ", срок созревания: " + std::to_string(growthDaysToHarvest) + " дн.).");
        }
    }

    void Greenhouse::SetTargetMicroclimate(double temp, double humidity, double light, double fertilizer) {
        const ClimatePreferences newPrefs{ temp, humidity, light, fertilizer };
        ValidatePhysicalBounds(newPrefs);

        if (!m_plants.empty() && !IsCompatibleWithCurrentTarget(newPrefs)) {
            const std::string reason =
                "Нельзя поменять параметры микроклимата, так как растущие в теплице культуры погибнут.";
            m_eventLog->AddEntry(m_currentCycle, reason, true);
            throw GreenhouseException(reason);
        }

        m_microclimate->SetTargetValues(temp, humidity, light, fertilizer);
        m_eventLog->AddEntry(m_currentCycle, "Агроном обновил целевые параметры микроклимата.");
    }

    void Greenhouse::ApplyNaturalEnvironmentDrift() {
        m_microclimate->UpdateReading(
            "humidity", std::max(0.0, m_microclimate->GetCurrentHumidity() - kNaturalHumidityDrop));
        m_microclimate->UpdateReading(
            "temperature", m_microclimate->GetCurrentTemperature() + kNaturalTempDrift);
        m_microclimate->UpdateReading(
            "light", std::max(0.0, m_microclimate->GetCurrentLight() - kNaturalLightDrop));
        m_microclimate->UpdateReading(
            "fertilizer", std::max(0.0, m_microclimate->GetCurrentFertilizer() - kNaturalFertilizerDrop));
    }

    void Greenhouse::DistributeCycleCost(double cycleCost) {
        if (m_plants.empty() || cycleCost <= 0.0) {
            return;
        }
        const double costPerPlant = cycleCost / static_cast<double>(m_plants.size());
        for (auto& plant : m_plants) {
            plant->AddAccumulatedCost(costPerPlant);
        }
    }

    void Greenhouse::RunControlCycle() {
        ++m_currentCycle;
        double cycleExpenses = 0.0;

        ApplyNaturalEnvironmentDrift();

        bool tempMeasured = false;
        bool humidityMeasured = false;
        bool lightMeasured = false;
        bool fertilizerMeasured = false;

        for (auto& sensor : m_sensors) {
            try {
                (void)sensor->TakeMeasurement(*m_microclimate);
                const double pollCost = m_tariff.CalculatePollCost();
                m_consumables->AddExpense(pollCost);
                cycleExpenses += pollCost;

                if (dynamic_cast<TemperatureSensor*>(sensor.get()) != nullptr) {
                    tempMeasured = true;
                }
                else if (dynamic_cast<HumiditySensor*>(sensor.get()) != nullptr) {
                    humidityMeasured = true;
                }
                else if (dynamic_cast<LightSensor*>(sensor.get()) != nullptr) {
                    lightMeasured = true;
                }
                else if (dynamic_cast<FertilizerSensor*>(sensor.get()) != nullptr) {
                    fertilizerMeasured = true;
                }

                if (m_onLowBatteryCallback) {
                    m_onLowBatteryCallback(*sensor, *m_eventLog, m_currentCycle);
                }
            }
            catch (const LowBatteryException& ex) {
                m_eventLog->AddEntry(m_currentCycle, ex.what(), true);
            }
        }

        const auto deviations = m_microclimate->CalculateDeviations();

        for (auto& actuator : m_actuators) {
            try {
                if (dynamic_cast<WateringSystem*>(actuator.get()) != nullptr &&
                    humidityMeasured &&
                    deviations.at("humidity") < kHumidityDeviationTrigger) {
                    const double intensity = std::max(
                        kMinCorrectionIntensity, std::abs(deviations.at("humidity")) / kHumidityStepDivisor);
                    const double workCost = actuator->ExecuteCorrection(
                        intensity, *m_microclimate, *m_consumables, m_tariff);
                    cycleExpenses += workCost;
                    m_eventLog->AddEntry(m_currentCycle, "Автополив выполнен.");
                }
                else if (dynamic_cast<HeatingSystem*>(actuator.get()) != nullptr &&
                    tempMeasured &&
                    deviations.at("temperature") < kTempLowTrigger) {
                    const double intensity = std::max(
                        kMinCorrectionIntensity, std::abs(deviations.at("temperature")) / kTempStepDivisor);
                    const double workCost = actuator->ExecuteCorrection(
                        intensity, *m_microclimate, *m_consumables, m_tariff);
                    cycleExpenses += workCost;
                    m_eventLog->AddEntry(m_currentCycle, "Автообогрев выполнен.");
                }
                else if (dynamic_cast<CoolingSystem*>(actuator.get()) != nullptr &&
                    tempMeasured &&
                    deviations.at("temperature") > kTempHighTrigger) {
                    const double intensity = std::max(
                        kMinCorrectionIntensity, deviations.at("temperature") / kTempStepDivisor);
                    const double workCost = actuator->ExecuteCorrection(
                        intensity, *m_microclimate, *m_consumables, m_tariff);
                    cycleExpenses += workCost;
                    m_eventLog->AddEntry(m_currentCycle, "Автовентиляция выполнена.");
                }
                else if (dynamic_cast<LightingSystem*>(actuator.get()) != nullptr &&
                    lightMeasured &&
                    deviations.at("light") < kLightDeviationTrigger) {
                    const double intensity = std::max(
                        kMinCorrectionIntensity, std::abs(deviations.at("light")) / kLightStepDivisor);
                    const double workCost = actuator->ExecuteCorrection(
                        intensity, *m_microclimate, *m_consumables, m_tariff);
                    cycleExpenses += workCost;
                    m_eventLog->AddEntry(m_currentCycle, "Автодосветка выполнена.");
                }
                else if (dynamic_cast<FertilizerSystem*>(actuator.get()) != nullptr &&
                    fertilizerMeasured &&
                    deviations.at("fertilizer") < kFertilizerDeviationTrigger) {
                    const double intensity = std::max(
                        kMinCorrectionIntensity, std::abs(deviations.at("fertilizer")) / kFertilizerStepDivisor);
                    const double workCost = actuator->ExecuteCorrection(
                        intensity, *m_microclimate, *m_consumables, m_tariff);
                    cycleExpenses += workCost;
                    m_eventLog->AddEntry(m_currentCycle, "Автовнесение удобрений выполнено.");
                }
            }
            catch (const GreenhouseException& ex) {
                m_eventLog->AddEntry(m_currentCycle, ex.what(), true);
            }
        }

        DistributeCycleCost(cycleExpenses);

        for (auto& plant : m_plants) {
            const std::string cropName = plant->GetCropName();
            const int plantId = plant->GetId();
            const GrowthPhase prevPhase = plant->GetPhase();
            plant->UpdateHealth(*m_microclimate);
            plant->AdvanceGrowthPhase();

            if (plant->IsReadyForHarvest() && prevPhase != GrowthPhase::Fruiting) {
                m_eventLog->AddEntry(m_currentCycle,
                    "Урожай созрел: «" + cropName + "» (код #" + std::to_string(plantId) + ").");
            }
            else if (plant->CanBeRemoved() && prevPhase != plant->GetPhase()) {
                m_eventLog->AddEntry(m_currentCycle,
                    "Внимание: растение «" + cropName + "» (код #" + std::to_string(plantId) +
                    ") перешло в фазу «" + GrowthPhaseToString(plant->GetPhase()) +
                    "». Требуется ручная уборка для освобождения слота.",
                    true);
            }
        }
    }

    Harvest Greenhouse::CollectHarvest(int plantId, const std::string& harvestDate, double weightKg) {
        if (weightKg <= 0.0) {
            throw GreenhouseException("Собранная масса урожая должна быть больше нуля.");
        }
        for (auto it = m_plants.begin(); it != m_plants.end(); ++it) {
            if ((*it)->GetId() == plantId) {
                if (!(*it)->IsReadyForHarvest()) {
                    const std::string reason =
                        "Сбор невозможен: растение #" + std::to_string(plantId) +
                        " находится в фазе «" + GrowthPhaseToString((*it)->GetPhase()) + "».";
                    m_eventLog->AddEntry(m_currentCycle, reason, true);
                    throw HarvestNotReadyException(reason);
                }
                const std::string cropName = (*it)->GetCropName();
                const double cost = (*it)->GetAccumulatedCost();
                const std::string grade = Harvest::DetermineGradeByHealth((*it)->GetHealthIndex());

                std::ostringstream oss;
                oss << std::fixed << std::setprecision(kDisplayPrecision) << weightKg;

                Harvest harvest(harvestDate, weightKg, cost, grade);
                m_plants.erase(it);

                m_eventLog->AddEntry(m_currentCycle,
                    "Собран урожай «" + cropName + "» (" + oss.str() +
                    " кг, " + grade + "). Посадочный слот освобождён.");
                return harvest;

            }
        }
        throw GreenhouseException("Растение с кодом #" + std::to_string(plantId) + " не найдено в теплице.");
    }
    void Greenhouse::RemovePlant(int plantId) {
        for (auto it = m_plants.begin(); it != m_plants.end(); ++it) {
            if ((*it)->GetId() == plantId) {
                if (!(*it)->CanBeRemoved()) {
                    const std::string reason =
                        "Невозможно убрать растение #" + std::to_string(plantId) +
                        ": оно ещё растёт (фаза «" + GrowthPhaseToString((*it)->GetPhase()) + "»).";
                    m_eventLog->AddEntry(m_currentCycle, reason, true);
                    throw GreenhouseException(reason);
                }
                const std::string cropName = (*it)->GetCropName();
                m_plants.erase(it);
                m_eventLog->AddEntry(m_currentCycle,
                    "Агроном убрал растение «" + cropName + "» (код #" +
                    std::to_string(plantId) + "). Посадочный слот освобождён.");
                return;
            }
        }
        throw GreenhouseException("Растение с кодом #" + std::to_string(plantId) + " не найдено в теплице.");
    }
    void Greenhouse::ServiceEquipment(double addWater, double addFertilizer) {
        if (addWater < 0.0 || addFertilizer < 0.0) {
            throw GreenhouseException("Объём добавляемой воды и удобрений не может быть отрицательным.");
        }
        m_consumables->Replenish(addWater, addFertilizer);
        for (auto& sensor : m_sensors) {
            sensor->ReplaceBattery();
            sensor->SetStrategy(std::make_unique<StandardMode>());
        }
        for (auto& actuator : m_actuators) {
            actuator->Repair();
        }
        m_eventLog->AddEntry(m_currentCycle,
            "Агроном провёл обслуживание: батареи 100%, режим датчиков «Обычный», запасы пополнены.");
    }
    void Greenhouse::ToggleSensorMode(int inventoryId) {
        for (auto& sensor : m_sensors) {
            if (sensor->GetInventoryId() == inventoryId) {
                if (sensor->GetCurrentModeName() == "Обычный") {
                    sensor->SetStrategy(std::make_unique<EcoMode>());
                }
                else {
                    sensor->SetStrategy(std::make_unique<StandardMode>());
                }
                m_eventLog->AddEntry(m_currentCycle,
                    "Режим датчика «" + sensor->GetName() + "» (#" +
                    std::to_string(inventoryId) + ") изменён на «" +
                    sensor->GetCurrentModeName() + "».");
                return;
            }
        }
        throw GreenhouseException("Датчик с инвентарным номером #" + std::to_string(inventoryId) + " не найден.");
    }
    void Greenhouse::SetAllSensorsMode(bool ecoMode) {
        for (auto& sensor : m_sensors) {
            if (ecoMode) {
                sensor->SetStrategy(std::make_unique<EcoMode>());
            }
            else {
                sensor->SetStrategy(std::make_unique<StandardMode>());
            }
        }
        const std::string modeTitle = ecoMode ? "Экономный" : "Обычный";
        m_eventLog->AddEntry(m_currentCycle,
            "Все датчики теплицы переведены в режим «" + modeTitle + "».");
    }
    void Greenhouse::RunActuatorManually(int actuatorCode, double intensity) {
        for (auto& actuator : m_actuators) {
            if (actuator->GetCode() == actuatorCode) {
                const double cost = actuator->ExecuteCorrection(
                    intensity, *m_microclimate, *m_consumables, m_tariff);
                DistributeCycleCost(cost);
                std::ostringstream oss;
                oss << std::fixed << std::setprecision(kDisplayPrecision) << intensity;
                m_eventLog->AddEntry(m_currentCycle,
                    "Ручной запуск: «" + actuator->GetName() + "» (интенсивность " +
                    oss.str() + ").");
                return;
            }
        }
        throw GreenhouseException("Исполнительная система с кодом #" + std::to_string(actuatorCode) + " не найдена.");
    }
    void Greenhouse::SaveState(const std::string& filePath) const {
        std::ofstream out(filePath);
        if (!out.is_open()) {
            throw GreenhouseException("Не удалось открыть файл для сохранения состояния: " + filePath);
        }
        out << std::quoted(m_name) << ' ' << m_currentCycle << '\n';
        out << m_microclimate->GetCurrentTemperature() << ' ' << m_microclimate->GetTargetTemperature() << ' '
            << m_microclimate->GetCurrentHumidity() << ' ' << m_microclimate->GetTargetHumidity() << ' '
            << m_microclimate->GetCurrentLight() << ' ' << m_microclimate->GetTargetLight() << ' '
            << m_microclimate->GetCurrentFertilizer() << ' ' << m_microclimate->GetTargetFertilizer() << '\n';
        out << m_consumables->GetWaterLevel() << ' '
            << m_consumables->GetFertilizerLevel() << ' '
            << m_consumables->GetTotalExpenses() << '\n';
        out << m_sensors.size() << '\n';
        for (const auto& s : m_sensors) {
            out << s->GetBatteryLevel() << ' ' << std::quoted(s->GetCurrentModeName()) << '\n';
        }
        out << m_plants.size() << '\n';
        for (const auto& p : m_plants) {
            out << std::quoted(p->GetCropName()) << ' '
                << p->GetGrowthDaysToHarvest() << ' '
                << p->GetHealthIndex() << ' '
                << static_cast<int>(p->GetPhase()) << ' '
                << p->GetCyclesInCurrentPhase() << ' '
                << p->GetAccumulatedCost() << '\n';
        }
    }
    bool Greenhouse::LoadState(const std::string& filePath) {
        if (!std::filesystem::exists(filePath)) {
            return false;
        }
        std::ifstream in(filePath);
        if (!in.is_open()) {
            return false;
        }
        std::string loadedName;
        int loadedCycle = 0;
        if (!(in >> std::quoted(loadedName) >> loadedCycle)) {
            return false;
        }
        double curTemp = 0.0, tgtTemp = 0.0;
        double curHum = 0.0, tgtHum = 0.0;
        double curLight = 0.0, tgtLight = 0.0;
        double curFert = 0.0, tgtFert = 0.0;
        if (!(in >> curTemp >> tgtTemp >> curHum >> tgtHum >> curLight >> tgtLight >> curFert >> tgtFert)) {
            return false;
        }
        double water = 0.0, fert = 0.0, expenses = 0.0;
        if (!(in >> water >> fert >> expenses)) {
            return false;
        }
        std::size_t sensorCount = 0;
        if (!(in >> sensorCount) || sensorCount != m_sensors.size()) {
            return false;
        }
        for (std::size_t i = 0; i < sensorCount; ++i) {
            double battery = 0.0;
            std::string modeName;
            if (!(in >> battery >> std::quoted(modeName))) {
                return false;
            }
            m_sensors[i]->SetBatteryLevel(battery);
            if (modeName == "Экономный") {
                m_sensors[i]->SetStrategy(std::make_unique<EcoMode>());
            }
            else {
                m_sensors[i]->SetStrategy(std::make_unique<StandardMode>());
            }
        }
        std::size_t plantCount = 0;
        if (!(in >> plantCount) || plantCount > kMaxPlantSlots) {
            return false;
        }
        std::vector<std::unique_ptr<Plant>> loadedPlants;
        for (std::size_t i = 0; i < plantCount; ++i) {
            std::string cropName;
            int growthDays = 0;
            int health = 0;
            int phaseInt = 0;
            int cyclesInPhase = 0;
            double accCost = 0.0;
            if (!(in >> std::quoted(cropName) >> growthDays >> health >> phaseInt >> cyclesInPhase >> accCost)) {
                return false;
            }
            auto plant = std::make_unique<Plant>(cropName, growthDays);
            plant->RestoreState(health, static_cast<GrowthPhase>(phaseInt), cyclesInPhase, accCost);
            loadedPlants.push_back(std::move(plant));
        }
        m_name = std::move(loadedName);
        m_currentCycle = loadedCycle;
        m_microclimate->SetTargetValues(tgtTemp, tgtHum, tgtLight, tgtFert);
        m_microclimate->UpdateReading("temperature", curTemp);
        m_microclimate->UpdateReading("humidity", curHum);
        m_microclimate->UpdateReading("light", curLight);
        m_microclimate->UpdateReading("fertilizer", curFert);
        m_consumables->RestoreState(water, fert, expenses);
        m_plants = std::move(loadedPlants);
        m_eventLog->AddEntry(m_currentCycle, "Состояние теплицы восстановлено из файла «" + filePath + "».");
        return true;
    }
    void Greenhouse::ResetState(const std::string& filePath) {
        if (std::filesystem::exists(filePath)) {
            std::filesystem::remove(filePath);
        }
        const std::string logPath = m_eventLog->GetLogFilePath();
        if (!logPath.empty() && std::filesystem::exists(logPath)) {
            std::filesystem::remove(logPath);
        }
        m_currentCycle = 0;
        m_plants.clear();
        m_microclimate = std::make_unique<Microclimate>(
            kDefaultTemp, kDefaultHumidity, kDefaultLight, kDefaultFertilizer);
        m_consumables = std::make_unique<Consumables>(
            kInitialWater, kTankCapacity, kInitialFertilizer);
        m_eventLog = std::make_unique<EventLog>(logPath);
        InitializeDefaultEquipment();
        m_eventLog->AddEntry(m_currentCycle, "Теплица сброшена в исходное состояние.");
    }
} // namespace greenhouse
