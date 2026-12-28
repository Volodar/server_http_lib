#pragma once
#include <array>
#include <cstdint>
#include <mutex>
#include <string>
#include <string_view>
#include "jsoncpp/json.h"

namespace http {

class LogBuffer {
public:
    LogBuffer();
    void append(std::string_view text);
    void clear();
    Json::Value read(uint64_t cursor, bool tail, std::string_view instance);
private:
    static constexpr size_t capacity = 10 * 1024 * 1024;
    static constexpr size_t page_size = 64 * 1024;
    std::array<char, capacity> _data{};
    uint64_t _written = 0;
    uint64_t _clears = 0;
    std::string _instance;
    std::mutex _mutex;
};

}
