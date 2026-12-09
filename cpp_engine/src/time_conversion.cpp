#include "time_conversion.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <initializer_list>
#include <limits>
#include <sstream>
#include <string_view>

namespace time_conversion {
namespace {

bool same_calendar_time(const std::tm& left, const std::tm& right) {
	return left.tm_year == right.tm_year
		&& left.tm_mon == right.tm_mon
		&& left.tm_mday == right.tm_mday
		&& left.tm_hour == right.tm_hour
		&& left.tm_min == right.tm_min
		&& left.tm_sec == right.tm_sec;
}

bool parse_calendar_time(const std::string& value, std::tm& result) {
	std::istringstream stream(value);
	stream >> std::get_time(&result, "%Y-%m-%dT%H:%M:%S");
	return !stream.fail() && stream.peek() == std::char_traits<char>::eof();
}

void utc_tm_to_time_t(std::tm& value, std::time_t& result) {
#ifdef _WIN32
	result = _mkgmtime(&value);
#else
	result = timegm(&value);
#endif
}

bool utc_time_t_to_tm(std::time_t value, std::tm& result) {
#ifdef _WIN32
	return gmtime_s(&result, &value) == 0;
#else
	return gmtime_r(&value, &result) != nullptr;
#endif
}

bool local_time_t_to_tm(std::time_t value, std::tm& result) {
#ifdef _WIN32
	return localtime_s(&result, &value) == 0;
#else
	return localtime_r(&value, &result) != nullptr;
#endif
}

bool parse_fraction(std::string_view value, std::size_t& position, std::int64_t& milliseconds) {
	if (position == value.size() || value[position] != '.') {
		return true;
	}

	++position;
	const std::size_t start = position;
	milliseconds = 0;
	while (position < value.size() && value[position] >= '0' && value[position] <= '9') {
		if (position - start == 3) {
			return false;
		}
		milliseconds = milliseconds * 10 + (value[position] - '0');
		++position;
	}
	const std::size_t digits = position - start;
	if (digits == 0) {
		return false;
	}
	for (std::size_t i = digits; i < 3; ++i) {
		milliseconds *= 10;
	}
	return true;
}

bool parse_utc_offset(std::string_view value, std::size_t position, int& offset_seconds) {
	if (position == value.size()) {
		offset_seconds = 0;
		return true;
	}
	if (value[position] == 'Z' && position + 1 == value.size()) {
		offset_seconds = 0;
		return true;
	}
	if ((value[position] != '+' && value[position] != '-')
		|| value.size() - position != 6
		|| value[position + 3] != ':') {
		return false;
	}
	for (const std::size_t index : { position + 1, position + 2, position + 4, position + 5 }) {
		if (value[index] < '0' || value[index] > '9') {
			return false;
		}
	}
	const int hours = (value[position + 1] - '0') * 10 + (value[position + 2] - '0');
	const int minutes = (value[position + 4] - '0') * 10 + (value[position + 5] - '0');
	if (hours > 23 || minutes > 59) {
		return false;
	}
	const int sign = value[position] == '+' ? 1 : -1;
	offset_seconds = sign * (hours * 3600 + minutes * 60);
	return true;
}

std::string format_time(std::time_t value, const char* format, bool utc, bool local_shift, bool filename) {
	std::tm broken_down{};
	const bool converted = utc
		? utc_time_t_to_tm(value, broken_down)
		: local_time_t_to_tm(value, broken_down);
	if (!converted) {
		return {};
	}

	char buffer[64]{};
	if (std::strftime(buffer, sizeof(buffer), format, &broken_down) == 0) {
		return {};
	}
	std::string result(buffer);
	if (!utc && local_shift) {
		std::tm utc_time{};
		if (!utc_time_t_to_tm(value, utc_time)) {
			return {};
		}
		const auto calendar_seconds = [](const std::tm& time) {
			const auto day = std::chrono::sys_days{
				std::chrono::year{time.tm_year + 1900}
				/ std::chrono::month{static_cast<unsigned>(time.tm_mon + 1)}
				/ std::chrono::day{static_cast<unsigned>(time.tm_mday)}};
			return std::chrono::duration_cast<std::chrono::seconds>(day.time_since_epoch()).count()
				+ time.tm_hour * 3600 + time.tm_min * 60 + time.tm_sec;
		};
		const auto offset_seconds = calendar_seconds(broken_down) - calendar_seconds(utc_time);
		if (offset_seconds % 60 != 0 || offset_seconds <= -24 * 3600 || offset_seconds >= 24 * 3600) {
			return {};
		}
		const auto minutes = std::abs(offset_seconds / 60);
		char offset[7]{};
		const int written = std::snprintf(offset, sizeof(offset), filename ? "%c%02lld%02lld" : "%c%02lld:%02lld",
			offset_seconds < 0 ? '-' : '+',
			static_cast<long long>(minutes / 60), static_cast<long long>(minutes % 60));
		if (written < 0 || static_cast<std::size_t>(written) >= sizeof(offset)) {
			return {};
		}
		result += offset;
	}
	return result;
}

std::string format_epoch_milliseconds(EpochMilliseconds value, const char* format, bool utc, bool local_shift, bool filename) {
	EpochMilliseconds seconds = value / 1000;
	if (value < 0 && value % 1000 != 0) {
		--seconds;
	}
	if (seconds < std::numeric_limits<std::time_t>::lowest()
		|| seconds > std::numeric_limits<std::time_t>::max()) {
		return {};
	}
	return format_time(static_cast<std::time_t>(seconds), format, utc, local_shift, filename);
}

}

std::optional<EpochMilliseconds> parse_iso_datetime_to_epoch_milliseconds(const std::string& value) {
	if (value.size() < 19) {
		return std::nullopt;
	}

	std::tm parsed{};
	if (!parse_calendar_time(value.substr(0, 19), parsed)) {
		return std::nullopt;
	}
	const std::tm requested = parsed;
	const std::string_view text(value);
	std::size_t suffix_position = 19;
	EpochMilliseconds fractional_milliseconds = 0;
	if (!parse_fraction(text, suffix_position, fractional_milliseconds)) {
		return std::nullopt;
	}

	const bool explicit_timezone = suffix_position < text.size();
	int offset_seconds = 0;
	if (!parse_utc_offset(text, suffix_position, offset_seconds)) {
		return std::nullopt;
	}

	std::time_t seconds{};
	if (explicit_timezone) {
		utc_tm_to_time_t(parsed, seconds);
		std::tm normalized{};
		if (!utc_time_t_to_tm(seconds, normalized) || !same_calendar_time(requested, normalized)) {
			return std::nullopt;
		}
		const long double adjusted_seconds = static_cast<long double>(seconds) - offset_seconds;
		if (adjusted_seconds < static_cast<long double>(std::numeric_limits<std::time_t>::lowest())
			|| adjusted_seconds > static_cast<long double>(std::numeric_limits<std::time_t>::max())) {
			return std::nullopt;
		}
		seconds = static_cast<std::time_t>(adjusted_seconds);
	} else {
		parsed.tm_isdst = -1;
		seconds = std::mktime(&parsed);
		std::tm normalized{};
		if (!same_calendar_time(requested, parsed)
			|| !local_time_t_to_tm(seconds, normalized)
			|| !same_calendar_time(requested, normalized)) {
			return std::nullopt;
		}
	}

	if (seconds > std::numeric_limits<EpochMilliseconds>::max() / 1000
		|| seconds < std::numeric_limits<EpochMilliseconds>::lowest() / 1000) {
		return std::nullopt;
	}
	return static_cast<EpochMilliseconds>(seconds) * 1000 + fractional_milliseconds;
}

EpochMilliseconds to_epoch_milliseconds(std::chrono::system_clock::time_point value) {
	return std::chrono::duration_cast<std::chrono::milliseconds>(value.time_since_epoch()).count();
}

EpochMilliseconds now_epoch_milliseconds() {
	return to_epoch_milliseconds(std::chrono::system_clock::now());
}

std::string format_iso_datetime(std::chrono::system_clock::time_point value, bool utc, bool local_shift) {
	return format_iso_datetime(to_epoch_milliseconds(value), utc, local_shift);
}

std::string format_iso_datetime(EpochMilliseconds value, bool utc, bool local_shift) {
	return format_epoch_milliseconds(value, utc ? "%Y-%m-%dT%H:%M:%SZ" : "%Y-%m-%dT%H:%M:%S", utc, local_shift, false);
}

std::string format_iso_date(std::chrono::system_clock::time_point value, bool utc, bool local_shift) {
	const std::time_t seconds = std::chrono::system_clock::to_time_t(value);
	return format_time(seconds, "%Y-%m-%d", utc, local_shift, false);
}

std::string format_iso_date(EpochMilliseconds value, bool utc, bool local_shift) {
	return format_epoch_milliseconds(value, "%Y-%m-%d", utc, local_shift, false);
}

std::string format_filename_datetimestamp(std::chrono::system_clock::time_point value, bool utc, bool local_shift) {
	const std::time_t seconds = std::chrono::system_clock::to_time_t(value);
	return format_time(seconds, utc ? "%Y%m%d%H%M%SZ" : "%Y%m%d%H%M%S", utc, local_shift, true);
}

std::string format_filename_datetimestamp(EpochMilliseconds value, bool utc, bool local_shift) {
	return format_epoch_milliseconds(value, utc ? "%Y%m%d%H%M%SZ" : "%Y%m%d%H%M%S", utc, local_shift, true);
}

}
