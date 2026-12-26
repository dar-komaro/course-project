#include "Microclimate.hpp"
#include "Exceptions.hpp"
#include <cmath>

namespace greenhouse {

    namespace {
        constexpr double kTempTolerance = 2.5;
        constexpr double kHumidityTolerance = 7.0;
        constexpr double kLightTolerance = 100.0;
        constexpr double kFertilizerTolerance = 1.5;
    } // namespace

    Microclimate::Microclimate(double targetTemp,
        double targetHumidity,
        double targetLight,
        double targetFertilizer)
        : m_currentTemperature(targetTemp),
        m_targetTemperature(targetTemp),
        m_currentHumidity(targetHumidity),
        m_targetHumidity(targetHumidity),
        m_currentLight(targetLight),
        m_targetLight(targetLight),
        m_currentFertilizer(targetFertilizer),
        m_targetFertilizer(targetFertilizer) {
    }

    void Microclimate::UpdateReading(const std::string& parameter, double value) {
        if (parameter == "temperature") {
            m_currentTemperature = value;
        }
        else if (parameter == "humidity") {
            m_currentHumidity = value;
        }
        else if (parameter == "light") {
            m_currentLight = value;
        }
        else if (parameter == "fertilizer") {
            m_currentFertilizer = value;
        }
        else {
            throw GreenhouseException("Неизвестный параметр микроклимата: " + parameter);
        }
    }

    void Microclimate::SetTargetValues(double targetTemp,
        double targetHumidity,
        double targetLight,
        double targetFertilizer) {
        m_targetTemperature = targetTemp;
        m_targetHumidity = targetHumidity;
        m_targetLight = targetLight;
        m_targetFertilizer = targetFertilizer;
    }

    std::map<std::string, double> Microclimate::CalculateDeviations() const {
        return {
            {"temperature", m_currentTemperature - m_targetTemperature},
            {"humidity", m_currentHumidity - m_targetHumidity},
            {"light", m_currentLight - m_targetLight},
            {"fertilizer", m_currentFertilizer - m_targetFertilizer}
        };
    }

    bool Microclimate::IsWithinAcceptableRange() const noexcept {
        return std::abs(m_currentTemperature - m_targetTemperature) <= kTempTolerance &&
            std::abs(m_currentHumidity - m_targetHumidity) <= kHumidityTolerance &&
            std::abs(m_currentLight - m_targetLight) <= kLightTolerance &&
            std::abs(m_currentFertilizer - m_targetFertilizer) <= kFertilizerTolerance;
    }

} // namespace greenhouse
