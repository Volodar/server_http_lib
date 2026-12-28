#include "LogBuffer.h"
#include "LogText.h"
#include <algorithm>
#include <chrono>
#include <cstring>
#include <unistd.h>

namespace http {

LogBuffer::LogBuffer() {
    _instance = std::to_string(getpid()) + "-" + std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
}

void LogBuffer::clear() {
    std::lock_guard<std::mutex> lock(_mutex);
    const auto stamp = std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
    _instance = std::to_string(getpid()) + "-" + stamp + "-" + std::to_string(++_clears);
    _data.fill(0);
    _written = 0;
}

void LogBuffer::append(std::string_view text) {
    std::lock_guard<std::mutex> lock(_mutex);
    const auto length = std::min(text.size(), capacity);
    const auto skipped = text.size() - length;
    const auto position = static_cast<size_t>((_written + skipped) % capacity);
    const auto first = std::min(length, capacity - position);
    std::memcpy(_data.data() + position, text.data() + skipped, first);
    std::memcpy(_data.data(), text.data() + skipped + first, length - first);
    _written += text.size();
}

Json::Value LogBuffer::read(uint64_t cursor, bool tail, std::string_view instance) {
    std::lock_guard<std::mutex> lock(_mutex);
    const uint64_t oldest = _written > capacity ? _written - capacity : 0;
    const bool reset = (!instance.empty() && instance != _instance) || (!tail && cursor > _written);
    const bool dropped = !tail && !reset && cursor < oldest;
    auto begin = tail || reset ? std::max(oldest, _written > page_size ? _written - page_size : 0) : std::max(oldest, cursor);
    auto end = std::min(_written, begin + page_size);
    const auto page_end = end;
    // Do not split a UTF-8 character at the page boundary or at an overwritten buffer prefix.
    while(begin < end && (static_cast<unsigned char>(_data[begin % capacity]) & 0xc0) == 0x80)
        ++begin;
    while(end < _written && end > begin && (static_cast<unsigned char>(_data[end % capacity]) & 0xc0) == 0x80)
        --end;
    // Malformed input must not leave the reader stuck on the same cursor.
    if(end == begin && begin < page_end)
        end = page_end;
    std::string text;
    const auto length = static_cast<size_t>(end - begin);
    const auto position = static_cast<size_t>(begin % capacity);
    const auto first = std::min(length, capacity - position);
    text.reserve(length);
    text.append(_data.data() + position, first);
    text.append(_data.data(), length - first);
    Json::Value result;
    result["text"] = LogText::sanitize(text);
    result["cursor"] = std::to_string(end);
    result["oldest_cursor"] = std::to_string(oldest);
    result["instance"] = _instance;
    result["reset"] = reset;
    result["dropped"] = dropped;
    result["has_more"] = end < _written;
    result["buffer_bytes"] = static_cast<Json::UInt64>(_written - oldest);
    result["capacity_bytes"] = static_cast<Json::UInt64>(capacity);
    return result;
}

}
