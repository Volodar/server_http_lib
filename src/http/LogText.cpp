#include "LogText.h"
#include <algorithm>
#include <cctype>

namespace http {

std::string LogText::sanitize(std::string_view text) {
    std::string result;
    result.reserve(text.size());
    constexpr char hex[] = "0123456789ABCDEF";
    for(size_t i = 0; i < text.size();) {
        const auto c = static_cast<unsigned char>(text[i]);
        if(c < 0x80) {
            if((c < 32 && c != '\n' && c != '\r' && c != '\t') || c == 127) {
                result += "\\x";
                result += hex[c >> 4];
                result += hex[c & 15];
            } else {
                result += text[i];
            }
            ++i;
            continue;
        }
        const size_t length = c >= 0xc2 && c <= 0xdf ? 2 : c >= 0xe0 && c <= 0xef ? 3 : c >= 0xf0 && c <= 0xf4 ? 4 : 0;
        bool valid = length != 0 && i + length <= text.size();
        for(size_t j = 1; valid && j < length; ++j)
            valid = (static_cast<unsigned char>(text[i + j]) & 0xc0) == 0x80;
        if(valid) {
            const auto next = static_cast<unsigned char>(text[i + 1]);
            valid = !(c == 0xe0 && next < 0xa0) && !(c == 0xed && next >= 0xa0) && !(c == 0xf0 && next < 0x90) && !(c == 0xf4 && next >= 0x90);
        }
        if(valid) {
            result.append(text.substr(i, length));
            i += length;
        } else {
            result += "\xef\xbf\xbd";
            ++i;
        }
    }
    return result;
}

std::string LogText::response_preview(const Response& response, std::string_view body) {
    std::string type;
    std::string encoding;
    for(const auto& [name, value] : response.get_headers()) {
        std::string header = name;
        std::transform(header.begin(), header.end(), header.begin(), [](unsigned char c) { return std::tolower(c); });
        if(header == "content-type")
            type = value;
        if(header == "content-encoding")
            encoding = value;
    }
    std::transform(type.begin(), type.end(), type.begin(), [](unsigned char c) { return std::tolower(c); });
    std::transform(encoding.begin(), encoding.end(), encoding.begin(), [](unsigned char c) { return std::tolower(c); });
    type = type.substr(0, type.find(';'));
    while(!type.empty() && type.back() == ' ')
        type.pop_back();
    const bool textual = type.rfind("text/", 0) == 0 || type == "application/json" || type == "application/xml"
                         || type == "application/javascript" || type.ends_with("+json") || type.ends_with("+xml");
    std::string result = " [type=" + sanitize(type.empty() ? "unknown" : type) + ", bytes=" + std::to_string(body.size()) + "]";
    if(body.empty())
        return result;
    if(!textual || (!encoding.empty() && encoding != "identity"))
        return result + " [body omitted: binary, encoded or unknown content type]";
    constexpr size_t limit = 4096;
    result += ": " + sanitize(body.substr(0, limit));
    if(body.size() > limit)
        result += " [truncated]";
    return result;
}

}
