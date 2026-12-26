#include "Exceptions.hpp"
#include "Greenhouse.hpp"
#include <cctype>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

    constexpr double kPollPrice = 2.5;
    constexpr double kWaterPrice = 0.4;
    constexpr double kElectricityPrice = 5.2;
    constexpr double kFertilizerPrice = 45.0;

    constexpr int kMenuExit = 0;
    constexpr int kMenuStatus = 1;
    constexpr int kMenuRunCycle = 2;
    constexpr int kMenuPlantCrop = 3;
    constexpr int kMenuSetTargetClimate = 4;
    constexpr int kMenuCollectHarvest = 5;
    constexpr int kMenuRemovePlant = 6;
    constexpr int kMenuService = 7;
    constexpr int kMenuToggleSensorMode = 8;
    constexpr int kMenuManualActuator = 9;
    constexpr int kMenuViewLog = 10;
    constexpr int kMenuResetState = 11;

    constexpr int kActuatorWateringCode = 1;
    constexpr int kActuatorHeatingCode = 2;
    constexpr int kActuatorCoolingCode = 3;
    constexpr int kActuatorLightingCode = 4;
    constexpr int kActuatorFertilizerCode = 5;

    constexpr int kSensorModeSingle = 1;
    constexpr int kSensorModeAllEco = 2;
    constexpr int kSensorModeAllStandard = 3;

    constexpr int kLogFilterAll = 1;
    constexpr int kLogFilterCritical = 2;

    constexpr std::size_t kDateLength = 10;
    constexpr std::size_t kFirstDotPos = 2;
    constexpr std::size_t kSecondDotPos = 5;
    constexpr std::size_t kDayPos = 0;
    constexpr std::size_t kDayLen = 2;
    constexpr std::size_t kMonthPos = 3;
    constexpr std::size_t kMonthLen = 2;
    constexpr std::size_t kYearPos = 6;
    constexpr std::size_t kYearLen = 4;

    constexpr int kMinYear = 2000;
    constexpr int kMaxYear = 2100;
    constexpr int kMinMonth = 1;
    constexpr int kMaxMonth = 12;
    constexpr int kMinDay = 1;

    constexpr int kFebMonth = 2;
    constexpr int kAprMonth = 4;
    constexpr int kJunMonth = 6;
    constexpr int kSepMonth = 9;
    constexpr int kNovMonth = 11;

    constexpr int kDaysInShortMonth = 30;
    constexpr int kDaysInLongMonth = 31;
    constexpr int kDaysInFebCommon = 28;
    constexpr int kDaysInFebLeap = 29;

    constexpr int kLeapDiv4 = 4;
    constexpr int kLeapDiv100 = 100;
    constexpr int kLeapDiv400 = 400;

    void ClearInput() {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    bool IsValidDate(const std::string& date) {
        if (date.size() != kDateLength) {
            return false;
        }
        if (date[kFirstDotPos] != '.' || date[kSecondDotPos] != '.') {
            return false;
        }

        for (std::size_t i = 0; i < kDateLength; ++i) {
            if (i == kFirstDotPos || i == kSecondDotPos) {
                continue;
            }
            if (!std::isdigit(static_cast<unsigned char>(date[i]))) {
                return false;
            }
        }

        const int day = std::stoi(date.substr(kDayPos, kDayLen));
        const int month = std::stoi(date.substr(kMonthPos, kMonthLen));
        const int year = std::stoi(date.substr(kYearPos, kYearLen));

        if (year < kMinYear || year > kMaxYear || month < kMinMonth || month > kMaxMonth) {
            return false;
        }

        int maxDays = kDaysInLongMonth;
        if (month == kAprMonth || month == kJunMonth || month == kSepMonth || month == kNovMonth) {
            maxDays = kDaysInShortMonth;
        }
        else if (month == kFebMonth) {
            const bool isLeap = (year % kLeapDiv4 == 0 && year % kLeapDiv100 != 0) || (year % kLeapDiv400 == 0);
            maxDays = isLeap ? kDaysInFebLeap : kDaysInFebCommon;
        }

        return day >= kMinDay && day <= maxDays;
    }

    std::string ReadLineUtf8() {
#ifdef _WIN32
        HANDLE hInput = GetStdHandle(STD_INPUT_HANDLE);
        DWORD mode = 0;
        if (GetConsoleMode(hInput, &mode)) {
            constexpr DWORD kBufferSize = 256;
            constexpr DWORD kIndexOffset = 1;
            std::wstring wideBuffer(kBufferSize, L'\0');
            DWORD charsRead = 0;
            if (ReadConsoleW(hInput, wideBuffer.data(), kBufferSize - kIndexOffset, &charsRead, nullptr)) {
                while (charsRead > 0 &&
                    (wideBuffer[charsRead - kIndexOffset] == L'\r' ||
                        wideBuffer[charsRead - kIndexOffset] == L'\n')) {
                    --charsRead;
                }
                wideBuffer.resize(charsRead);
                if (wideBuffer.empty()) {
                    return {};
                }
                const int utf8Size = WideCharToMultiByte(
                    CP_UTF8, 0, wideBuffer.data(), static_cast<int>(wideBuffer.size()),
                    nullptr, 0, nullptr, nullptr);
                std::string utf8Result(static_cast<std::size_t>(utf8Size), '\0');
                WideCharToMultiByte(
                    CP_UTF8, 0, wideBuffer.data(), static_cast<int>(wideBuffer.size()),
                    utf8Result.data(), utf8Size, nullptr, nullptr);
                return utf8Result;
            }
        }
#endif
        std::string line;
        std::getline(std::cin, line);
        return line;
    }

    void PrintMenu() {
        std::cout << "\n======================================================\n"
            << "   АВТОМАТИЗИРОВАННАЯ ТЕПЛИЦА: ПАНЕЛЬ АГРОНОМА\n"
            << "======================================================\n"
            << "1. Показать состояние теплицы\n"
            << "2. Провести цикл контроля (1 опрос; 2 опроса = 1 день)\n"
            << "3. Высадить новую культуру (слотов: 4)\n"
            << "4. Задать целевые параметры микроклимата\n"
            << "5. Собрать урожай (по коду растения)\n"
            << "6. Убрать перезревшее / увядшее растение (освободить слот)\n"
            << "7. Обслужить оборудование и пополнить запасы\n"
            << "8. Переключить режим работы датчиков (Обычный <-> Экономный)\n"
            << "9. Принудительно запустить исполнительную систему\n"
            << "10. Посмотреть журнал событий\n"
            << "11. Сбросить сохранение (начать новую теплицу)\n"
            << "0. Сохранить и выйти\n"
            << "Выберите действие: ";
    }

    void PrintStatus(const greenhouse::Greenhouse& gh) {
        const auto& climate = gh.GetMicroclimate();
        const auto& res = gh.GetConsumables();

        std::cout << std::fixed << std::setprecision(1);
        std::cout << "\n--- ТЕПЛИЦА «" << gh.GetName() << "» (День: "
            << gh.GetCurrentDay() << ", проведено опросов: "
            << gh.GetCurrentCycle() << ") ---\n";

        std::cout << "[Микроклимат (Текущее / Целевое)]\n"
            << "  Температура:  " << climate.GetCurrentTemperature() << " / "
            << climate.GetTargetTemperature() << " °C\n"
            << "  Влажность:    " << climate.GetCurrentHumidity() << " / "
            << climate.GetTargetHumidity() << " %\n"
            << "  Освещённость: " << climate.GetCurrentLight() << " / "
            << climate.GetTargetLight() << " лк\n"
            << "  Удобрения:    " << climate.GetCurrentFertilizer() << " / "
            << climate.GetTargetFertilizer() << " %\n";

        std::cout << "\n[Ресурсы и учёт затрат]\n"
            << "  Вода в баке:  " << res.GetWaterLevel() << " / "
            << res.GetTankCapacity() << " л\n"
            << "  Удобрения:    " << res.GetFertilizerLevel() << " кг\n"
            << std::setprecision(2)
            << "  Накопленные расходы: " << res.GetTotalExpenses() << " руб.\n"
            << std::setprecision(1);

        std::cout << "\n[Датчики]\n";
        for (const auto& s : gh.GetSensors()) {
            std::cout << "  #" << s->GetInventoryId() << " | " << s->GetName()
                << " | Заряд: " << s->GetBatteryLevel() << "%"
                << " | Режим: " << s->GetCurrentModeName() << "\n";
        }

        std::cout << "\n[Посадочные слоты (" << gh.GetPlants().size() << " / "
            << greenhouse::Greenhouse::kMaxPlantSlots << ")]\n";
        if (gh.GetPlants().empty()) {
            std::cout << "  Слоты пусты.\n";
        }
        else {
            for (const auto& p : gh.GetPlants()) {
                std::cout << "  Код #" << p->GetId() << " | " << p->GetCropName()
                    << " | Фаза: " << greenhouse::GrowthPhaseToString(p->GetPhase())
                    << " | Здоровье: " << p->GetHealthIndex() << "%"
                    << " | Срок: " << p->GetGrowthDaysToHarvest() << " дн."
                    << std::setprecision(2)
                    << " | Себестоимость: " << p->GetAccumulatedCost() << " руб."
                    << (p->CanBeRemoved() ? " [Требует уборки]" : "")
                    << "\n"
                    << std::setprecision(1);
            }
        }
    }

} // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    try {
        const greenhouse::Tariff tariff(kPollPrice, kWaterPrice, kElectricityPrice, kFertilizerPrice);
        greenhouse::Greenhouse gh("Алтай-Агро №1", tariff);

        if (gh.LoadState()) {
            std::cout << "[Система]: Предыдущее состояние теплицы успешно загружено!\n";
        }
        else {
            std::cout << "[Система]: Создана новая теплица.\n";
        }

        while (true) {
            PrintMenu();
            int choice = kMenuExit;
            if (!(std::cin >> choice)) {
                ClearInput();
                std::cout << "Ошибка ввода. Введите номер пункта меню.\n";
                continue;
            }

            if (choice == kMenuExit) {
                gh.SaveState();
                std::cout << "Состояние сохранено. Завершение работы системы.\n";
                break;
            }

            try {
                switch (choice) {
                case kMenuStatus:
                    PrintStatus(gh);
                    break;

                case kMenuRunCycle:
                    gh.RunControlCycle();
                    gh.SaveState();
                    std::cout << "Опрос #" << gh.GetCurrentCycle()
                        << " выполнен (текущий день: " << gh.GetCurrentDay() << ").\n";
                    break;

                case kMenuPlantCrop: {
                    const bool wasEmpty = gh.GetPlants().empty();
                    if (!wasEmpty) {
                        const auto& climate = gh.GetMicroclimate();
                        std::cout << "\nВнимание! В теплице уже растут культуры. Текущий целевой микроклимат:\n"
                            << "  T: " << climate.GetTargetTemperature() << "°C, "
                            << "Влажн: " << climate.GetTargetHumidity() << "%, "
                            << "Свет: " << climate.GetTargetLight() << " лк, "
                            << "Удобр: " << climate.GetTargetFertilizer() << "%\n";
                    }
                    std::cout << "Введите название высаживаемой культуры: ";
                    ClearInput();
                    const std::string cropName = ReadLineUtf8();
                    std::cout << "Введите срок созревания в днях (не менее 2, например 3): ";
                    int growthDays = 0;
                    if (!(std::cin >> growthDays)) {
                        ClearInput();
                        throw greenhouse::GreenhouseException("Некорректный срок созревания.");
                    }
                    greenhouse::ClimatePreferences prefs{};
                    std::cout << "Задайте нужную температуру для культуры (°C): ";
                    if (!(std::cin >> prefs.temperature)) {
                        ClearInput();
                        throw greenhouse::GreenhouseException("Некорректная температура.");
                    }
                    std::cout << "Задайте нужную влажность почвы (%): ";
                    if (!(std::cin >> prefs.humidity)) {
                        ClearInput();
                        throw greenhouse::GreenhouseException("Некорректная влажность.");
                    }
                    std::cout << "Задайте нужную освещённость (лк): ";
                    if (!(std::cin >> prefs.light)) {
                        ClearInput();
                        throw greenhouse::GreenhouseException("Некорректная освещённость.");
                    }
                    std::cout << "Задайте нужный уровень удобрений (%): ";
                    if (!(std::cin >> prefs.fertilizer)) {
                        ClearInput();
                        throw greenhouse::GreenhouseException("Некорректный уровень удобрений.");
                    }
                    gh.PlantCrop(cropName, growthDays, prefs);
                    gh.SaveState();
                    std::cout << "Культура «" << cropName << "» успешно высажена!\n";
                    if (wasEmpty) {
                        std::cout << "Параметры микроклимата теплицы автоматически настроены под эту культуру.\n";
                    }
                    break;
                }
                case kMenuSetTargetClimate: {
                    const auto& climate = gh.GetMicroclimate();
                    std::cout << "\nТекущие целевые параметры: T=" << climate.GetTargetTemperature()
                        << "°C, Влажн=" << climate.GetTargetHumidity()
                        << "%, Свет=" << climate.GetTargetLight()
                        << " лк, Удобр=" << climate.GetTargetFertilizer() << "%\n";
                    double temp = 0.0;
                    double humidity = 0.0;
                    double light = 0.0;
                    double fertilizer = 0.0;
                    std::cout << "Введите новую целевую температуру (°C): ";
                    if (!(std::cin >> temp)) {
                        ClearInput();
                        throw greenhouse::GreenhouseException("Некорректная температура.");
                    }
                    std::cout << "Введите новую целевую влажность (%): ";
                    if (!(std::cin >> humidity)) {
                        ClearInput();
                        throw greenhouse::GreenhouseException("Некорректная влажность.");
                    }
                    std::cout << "Введите новую целевую освещённость (лк): ";
                    if (!(std::cin >> light)) {
                        ClearInput();
                        throw greenhouse::GreenhouseException("Некорректная освещённость.");
                    }
                    std::cout << "Введите новый целевой уровень удобрений (%): ";
                    if (!(std::cin >> fertilizer)) {
                        ClearInput();
                        throw greenhouse::GreenhouseException("Некорректный уровень удобрений.");
                    }
                    gh.SetTargetMicroclimate(temp, humidity, light, fertilizer);
                    gh.SaveState();
                    std::cout << "Целевые параметры микроклимата успешно обновлены!\n";
                    break;
                }
                case kMenuCollectHarvest: {
                    if (gh.GetPlants().empty()) {
                        throw greenhouse::GreenhouseException("В теплице пока нет высаженных растений.");
                    }
                    std::cout << "\n[Растения в теплице]\n";
                    for (const auto& p : gh.GetPlants()) {
                        std::cout << "  Код #" << p->GetId() << " — " << p->GetCropName()
                            << " | Статус: " << greenhouse::GrowthPhaseToString(p->GetPhase())
                            << (p->IsReadyForHarvest() ? " [Готово к сбору]" : " [Не готово]")
                            << "\n";
                    }
                    std::cout << "Введите код растения для сбора: ";
                    int plantId = 0;
                    if (!(std::cin >> plantId)) {
                        ClearInput();
                        throw greenhouse::GreenhouseException("Некорректный код растения.");
                    }
                    std::cout << "Введите дату сбора в формате ДД.ММ.ГГГГ (например, 22.12.2026): ";
                    ClearInput();
                    const std::string date = ReadLineUtf8();
                    if (!IsValidDate(date)) {
                        throw greenhouse::GreenhouseException(
                            "Некорректная дата. Используйте реальную дату в формате ДД.ММ.ГГГГ.");
                    }
                    std::cout << "Введите массу собранного урожая (кг): ";
                    double weightKg = 0.0;
                    if (!(std::cin >> weightKg) || weightKg <= 0.0) {
                        ClearInput();
                        throw greenhouse::GreenhouseException("Масса урожая должна быть больше нуля.");
                    }
                    std::cout << "Введите рыночную цену продажи за 1 кг (руб.): ";
                    double marketPricePerKg = 0.0;
                    if (!(std::cin >> marketPricePerKg) || marketPricePerKg <= 0.0) {
                        ClearInput();
                        throw greenhouse::GreenhouseException("Цена за 1 кг должна быть больше нуля.");
                    }
                    const auto harvest = gh.CollectHarvest(plantId, date, weightKg);
                    gh.SaveState();
                    std::cout << std::fixed << std::setprecision(2)
                        << "\n--- УРОЖАЙ СОБРАН ---\n"
                        << "  Дата:              " << harvest.GetHarvestDate() << "\n"
                        << "  Сортность:         " << harvest.GetGrade() << "\n"
                        << "  Масса:             " << harvest.GetWeightKg() << " кг\n"
                        << "  Цена за 1 кг:      " << marketPricePerKg << " руб.\n"
                        << "  Себестоимость:     " << harvest.GetTotalCost() << " руб.\n"
                        << "  Расчётная прибыль: "
                        << harvest.CalculateProfit(marketPricePerKg) << " руб.\n"
                        << "  Посадочный слот освобождён.\n";

                    break;
                }
                case kMenuRemovePlant: {
                    if (gh.GetPlants().empty()) {
                        throw greenhouse::GreenhouseException("В теплице пока нет высаженных растений.");
                    }
                    std::cout << "\n[Растения в теплице]\n";
                    for (const auto& p : gh.GetPlants()) {
                        std::cout << "  Код #" << p->GetId() << " — " << p->GetCropName()
                            << " | Статус: " << greenhouse::GrowthPhaseToString(p->GetPhase())
                            << (p->CanBeRemoved() ? " [Можно убрать]" : " [Ещё растёт]")
                            << "\n";
                    }
                    std::cout << "Введите код растения для уборки: ";
                    int plantId = 0;
                    if (!(std::cin >> plantId)) {
                        ClearInput();
                        throw greenhouse::GreenhouseException("Некорректный код растения.");
                    }
                    gh.RemovePlant(plantId);
                    gh.SaveState();
                    std::cout << "Растение убрано, посадочный слот освобождён!\n";
                    break;
                }
                case kMenuService: {
                    const auto& res = gh.GetConsumables();
                    std::cout << std::fixed << std::setprecision(1)
                        << "\n[Текущие запасы перед обслуживанием]\n"
                        << "  Вода в баке: " << res.GetWaterLevel() << " / "
                        << res.GetTankCapacity() << " л\n"
                        << "  Удобрения:   " << res.GetFertilizerLevel() << " кг\n";
                    std::cout << "Сколько литров воды долить в бак (0 — не доливать)? ";
                    double water = 0.0;
                    if (!(std::cin >> water) || water < 0.0) {
                        ClearInput();
                        throw greenhouse::GreenhouseException("Объём воды должен быть неотрицательным числом.");
                    }
                    std::cout << "Сколько кг удобрений добавить в дозатор (0 — не добавлять)? ";
                    double fert = 0.0;
                    if (!(std::cin >> fert) || fert < 0.0) {
                        ClearInput();
                        throw greenhouse::GreenhouseException("Масса удобрений должна быть неотрицательным числом.");
                    }
                    gh.ServiceEquipment(water, fert);
                    gh.SaveState();
                    std::cout << "Обслуживание завершено: батареи 100%, все датчики переведены в Обычный режим, запасы пополнены.\n";
                    break;
                }
                case kMenuToggleSensorMode: {
                    std::cout << "\n[Текущие режимы датчиков]\n";
                    for (const auto& s : gh.GetSensors()) {
                        std::cout << "  #" << s->GetInventoryId() << " — " << s->GetName()
                            << " [" << s->GetCurrentModeName() << "]\n";
                    }
                    std::cout << "\nВыберите действие:\n"
                        << "  " << kSensorModeSingle << " — переключить один датчик по номеру\n"
                        << "  " << kSensorModeAllEco << " — перевести ВСЕ датчики в Экономный режим\n"
                        << "  " << kSensorModeAllStandard << " — перевести ВСЕ датчики в Обычный режим\n"
                        << "Ваш выбор: ";
                    int modeChoice = 0;
                    if (!(std::cin >> modeChoice)) {
                        ClearInput();
                        throw greenhouse::GreenhouseException("Некорректный выбор режима.");
                    }
                    if (modeChoice == kSensorModeSingle) {
                        std::cout << "Введите инвентарный номер датчика: ";
                        int sensorId = 0;
                        if (!(std::cin >> sensorId)) {
                            ClearInput();
                            throw greenhouse::GreenhouseException("Некорректный номер датчика.");
                        }
                        gh.ToggleSensorMode(sensorId);
                        std::cout << "Режим выбранного датчика переключён.\n";
                    }
                    else if (modeChoice == kSensorModeAllEco) {
                        gh.SetAllSensorsMode(true);
                        std::cout << "Все датчики переведены в Экономный режим.\n";
                    }
                    else if (modeChoice == kSensorModeAllStandard) {
                        gh.SetAllSensorsMode(false);
                        std::cout << "Все датчики переведены в Обычный режим.\n";
                    }
                    else {
                        throw greenhouse::GreenhouseException("Неизвестный вариант выбора (введите 1, 2 или 3).");
                    }
                    gh.SaveState();
                    break;
                }
                case kMenuManualActuator: {
                    std::cout << "\nИсполнительные системы (эффект при интенсивности 1.0):\n";
                    for (const auto& a : gh.GetActuators()) {
                        std::cout << "  Код #" << a->GetCode() << " — " << a->GetName()
                            << (a->CheckReadiness() ? " [Готова]" : " [Неисправна]");
                        switch (a->GetCode()) {
                        case kActuatorWateringCode:
                            std::cout << " -> +4.0% влажн. (расход: 5.0 л воды, 0.2 кВт*ч)";
                            break;
                        case kActuatorHeatingCode:
                            std::cout << " -> +1.5 °C (расход: 1.5 кВт*ч)";
                            break;
                        case kActuatorCoolingCode:
                            std::cout << " -> -1.5 °C (расход: 1.1 кВт*ч)";
                            break;
                        case kActuatorLightingCode:
                            std::cout << " -> +150 лк света (расход: 0.8 кВт*ч)";
                            break;
                        case kActuatorFertilizerCode:
                            std::cout << " -> +1.0% удобр. (расход: 0.25 кг удобр., 0.15 кВт*ч)";
                            break;
                        default:
                            break;
                        }
                        std::cout << "\n";
                    }

                    std::cout << "Введите код системы: ";
                    int code = 0;
                    if (!(std::cin >> code)) {
                        ClearInput();
                        throw greenhouse::GreenhouseException("Некорректный код системы.");
                    }
                    std::cout << "Введите интенсивность (множитель мощности, например 1.0 или 2.0): ";
                    double intensity = 0.0;
                    if (!(std::cin >> intensity) || intensity <= 0.0) {
                        ClearInput();
                        throw greenhouse::GreenhouseException("Интенсивность работы должна быть больше нуля.");
                    }
                    const auto& climateBefore = gh.GetMicroclimate();
                    const double oldTemp = climateBefore.GetCurrentTemperature();
                    const double oldHum = climateBefore.GetCurrentHumidity();
                    const double oldLight = climateBefore.GetCurrentLight();
                    const double oldFert = climateBefore.GetCurrentFertilizer();
                    const double oldExpenses = gh.GetConsumables().GetTotalExpenses();
                    gh.RunActuatorManually(code, intensity);
                    gh.SaveState();
                    const auto& climateAfter = gh.GetMicroclimate();
                    const double costSpent = gh.GetConsumables().GetTotalExpenses() - oldExpenses;
                    std::cout << std::fixed << std::setprecision(1)
                        << "\n--- РЕЗУЛЬТАТ РУЧНОГО ЗАПУСКА ---\n"
                        << "  Температура:  " << oldTemp << " -> " << climateAfter.GetCurrentTemperature() << " °C\n"
                        << "  Влажность:    " << oldHum << " -> " << climateAfter.GetCurrentHumidity() << " %\n"
                        << "  Освещённость: " << oldLight << " -> " << climateAfter.GetCurrentLight() << " лк\n"
                        << "  Удобрения:    " << oldFert << " -> " << climateAfter.GetCurrentFertilizer() << " %\n"
                        << std::setprecision(2)
                        << "  Стоимость операции: " << costSpent << " руб.\n";
                    break;
                }
                case kMenuViewLog: {
                    std::cout << "Показать: " << kLogFilterAll << " — весь журнал, "
                        << kLogFilterCritical << " — только критические предупреждения: ";
                    int filterChoice = 0;
                    if (!(std::cin >> filterChoice) ||
                        (filterChoice != kLogFilterAll && filterChoice != kLogFilterCritical)) {
                        ClearInput();
                        throw greenhouse::GreenhouseException("Введите 1 (весь журнал) или 2 (критические).");
                    }
                    if (filterChoice == kLogFilterCritical) {
                        const auto critical = gh.GetEventLog().GetCriticalEntries();
                        std::cout << "\n--- КРИТИЧЕСКИЕ ПРЕДУПРЕЖДЕНИЯ (" << critical.size() << ") ---\n";
                        for (const auto& entry : critical) {
                            const int day = (entry.cycleNumber / greenhouse::Plant::kPollsPerDay) + greenhouse::Greenhouse::kFirstDay;
                            std::cout << "[День " << day << ", опрос #" << entry.cycleNumber << "] [!] "
                                << entry.message << "\n";
                        }
                    }
                    else {
                        const auto& all = gh.GetEventLog().GetAllEntries();
                        std::cout << "\n--- ЖУРНАЛ СОБЫТИЙ (" << all.size() << ") ---\n";
                        for (const auto& entry : all) {
                            const int day = (entry.cycleNumber / greenhouse::Plant::kPollsPerDay) + greenhouse::Greenhouse::kFirstDay;
                            std::cout << "[День " << day << ", опрос #" << entry.cycleNumber << "] "
                                << (entry.isCritical ? "[!] " : "[ИНФО] ")
                                << entry.message << "\n";
                        }
                    }
                    break;
                }
                case kMenuResetState:
                    gh.ResetState();
                    std::cout << "Состояние теплицы и журнал событий сброшены в начальное состояние.\n";
                    break;
                default:
                    std::cout << "Неизвестный пункт меню.\n";
                    break;
                }
            }
            catch (const greenhouse::GreenhouseException& ex) {
                std::cout << "\n[ОШИБКА]: " << ex.what() << "\n";
            }
        }
    }
    catch (const std::exception& ex) {
        std::cerr << "Критическая ошибка инициализации: " << ex.what() << "\n";
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}