#pragma once

#include <map>
#include <string>

namespace greenhouse {

    class Microclimate {
    public:
        Microclimate(double targetTemp,
            double targetHumidity,
            double targetLight,
            double targetFertilizer);

        void UpdateReading(const std::string& parameter, double value);
        void SetTargetValues(double targetTemp,
            double targetHumidity,
            double targetLight,
            double targetFertilizer);

        [[nodiscard]] std::map<std::string, double> CalculateDeviations() const;
        [[nodiscard]] bool IsWithinAcceptableRange() const noexcept;

        [[nodiscard]] double GetCurrentTemperature() const noexcept { return m_currentTemperature; }
        [[nodiscard]] double GetTargetTemperature() const noexcept { return m_targetTemperature; }
        [[nodiscard]] double GetCurrentHumidity() const noexcept { return m_currentHumidity; }
        [[nodiscard]] double GetTargetHumidity() const noexcept { return m_targetHumidity; }
        [[nodiscard]] double GetCurrentLight() const noexcept { return m_currentLight; }
        [[nodiscard]] double GetTargetLight() const noexcept { return m_targetLight; }
        [[nodiscard]] double GetCurrentFertilizer() const noexcept { return m_currentFertilizer; }
        [[nodiscard]] double GetTargetFertilizer() const noexcept { return m_targetFertilizer; }

    private:
        double m_currentTemperature;
        double m_targetTemperature;
        double m_currentHumidity;
        double m_targetHumidity;
        double m_currentLight;
        double m_targetLight;
        double m_currentFertilizer;
        double m_targetFertilizer;
    };

} // namespace greenhouse
