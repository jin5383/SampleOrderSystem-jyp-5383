#include "DateTimeUtils.h"

#include <ctime>
#include <iomanip>
#include <sstream>

namespace sos::model {

std::tm CurrentLocalTime() {
    std::time_t now = std::time(nullptr);
    std::tm localTime{};
#ifdef _WIN32
    localtime_s(&localTime, &now);
#else
    localtime_r(&now, &localTime);
#endif
    return localTime;
}

std::string FormatLocalTime(const std::tm& localTime, const std::string& format) {
    std::ostringstream stream;
    stream << std::put_time(&localTime, format.c_str());
    return stream.str();
}

} // namespace sos::model
