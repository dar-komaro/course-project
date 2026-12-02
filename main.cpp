#include "tariff.hpp"
#include "sensor.hpp"
#include "greenhouse.hpp"
#include <iostream>
#include <memory>
#include <array>
#include <cstdlib>
#include "rubles.hpp"
#include "analytics.hpp"
#include "sensor_section.hpp"

int main(){
    auto sharedTariff = std::make_shared<greenhouse::Tariff>("Тариф1", 1.25);

    std::cout << "\nДемонстрация перегрузки методов\n";
    greenhouse::Greenhouse gh("Теплица №1", sharedTariff);

    // Передаём строку 
    if (const auto* f = gh.FindSensor("Датчик Освещенности L1")) {
        std::cout << "Найдено по имени: " << f->PrintInfo() << "\n";
    }

    // Передаём число 
    if (const auto* f2 = gh.FindSensor(2)) {
        std::cout << "Найдено по инв. номеру: " << f2->PrintInfo() << "\n";
    }

    std::cout << "\nДемонстрация перегрузки операторов и friend operator<<\n";
    {
        const greenhouse::Rubles baseTariff{ 15, 50 }; // 15 руб. 50 коп. за замер
        const greenhouse::Rubles serviceFee{ 100 };    // 100 руб. за обслуживание

        greenhouse::Rubles total = baseTariff * 4 + serviceFee; // 4 * baseTariff работает
        total += greenhouse::Rubles{ 0, 50 };

        std::cout << "Итоговая стоимость обслуживания: " << total << "\n";
        std::cout << std::boolalpha;
        std::cout << "Тариф меньше платы за сервис:    " << (baseTariff < serviceFee) << "\n";
        std::cout << "Итого равно 162,50 руб.:         " << (total == greenhouse::Rubles{ 162, 50 }) << "\n";

        // Проверка operator<< и operator== для иерархии датчиков
        greenhouse::TemperatureSensor t1("Датчик А", sharedTariff, 22.0);
        greenhouse::LightSensor l1("Датчик Б", sharedTariff, 5000.0);
        const greenhouse::BaseSensor& baseRef1 = t1;
        const greenhouse::BaseSensor& baseRef2 = l1;

        // Выводим через ссылку на абстрактный класс — сработает виртуальный PrintInfo() реальных классов
        std::cout << "Вывод (Темп): " << baseRef1 << "\n";
        std::cout << "Вывод (Свет): " << baseRef2 << "\n";
        std::cout << "baseRef1 == baseRef2 (по инв. номеру): " << (baseRef1 == baseRef2) << "\n";
    }

    std::cout << "\nДемонстрация шаблонной функции с концептом Numeric\n";
    {
        // целые числа: 3 из 4 
        std::cout << "Активно датчиков: " << greenhouse::CalculatePercent(3, 4) << "%\n";

        // дробные числа: свет 4500.0 из 6000.0 лк
        std::cout << "Уровень освещённости от цели: " << greenhouse::CalculatePercent(4500.0, 6000.0) << "%\n";
    }

    std::cout << "\nДемонстрация шаблонного класса SensorSection<T>\n";
    {
        // Инстанцирование -специализированная секция только для температурных датчиков
        greenhouse::SensorSection<greenhouse::TemperatureSensor> tempSection("Климат-зона А");
        tempSection.Add(std::make_unique<greenhouse::TemperatureSensor>("Т1", sharedTariff, 23.0));
        tempSection.Add(std::make_unique<greenhouse::TemperatureSensor>("Т2", sharedTariff, 25.5));

        // Вызываем специфичный метод TemperatureSensor напрямую без dynamic_cast
        std::cout << "Целевая температура первого датчика: " << tempSection[0].GetTargetTemperature() << " °C\n";
        tempSection.InspectAll();

        // Инстанцирование - общая секция для любых наследников BaseSensor
        greenhouse::SensorSection<greenhouse::BaseSensor> mainSection("Главный зал");
        mainSection.Add(std::make_unique<greenhouse::LightSensor>("Свет-Главный", sharedTariff, 5500.0));

        // Вызов шаблонного метода TakeAll<TemperatureSensor>: переносим датчики из tempSection в mainSection
        mainSection.TakeAll(tempSection);
        std::cout << "После переноса: в главном зале = " << mainSection.Size()
            << " датчиков, в термо-секции = " << tempSection.Size() << "\n";
        mainSection.InspectAll();
    }
}
