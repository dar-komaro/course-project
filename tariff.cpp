#include "Tariff.hpp"
#include "Exceptions.hpp"

namespace greenhouse {

    Tariff::Tariff(double sensorPollPrice,
        double waterPricePerLiter,
        double electricityPricePerKwh,
        double fertilizerPricePerKg)
        : m_sensorPollPrice(sensorPollPrice),
        m_waterPricePerLiter(waterPricePerLiter),
        m_electricityPricePerKwh(electricityPricePerKwh),
        m_fertilizerPricePerKg(fertilizerPricePerKg) {
        if (sensorPollPrice < 0.0 || waterPricePerLiter < 0.0 ||
            electricityPricePerKwh < 0.0 || fertilizerPricePerKg < 0.0) {
            throw GreenhouseException("Ставки тарифа не могут быть отрицательными.");
        }
    }

    double Tariff::CalculatePollCost() const noexcept {
        return m_sensorPollPrice;
    }

    double Tariff::CalculateWorkCost(double waterLiters,
        double energyKwh,
        double fertilizerKg) const noexcept {
        return (waterLiters * m_waterPricePerLiter) +
            (energyKwh * m_electricityPricePerKwh) +
            (fertilizerKg * m_fertilizerPricePerKg);
    }

} // namespace greenhouse
