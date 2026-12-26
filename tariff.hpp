#pragma once

namespace greenhouse {

    class Tariff {
    public:
        Tariff(double sensorPollPrice,
            double waterPricePerLiter,
            double electricityPricePerKwh,
            double fertilizerPricePerKg);

        [[nodiscard]] double CalculatePollCost() const noexcept;
        [[nodiscard]] double CalculateWorkCost(double waterLiters,
            double energyKwh,
            double fertilizerKg) const noexcept;

        [[nodiscard]] double GetSensorPollPrice() const noexcept { return m_sensorPollPrice; }
        [[nodiscard]] double GetWaterPricePerLiter() const noexcept { return m_waterPricePerLiter; }
        [[nodiscard]] double GetElectricityPricePerKwh() const noexcept { return m_electricityPricePerKwh; }
        [[nodiscard]] double GetFertilizerPricePerKg() const noexcept { return m_fertilizerPricePerKg; }

    private:
        double m_sensorPollPrice;
        double m_waterPricePerLiter;
        double m_electricityPricePerKwh;
        double m_fertilizerPricePerKg;
    };

} // namespace greenhouse
