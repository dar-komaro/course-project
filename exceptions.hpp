#pragma once

#include <stdexcept>
#include <string>

namespace greenhouse {

    class GreenhouseException : public std::runtime_error {
    public:
        explicit GreenhouseException(const std::string& message)
            : std::runtime_error(message) {}
    };

    class LowBatteryException final : public GreenhouseException {
    public:
        explicit LowBatteryException(const std::string& message)
            : GreenhouseException(message) {
        }
    };

    class EmptyTankException final : public GreenhouseException {
    public:
        explicit EmptyTankException(const std::string& message)
            : GreenhouseException(message) {
        }
    };

    class HarvestNotReadyException final : public GreenhouseException {
    public:
        explicit HarvestNotReadyException(const std::string& message)
            : GreenhouseException(message) {
        }
    };

} // namespace greenhouse
