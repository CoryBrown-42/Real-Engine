#pragma once

#include <cstdint>
#include <string>
#include <random>
#include <sstream>
#include <iomanip>

namespace RealEngine {

    class UUID {
    public:
        UUID() : value(Generate()) {}
        UUID(uint64_t val) : value(val) {}

        operator uint64_t() const { return value; }
        bool operator==(const UUID& other) const { return value == other.value; }
        bool operator!=(const UUID& other) const { return value != other.value; }
        bool operator<(const UUID& other) const { return value < other.value; }

        uint64_t GetValue() const { return value; }

        std::string ToString() const {
            std::stringstream ss;
            ss << std::hex << std::setfill('0') << std::setw(16) << value;
            return ss.str();
        }

        static UUID FromString(const std::string& str) {
            uint64_t val;
            std::stringstream ss;
            ss << std::hex << str;
            ss >> val;
            return UUID(val);
        }

    private:
        static uint64_t Generate() {
            static std::random_device rd;
            static std::mt19937_64 gen(rd());
            static std::uniform_int_distribution<uint64_t> dist;
            return dist(gen);
        }

        uint64_t value;
    };
}

// Hash function for use in unordered containers
namespace std {
    template<>
    struct hash<RealEngine::UUID> {
        size_t operator()(const RealEngine::UUID& uuid) const {
            return hash<uint64_t>()(static_cast<uint64_t>(uuid));
        }
    };
}
