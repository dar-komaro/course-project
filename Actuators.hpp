#pragma once

#include "Consumables.hpp"
#include "Microclimate.hpp"
#include "Tariff.hpp"
#include <string>

namespace greenhouse {

    class BaseActuator {
    public:
        explicit BaseActuator(std::string name);
        virtual ~BaseActuator() noexcept = default;

        [[nodiscard]] virtual double ExecuteCorrection(double intensity,
            Microclimate& climate,
            Consumables& consumables,
            const Tariff& tariff) = 0;

        [[nodiscard]] bool CheckReadiness() const noexcept { return m_isOperational; }
        void Repair() noexcept { m_isOperational = true; }
        void SetOperational(bool operational) noexcept { m_isOperational = operational; }

        [[nodiscard]] int GetCode() const noexcept { return m_code; }
        [[nodiscard]] const std::string& GetName() const noexcept { return m_name; }

    protected:
        void EnsureReady() const;

    private:
        static int s_nextCode;

        const int m_code;
        const std::string m_name;
        bool m_isOperational;
    };

    class WateringSystem final : public BaseActuator {
    public:
        WateringSystem();
        [[nodiscard]] double ExecuteCorrection(double intensity,
            Microclimate& climate,
            Consumables& consumables,
            const Tariff& tariff) override;
    };

    class HeatingSystem final : public BaseActuator {
    public:
        HeatingSystem();
        [[nodiscard]] double ExecuteCorrection(double intensity,
            Microclimate& climate,
            Consumables& consumables,
            const Tariff& tariff) override;
    };

    class CoolingSystem final : public BaseActuator {
    public:
        CoolingSystem();
        [[nodiscard]] double ExecuteCorrection(double intensity,
            Microclimate& climate,
            Consumables& consumables,
            const Tariff& tariff) override;
    };

    class LightingSystem final : public BaseActuator {
    public:
        LightingSystem();
        [[nodiscard]] double ExecuteCorrection(double intensity,
            Microclimate& climate,
            Consumables& consumables,
            const Tariff& tariff) override;
    };

    class FertilizerSystem final : public BaseActuator {
    public:
        FertilizerSystem();
        [[nodiscard]] double ExecuteCorrection(double intensity,
            Microclimate& climate,
            Consumables& consumables,
            const Tariff& tariff) override;
    };

} // namespace greenhouse
