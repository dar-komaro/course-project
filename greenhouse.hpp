#pragma once

#include "tariff.hpp" 
#include "sensor.hpp"
#include <string>
#include <string_view>
#include <array>
#include <functional>
#include <memory> 

namespace greenhouse {

	class Greenhouse {
	private:
		std::string m_title{ "Теплица" };
		double m_temperature{ 20.0 };
		std::array<std::unique_ptr<BaseSensor>, 4> m_sensors;
		int m_criticalBatteryThreshold{ 96 };
		// Поле std::function для хранения реакции системы на низкий заряд 
		std::function<void(const BaseSensor&)> m_alertHandler{
		[](const BaseSensor& s) {
			std::cout << "[Штатное уведомление] Датчик \"" << s.GetName()
					  << "\" требует внимания (заряд " << s.GetBattery() << "%).\n";
		}
		};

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

		// Смена реакции на лету другой лямбдой (Пункт 6)
		void SetAlertHandler(std::function<void(const BaseSensor&)> handler) {
			if (handler) {
				m_alertHandler = std::move(handler);
			}
		}
		// Метод с захватом [this] в лямбде внутри (Пункт 5)
		void CheckSensorsWithThisCapture() const;
	};

} // namespace greenhouse