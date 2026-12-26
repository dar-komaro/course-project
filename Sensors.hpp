#pragma once

#include "Microclimate.hpp"
#include <memory>
#include <string>

namespace greenhouse {

    class IMeasurementStrategy {
    public:
        virtual ~IMeasurementStrategy() noexcept = default;
        [[nodiscard]] virtual double GetBatteryDrain() const noexcept = 0;
        [[nodiscard]] virtual double ApplyPrecisionFilter(double rawValue) const noexcept = 0;
        [[nodiscard]] virtual std::string GetModeName() const = 0;
    };

    class StandardMode final : public IMeasurementStrategy {
    public:
        [[nodiscard]] double GetBatteryDrain() const noexcept override;
        [[nodiscard]] double ApplyPrecisionFilter(double rawValue) const noexcept override;
        [[nodiscard]] std::string GetModeName() const override;
    };

    class EcoMode final : public IMeasurementStrategy {
    public:
        [[nodiscard]] double GetBatteryDrain() const noexcept override;
        [[nodiscard]] double ApplyPrecisionFilter(double rawValue) const noexcept override;
        [[nodiscard]] std::string GetModeName() const override;
    };

    class BaseSensor {
    public:
        BaseSensor(std::string name, std::unique_ptr<IMeasurementStrategy> strategy);
        virtual ~BaseSensor() noexcept = default;

        double TakeMeasurement(Microclimate& climate);
        void ReplaceBattery() noexcept;
        void SetBatteryLevel(double level);
        void SetStrategy(std::unique_ptr<IMeasurementStrategy> strategy);

        [[nodiscard]] int GetInventoryId() const noexcept { return m_inventoryId; }
        [[nodiscard]] const std::string& GetName() const noexcept { return m_name; }
        [[nodiscard]] double GetBatteryLevel() const noexcept { return m_batteryLevel; }
        [[nodiscard]] std::string GetCurrentModeName() const;

    protected:
        [[nodiscard]] virtual double ReadRawValue(const Microclimate& climate) const = 0;
        virtual void UpdateClimateParameter(Microclimate& climate, double measuredValue) const = 0;

    private:
        static int s_nextInventoryId;

        const int m_inventoryId;
        const std::string m_name;
        double m_batteryLevel;
        std::unique_ptr<IMeasurementStrategy> m_strategy;
    };

    class TemperatureSensor final : public BaseSensor {
    public:
        explicit TemperatureSensor(std::unique_ptr<IMeasurementStrategy> strategy = std::make_unique<StandardMode>());

    protected:
        [[nodiscard]] double ReadRawValue(const Microclimate& climate) const override;
        void UpdateClimateParameter(Microclimate& climate, double measuredValue) const override;
    };

    class HumiditySensor final : public BaseSensor {
    public:
        explicit HumiditySensor(std::unique_ptr<IMeasurementStrategy> strategy = std::make_unique<StandardMode>());

    protected:
        [[nodiscard]] double ReadRawValue(const Microclimate& climate) const override;
        void UpdateClimateParameter(Microclimate& climate, double measuredValue) const override;
    };

    class LightSensor final : public BaseSensor {
    public:
        explicit LightSensor(std::unique_ptr<IMeasurementStrategy> strategy = std::make_unique<StandardMode>());

    protected:
        [[nodiscard]] double ReadRawValue(const Microclimate& climate) const override;
        void UpdateClimateParameter(Microclimate& climate, double measuredValue) const override;
    };

    class FertilizerSensor final : public BaseSensor {
    public:
        explicit FertilizerSensor(std::unique_ptr<IMeasurementStrategy> strategy = std::make_unique<StandardMode>());

    protected:
        [[nodiscard]] double ReadRawValue(const Microclimate& climate) const override;
        void UpdateClimateParameter(Microclimate& climate, double measuredValue) const override;
    };

} // namespace greenhouse
