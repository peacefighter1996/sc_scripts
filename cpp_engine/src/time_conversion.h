#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>

namespace time_conversion {

using EpochMilliseconds = std::int64_t;

std::optional<EpochMilliseconds> parse_iso_datetime_to_epoch_milliseconds(const std::string& value);

EpochMilliseconds to_epoch_milliseconds(std::chrono::system_clock::time_point value);
EpochMilliseconds now_epoch_milliseconds();

// For local output, local_shift appends the UTC offset; filenames use +HHMM instead of +HH:MM.
// UTC output is unaffected by local_shift.
std::string format_iso_datetime(std::chrono::system_clock::time_point value, bool utc = true, bool local_shift = true);
std::string format_iso_datetime(EpochMilliseconds value, bool utc = true, bool local_shift = true);
std::string format_iso_date(std::chrono::system_clock::time_point value, bool utc = true, bool local_shift = true);
std::string format_iso_date(EpochMilliseconds value, bool utc = true, bool local_shift = true);
std::string format_filename_datetimestamp(std::chrono::system_clock::time_point value, bool utc = true, bool local_shift = true);
std::string format_filename_datetimestamp(EpochMilliseconds value, bool utc = true, bool local_shift = true);

}
