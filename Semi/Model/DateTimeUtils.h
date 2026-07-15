#pragma once

// Shared local-time formatting helper. Both the main menu summary
// ("YYYY-MM-DD HH:mm:ss", PRD.md 6장) and the order display id
// ("YYYYMMDD" part of ORD-YYYYMMDD-####, PRD.md 5.2) need the current local
// time as a std::tm; this factors out the localtime_s/localtime_r + strftime
// boilerplate into a single place (CLAUDE.md 7장 "중복 제거" 원칙).

#include <string>

namespace sos::model {

// Returns the current local time as a std::tm (platform-safe wrapper around
// localtime_s/localtime_r).
std::tm CurrentLocalTime();

// Formats `localTime` using a strftime-style `format` string (e.g.
// "%Y-%m-%d %H:%M:%S" or "%Y%m%d").
std::string FormatLocalTime(const std::tm& localTime, const std::string& format);

} // namespace sos::model
