#pragma once

#include <string>
#include <vector>

namespace greenhouse {

    struct LogEntry {
        int cycleNumber;
        std::string message;
        bool isCritical;
    };

    class EventLog {
    public:
        explicit EventLog(std::string logFilePath = "event_log.txt");

        void AddEntry(int cycleNumber, const std::string& message, bool isCritical = false);

        [[nodiscard]] const std::vector<LogEntry>& GetAllEntries() const noexcept { return m_entries; }
        [[nodiscard]] std::vector<LogEntry> GetCriticalEntries() const;
        [[nodiscard]] bool HasCriticalEntries() const noexcept;
        [[nodiscard]] const std::string& GetLogFilePath() const noexcept { return m_logFilePath; }

    private:
        void AppendToFile(const LogEntry& entry) const;

        std::string m_logFilePath;
        std::vector<LogEntry> m_entries;
    };

} // namespace greenhouse
