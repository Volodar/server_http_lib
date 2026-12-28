#pragma once
#include <string>
#include <string_view>
#include "http_common.h"

namespace http {

class LogText {
public:
    static std::string sanitize(std::string_view text);
    static std::string response_preview(const Response& response, std::string_view body);
};

}
