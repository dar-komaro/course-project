#include "EventLog.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <ranges>
#include <utility>

namespace greenhouse {

    namespace {
        constexpr int kPollsPerDay = 2;
        constexpr int kFirstDayOffset = 1;
    } // namespace

    EventLog::EventLog(std::string logFilePath)
        : m_logFilePath(std::move(logFilePath)) {
        if (m_logFilePath.empty() || !std::filesystem::exists(m_logFilePath)) {
            return;
        }

        std::ifstream file(m_logFilePath);
        if (!file.is_open()) {
            return;
        }

        const std::string pollTag = "опрос #";
        const std::string critTag = "[КРИТИЧНО] ";
        const std::string infoTag = "[ИНФО] ";

        std::string line;
        while (std::getline(file, line)) {
            if (line.empty()) {
                continue;
            }

            int cycle = 0;
            const std::size_t pollPos = line.find(pollTag);
            if (pollPos != std::string::npos) {
                try {
                    cycle = std::stoi(line.substr(pollPos + pollTag.size()));
                }
                catch (...) {
                    cycle = 0;
                }
            }

            const std::size_t critPos = line.find(critTag);
            if (critPos != std::string::npos) {
                m_entries.push_back({ cycle, line.substr(critPos + critTag.size()), true });
                continue;
            }

            const std::size_t infoPos = line.find(infoTag);
            if (infoPos != std::string::npos) {
                m_entries.push_back({ cycle, line.substr(infoPos + infoTag.size()), false });
            }
        }
    }

    void EventLog::AddEntry(int cycleNumber, const std::string& message, bool isCritical) {
        const LogEntry entry{ cycleNumber, message, isCritical };
        m_entries.push_back(entry);
        AppendToFile(entry);
    }

    void EventLog::AppendToFile(const LogEntry& entry) const {
        if (m_logFilePath.empty()) {
            return;
        }

        std::ofstream file(m_logFilePath, std::ios::app);
        if (file.is_open()) {
            const int day = (entry.cycleNumber / kPollsPerDay) + kFirstDayOffset;
            file << "[День " << day << ", опрос #" << entry.cycleNumber << "] "
                << (entry.isCritical ? "[КРИТИЧНО] " : "[ИНФО] ")
                << entry.message << '\n';
        }
    }

    std::vector<LogEntry> EventLog::GetCriticalEntries() const {
        std::vector<LogEntry> critical;
        auto filtered = m_entries | std::views::filter([](const LogEntry& entry) {
            return entry.isCritical;
            });

        for (const auto& entry : filtered) {
            critical.push_back(entry);
        }
        return critical;
    }

    bool EventLog::HasCriticalEntries() const noexcept {
        return std::ranges::any_of(m_entries, [](const LogEntry& entry) {
            return entry.isCritical;
            });
    }

} // namespace greenhouse
