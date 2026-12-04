#pragma once

#include "tariff.hpp" 
#include "sensor.hpp"
#include <string>
#include <string_view>
#include <array>
#include <memory> 

namespace greenhouse {

	class Greenhouse {
	private:
		std::string m_title{ "Теплица" };
		double m_temperature{ 20.0 };
		std::array<std::unique_ptr<BaseSensor>, 4> m_sensors;


	public:
		Greenhouse() = default;
		Greenhouse(std::string_view title, std::weak_ptr<Tariff> tariff);
		~Greenhouse() noexcept;

		void FullInspection();
		void PrintStatus() const;

		// Геттер
		BaseSensor& GetSensor(size_t index) { return *m_sensors[index]; }
		// Перегрузка поиск датчика по названию
		[[nodiscard]] const BaseSensor* FindSensor(std::string_view name) const;

		// Перегрузка поиск датчика по инвентарному номеру
		[[nodiscard]] const BaseSensor* FindSensor(int inventoryNumber) const;

	};

} // namespace greenhouse