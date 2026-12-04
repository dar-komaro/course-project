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
#include <algorithm>
#include <iterator>
#include <list>
#include <map>
#include <ranges>
#include <span>
#include <vector>
#include <variant>


int main(){
    auto sharedTariff = std::make_shared<greenhouse::Tariff>("Тариф1", 1.25);

    std::cout << "\nКонтейнеры (array, vector, list, map, span) и Алгоритмы STL\n";
    {
        // 1. std::array — фиксированный набор тарифов для 3 климатических зон теплицы
        const std::array<greenhouse::Rubles, 3> zoneTariffs{
            greenhouse::Rubles{ 10, 0 },
            greenhouse::Rubles{ 15, 50 },
            greenhouse::Rubles{ 20, 0 }
        };

        // 2. std::vector — динамический фонд датчиков теплицы
        std::vector<std::unique_ptr<greenhouse::BaseSensor>> sensorPool;
        sensorPool.push_back(std::make_unique<greenhouse::TemperatureSensor>("Термо-Юг", sharedTariff, 24.0));
        sensorPool.push_back(std::make_unique<greenhouse::HumiditySensor>("Влага-Центр", sharedTariff, 65.0));
        sensorPool.push_back(std::make_unique<greenhouse::LightSensor>("Свет-Восток", sharedTariff, 5500.0));
        sensorPool.push_back(std::make_unique<greenhouse::FertilizerSensor>("Удобрения-Запад", sharedTariff, 60.0));
        sensorPool.push_back(std::make_unique<greenhouse::TemperatureSensor>("Термо-Резерв", sharedTariff, 22.0));

        // Имитируем разный износ батарей у датчиков
        sensorPool[0]->TakeMeasurement(); // заряд 95%
        sensorPool[2]->TakeMeasurement();
        sensorPool[2]->TakeMeasurement();
        sensorPool[2]->TakeMeasurement(); // заряд 85%
        sensorPool[4]->SetStrategy(std::make_unique<greenhouse::EcoMode>());
        sensorPool[4]->TakeMeasurement(); // заряд 99%

        // std::min_element и std::max_element (поиск датчиков с мин/макс зарядом)
        auto byBattery = [](const auto& a, const auto& b) {
            return a->GetBattery() < b->GetBattery();
            };
        auto minIt = std::ranges::min_element(sensorPool, byBattery);
        auto maxIt = std::ranges::max_element(sensorPool, byBattery);
        std::cout << "\nМин. заряд:  " << (*minIt)->GetName() << " (" << (*minIt)->GetBattery() << "%)\n";
        std::cout << "Макс. заряд: " << (*maxIt)->GetName() << " (" << (*maxIt)->GetBattery() << "%)\n";

        //std::find_if (поиск первого датчика, название которого начинается с "Свет")
        auto foundSensor = std::ranges::find_if(sensorPool, [](const auto& s) {
            return s->GetName().starts_with("Свет");
            });
        if (foundSensor != sensorPool.end()) {
            std::cout << "Найдено через find_if: " << **foundSensor << "\n";
        }

        // std::any_of (проверка, есть ли датчики с зарядом ниже 90%)
        bool hasLowBattery = std::ranges::any_of(sensorPool, [](const auto& s) {
            return s->GetBattery() < 90;
            });
        std::cout << std::boolalpha << "Есть датчики с зарядом < 90%: " << hasLowBattery << "\n";

        // std::sort (сортировка фонда датчиков по возрастанию заряда батареи)
        std::ranges::sort(sensorPool, byBattery);
        std::cout << "\nФонд датчиков после std::sort (по заряду):\n";
        for (const auto& s : sensorPool) {
            std::cout << "  * " << s->GetName() << " — " << s->GetBattery() << "%\n";
        }

        // std::copy и std::copy_if
        // (unique_ptr не копируется, поэтому для выборки без передачи владения копируем сырые указатели)
        std::vector<const greenhouse::BaseSensor*> allPointers;
        std::ranges::transform(sensorPool, std::back_inserter(allPointers), [](const auto& s) {
            return s.get();
            });

        std::vector<const greenhouse::BaseSensor*> backupPointers;
        std::ranges::copy(allPointers, std::back_inserter(backupPointers)); // std::copy

        std::vector<const greenhouse::BaseSensor*> needAttention;
        std::ranges::copy_if(allPointers, std::back_inserter(needAttention), [](const auto* s) {
            return s->GetBattery() < 98; // std::copy_if: датчики с зарядом ниже 98%
            });
        std::cout << "Скопировано датчиков с зарядом < 98% (copy_if): " << needAttention.size() << " шт.\n";

        // std::transform (преобразуем заряд каждого датчика в стоимость его подзарядки)
        std::vector<greenhouse::Rubles> rechargeCosts;
        std::ranges::transform(sensorPool, std::back_inserter(rechargeCosts), [](const auto& s) {
            int missingPercent = 100 - s->GetBattery();
            return greenhouse::Rubles{ 2, 0 } *missingPercent; // 2 руб. за каждый 1% заряда
            });

        // std::span (одна функция работает и с std::array, и с std::vector)
        std::cout << "Сумма базовых тарифов зон (std::array + span): " << greenhouse::CalculateTotalCost(zoneTariffs) << "\n";
        std::cout << "Общая стоимость дозарядки фонда (vector + span): " << greenhouse::CalculateTotalCost(rechargeCosts) << "\n";

        // ленивые представления std::views::filter и std::views::transform
        auto isFresh = [](const auto& s) { return s->GetBattery() >= 95; };
        auto getName = [](const auto& s) { return s->GetName(); };

        auto freshSensorNames = sensorPool
            | std::views::filter(isFresh)
            | std::views::transform(getName);

        std::cout << "Датчики с зарядом >= 95% (std::views): ";
        for (std::string_view name : freshSensorNames) {
            std::cout << "[" << name << "] ";
        }
        std::cout << "\n";

        //std::remove_if + erase (удаляем из фонда резервный датчик)
        auto removedRange = std::ranges::remove_if(sensorPool, [](const auto& s) {
            return s->GetName() == "Термо-Резерв";
            });
        sensorPool.erase(removedRange.begin(), removedRange.end());
        std::cout << "Размер фонда после remove_if + erase: " << sensorPool.size() << " шт.\n";

        // std::list +  std::find (очередь на плановую калибровку)
        std::list<std::string> calibrationQueue{ "Термо-Юг", "Свет-Восток", "Удобрения-Запад" };
        calibrationQueue.push_back("Влага-Центр");

        auto pos = std::ranges::find(calibrationQueue, std::string{ "Свет-Восток" });
        if (pos != calibrationQueue.end()) {
            calibrationQueue.erase(pos); // Быстрое удаление из середины списка без сдвига остальных элементов
        }
        std::cout << "Осталось в очереди калибровки (std::list): " << calibrationQueue.size() << " шт.\n";

        // std::map — справочник расходов по зонам (ключи автоматически отсортированы по алфавиту)
        std::map<std::string, greenhouse::Rubles> zoneExpenses{
            { "Зона Юг", greenhouse::Rubles{ 120, 0 } },
            { "Зона Восток", greenhouse::Rubles{ 85, 50 } }
        };
        zoneExpenses["Зона Запад"] += greenhouse::Rubles{ 45, 0 };

        std::cout << "Справочник расходов по зонам (std::map):\n";
        for (const auto& [zone, sum] : zoneExpenses) {
            std::cout << "  * " << zone << ": " << sum << "\n";
        }
    }
    std::cout << "\nstd::variant + std::visit (команды управления теплицей)\n";
    {
        struct WateringCmd {
            std::string zone;
            double liters;
        };
        struct LightingCmd {
            int powerPercent;
        };
        struct AlertNotice {
            std::string message;
        };

        using GreenhouseAction = std::variant<WateringCmd, LightingCmd, AlertNotice>;

        std::vector<GreenhouseAction> actions{
            WateringCmd{ "Зона рассады", 12.5 },
            LightingCmd{ 80 },
            AlertNotice{ "Повышенная влажность в секторе Б" }
        };

        // Шаблон Overloaded для объединения лямбд в std::visit
        auto overloaded = []<typename... Ts>(Ts... ts) {
            struct Result : Ts... { using Ts::operator()...; };
            return Result{ ts... };
        };

        for (const auto& action : actions) {
            std::visit(overloaded(
                [](const WateringCmd& w) {
                    std::cout << "[Полив] Зона: " << w.zone << ", объём: " << w.liters << " л.\n";
                },
                [](const LightingCmd& l) {
                    std::cout << "[Освещение] Мощность ламп установлена на " << l.powerPercent << "%.\n";
                },
                [](const AlertNotice& a) {
                    std::cout << "[Тревога] " << a.message << "\n";
                }
            ), action);
        }
    }

    std::cout << "\n Захват переменных ([val], [&ref], [this]) и std::function в поле\n";
    {
        std::vector<int> batteryLevels{ 95, 80, 60, 45 };
        int threshold = 90;

        // Захват по значению [threshold] — запоминает копию числа 90
        auto countByValue = [threshold](const std::vector<int>& v) {
            return std::ranges::count_if(v, [threshold](int b) { return b < threshold; });
            };

        // Захват по ссылке [&threshold] — смотрит на живую переменную
        auto countByRef = [&threshold](const std::vector<int>& v) {
            return std::ranges::count_if(v, [&threshold](int b) { return b < threshold; });
            };

        // Меняем переменную ПОСЛЕ создания обеих лямбд!
        threshold = 70;

        std::cout << "Захват по значению [threshold] (помнит 90): " << countByValue(batteryLevels) << " шт.\n"; // 3
        std::cout << "Захват по ссылке [&threshold]  (видит 70):  " << countByRef(batteryLevels) << " шт.\n";   // 2

        // Демонстрация захвата [this] и замены поведения в поле std::function
        greenhouse::Greenhouse gh("Теплица-Автомат", sharedTariff);
        gh.FullInspection(); // Заряд у всех датчиков упал до 95% (< порога 96%)

        std::cout << "Проверка с поведением по умолчанию:\n";
        gh.CheckSensorsWithThisCapture();

        // Меняем поведение в поле std::function на новую лямбду (аварийный режим)
        gh.SetAlertHandler([](const greenhouse::BaseSensor& s) {
            std::cout << "[АВАРИЙНЫЙ ПРОТОКОЛ] Срочно зарядить \"" << s.GetName()
                << "\"! Текущий заряд: " << s.GetBattery() << "%\n";
            });

        std::cout << "Проверка после смены лямбды в std::function:\n";
        gh.CheckSensorsWithThisCapture();
    }

    std::cout << "\n Обобщённая лямбда (auto) для разных контейнеров\n";
    {
        auto printContainer = [](std::string_view label, const auto& container) {
            std::cout << label << ": ";
            for (const auto& item : container) {
                std::cout << "[" << item << "] ";
            }
            std::cout << "\n";
            };

        std::vector<int> vec{ 10, 20, 30 };
        std::list<std::string> lst{ "Темп", "Свет", "Влага" };

        printContainer("Вывод std::vector<int>", vec);
        printContainer("Вывод std::list<string>", lst);
    }


}
