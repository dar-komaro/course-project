#include "Sensors.hpp"
#include "Exceptions.hpp"
#include <algorithm>
#include <cmath>
#include <utility>

namespace greenhouse {

    namespace {
        constexpr int kInitialSensorId = 100;
        constexpr double kMaxBatteryLevel = 100.0;
        constexpr double kStandardBatteryDrain = 8.0;
        constexpr double kEcoBatteryDrain = 3.0;
        constexpr double kEcoRoundingFactor = 10.0;
    } // namespace

    int BaseSensor::s_nextInventoryId = kInitialSensorId;

    double StandardMode::GetBatteryDrain() const noexcept {
        return kStandardBatteryDrain;
    }

    double StandardMode::ApplyPrecisionFilter(double rawValue) const noexcept {
        return rawValue;
    }

    std::string StandardMode::GetModeName() const {
        return "Обычный";
    }

    double EcoMode::GetBatteryDrain() const noexcept {
        return kEcoBatteryDrain;
    }

    double EcoMode::ApplyPrecisionFilter(double rawValue) const noexcept {
        return std::round(rawValue * kEcoRoundingFactor) / kEcoRoundingFactor;
    }

    std::string EcoMode::GetModeName() const {
        return "Экономный";
    }

    BaseSensor::BaseSensor(std::string name, std::unique_ptr<IMeasurementStrategy> strategy)
        : m_inventoryId(s_nextInventoryId++),
        m_name(std::move(name)),
        m_batteryLevel(kMaxBatteryLevel),
        m_strategy(std::move(strategy)) {
        if (m_name.empty()) {
            throw GreenhouseException("Название датчика не может быть пустым.");
        }
        if (!m_strategy) {
            throw GreenhouseException("Стратегия измерения датчика не может быть пустой.");
        }
    }

    double BaseSensor::TakeMeasurement(Microclimate& climate) {
        if (m_batteryLevel <= 0.0) {
            throw LowBatteryException("Датчик «" + m_name + "» полностью разряжен (0%).");
        }

        const double rawValue = ReadRawValue(climate);
        const double measuredValue = m_strategy->ApplyPrecisionFilter(rawValue);

        m_batteryLevel = std::max(0.0, m_batteryLevel - m_strategy->GetBatteryDrain());
        UpdateClimateParameter(climate, measuredValue);

        return measuredValue;
    }

    void BaseSensor::ReplaceBattery() noexcept {
        m_batteryLevel = kMaxBatteryLevel;
    }

    void BaseSensor::SetBatteryLevel(double level) {
        if (level < 0.0 || level > kMaxBatteryLevel) {
            throw GreenhouseException("Некорректный уровень заряда батареи в файле сохранения.");
        }
        m_batteryLevel = level;
    }

    void BaseSensor::SetStrategy(std::unique_ptr<IMeasurementStrategy> strategy) {
        if (!strategy) {
            throw GreenhouseException("Невозможно установить пустую стратегию измерения.");
        }
        m_strategy = std::move(strategy);
    }

    std::string BaseSensor::GetCurrentModeName() const {
        return m_strategy->GetModeName();
    }

    TemperatureSensor::TemperatureSensor(std::unique_ptr<IMeasurementStrategy> strategy)
        : BaseSensor("Датчик температуры", std::move(strategy)) {
    }

    double TemperatureSensor::ReadRawValue(const Microclimate& climate) const {
        return climate.GetCurrentTemperature();
    }

    void TemperatureSensor::UpdateClimateParameter(Microclimate& climate, double measuredValue) const {
        climate.UpdateReading("temperature", measuredValue);
    }

    HumiditySensor::HumiditySensor(std::unique_ptr<IMeasurementStrategy> strategy)
        : BaseSensor("Датчик влажности", std::move(strategy)) {
    }

    double HumiditySensor::ReadRawValue(const Microclimate& climate) const {
        return climate.GetCurrentHumidity();
    }

    void HumiditySensor::UpdateClimateParameter(Microclimate& climate, double measuredValue) const {
        climate.UpdateReading("humidity", measuredValue);
    }

    LightSensor::LightSensor(std::unique_ptr<IMeasurementStrategy> strategy)
        : BaseSensor("Датчик освещённости", std::move(strategy)) {
    }

    double LightSensor::ReadRawValue(const Microclimate& climate) const {
        return climate.GetCurrentLight();
    }

    void LightSensor::UpdateClimateParameter(Microclimate& climate, double measuredValue) const {
        climate.UpdateReading("light", measuredValue);
    }

    FertilizerSensor::FertilizerSensor(std::unique_ptr<IMeasurementStrategy> strategy)
        : BaseSensor("Датчик удобрений", std::move(strategy)) {
    }

    double FertilizerSensor::ReadRawValue(const Microclimate& climate) const {
        return climate.GetCurrentFertilizer();
    }

    void FertilizerSensor::UpdateClimateParameter(Microclimate& climate, double measuredValue) const {
        climate.UpdateReading("fertilizer", measuredValue);
    }

} // namespace greenhouse
