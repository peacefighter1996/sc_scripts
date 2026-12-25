#include "time_conversion.h"

#include <chrono>
#include <cstdlib>
#include <iostream>

int main() {
#ifdef _WIN32
	if (_putenv_s("TZ", "PST8PDT") != 0) {
		std::cerr << "Could not set test timezone\n";
		return 1;
	}
	_tzset();
#else
	if (setenv("TZ", "PST8PDT", 1) != 0) {
		std::cerr << "Could not set test timezone\n";
		return 1;
	}
	tzset();
#endif

	const auto utc_timestamp = time_conversion::parse_iso_datetime_to_epoch_milliseconds("2026-08-26T18:00:00Z");
	if (!utc_timestamp || *utc_timestamp != 1787767200000LL) {
		std::cerr << "UTC ISO timestamp conversion mismatch\n";
		return 2;
	}
	const auto offset_timestamp = time_conversion::parse_iso_datetime_to_epoch_milliseconds("2026-08-26T20:30:00+02:30");
	if (!offset_timestamp || *offset_timestamp != *utc_timestamp) {
		std::cerr << "ISO timezone offset conversion mismatch\n";
		return 3;
	}
	const auto fractional_timestamp = time_conversion::parse_iso_datetime_to_epoch_milliseconds("2026-08-26T18:00:00.123Z");
	if (!fractional_timestamp || *fractional_timestamp != *utc_timestamp + 123) {
		std::cerr << "ISO fractional seconds conversion mismatch\n";
		return 4;
	}
	if (time_conversion::parse_iso_datetime_to_epoch_milliseconds("2026-02-30T18:00:00Z")) {
		std::cerr << "Invalid UTC date was accepted\n";
		return 5;
	}

	const auto utc_time = std::chrono::system_clock::time_point(std::chrono::milliseconds(*utc_timestamp));
	if (time_conversion::to_epoch_milliseconds(utc_time) != *utc_timestamp
		|| time_conversion::format_iso_datetime(utc_time) != "2026-08-26T18:00:00Z") {
		std::cerr << "UTC ISO formatting mismatch\n";
		return 6;
	}
	if (time_conversion::format_iso_datetime(*utc_timestamp) != "2026-08-26T18:00:00Z") {
		std::cerr << "UTC epoch-millisecond formatting mismatch\n";
		return 7;
	}
	if (time_conversion::format_iso_date(utc_time) != "2026-08-26"
		|| time_conversion::format_iso_date(*utc_timestamp) != "2026-08-26") {
		std::cerr << "UTC date formatting mismatch\n";
		return 8;
	}
	if (time_conversion::format_filename_datetimestamp(utc_time) != "20260826180000Z"
		|| time_conversion::format_filename_datetimestamp(*utc_timestamp) != "20260826180000Z") {
		std::cerr << "UTC filename timestamp formatting mismatch\n";
		return 9;
	}
	if (time_conversion::format_iso_datetime(utc_time, false) != "2026-08-26T11:00:00-07:00"
		|| time_conversion::format_iso_datetime(*utc_timestamp, false, true) != "2026-08-26T11:00:00-07:00"
		|| time_conversion::format_iso_date(utc_time, false) != "2026-08-26-07:00"
		|| time_conversion::format_iso_date(*utc_timestamp, false, true) != "2026-08-26-07:00"
		|| time_conversion::format_filename_datetimestamp(utc_time, false) != "20260826110000-0700"
		|| time_conversion::format_filename_datetimestamp(*utc_timestamp, false, true) != "20260826110000-0700") {
		std::cerr << "Local formatting mismatch\n";
		return 10;
	}
	if (time_conversion::format_iso_datetime(utc_time, false, false) != "2026-08-26T11:00:00"
		|| time_conversion::format_iso_datetime(*utc_timestamp, false, false) != "2026-08-26T11:00:00"
		|| time_conversion::format_iso_date(utc_time, false, false) != "2026-08-26"
		|| time_conversion::format_iso_date(*utc_timestamp, false, false) != "2026-08-26"
		|| time_conversion::format_filename_datetimestamp(utc_time, false, false) != "20260826110000"
		|| time_conversion::format_filename_datetimestamp(*utc_timestamp, false, false) != "20260826110000") {
		std::cerr << "Local formatting without offset mismatch\n";
		return 14;
	}
	if (time_conversion::format_iso_datetime(utc_time, true, false) != "2026-08-26T18:00:00Z"
		|| time_conversion::format_iso_datetime(*utc_timestamp, true, false) != "2026-08-26T18:00:00Z"
		|| time_conversion::format_iso_date(utc_time, true, false) != "2026-08-26"
		|| time_conversion::format_iso_date(*utc_timestamp, true, false) != "2026-08-26"
		|| time_conversion::format_filename_datetimestamp(utc_time, true, false) != "20260826180000Z"
		|| time_conversion::format_filename_datetimestamp(*utc_timestamp, true, false) != "20260826180000Z") {
		std::cerr << "UTC formatting changed when offset disabled\n";
		return 15;
	}
	const auto winter_timestamp = time_conversion::parse_iso_datetime_to_epoch_milliseconds("2026-01-01T04:30:00Z");
	if (!winter_timestamp || time_conversion::format_iso_datetime(*winter_timestamp, false) != "2025-12-31T20:30:00-08:00") {
		std::cerr << "Local standard-time offset mismatch\n";
		return 16;
	}
	const auto before_fall_back = time_conversion::parse_iso_datetime_to_epoch_milliseconds("2026-11-01T08:30:00Z");
	const auto after_fall_back = time_conversion::parse_iso_datetime_to_epoch_milliseconds("2026-11-01T09:30:00Z");
	if (!before_fall_back || !after_fall_back
		|| time_conversion::format_iso_datetime(*before_fall_back, false) != "2026-11-01T01:30:00-07:00"
		|| time_conversion::format_iso_datetime(*after_fall_back, false) != "2026-11-01T01:30:00-08:00"
		|| time_conversion::parse_iso_datetime_to_epoch_milliseconds(
			time_conversion::format_iso_datetime(*after_fall_back, false)) != after_fall_back) {
		std::cerr << "DST fall-back offset mismatch\n";
		return 20;
	}
	const auto formatted_timestamp = time_conversion::parse_iso_datetime_to_epoch_milliseconds(
		time_conversion::format_iso_datetime(*utc_timestamp, false));
	if (!formatted_timestamp || *formatted_timestamp != *utc_timestamp) {
		std::cerr << "Local offset timestamp did not round-trip\n";
		return 17;
	}
	const auto local_timestamp = time_conversion::parse_iso_datetime_to_epoch_milliseconds("2026-08-26T18:00:00");
	if (!local_timestamp || *local_timestamp != *utc_timestamp + 7 * 60 * 60 * 1000
		|| time_conversion::format_iso_datetime(*local_timestamp, false) != "2026-08-26T18:00:00-07:00") {
		std::cerr << "Local datetime conversion mismatch\n";
		return 11;
	}
	if (time_conversion::parse_iso_datetime_to_epoch_milliseconds("2026-03-08T02:30:00")) {
		std::cerr << "Nonexistent local time was accepted\n";
		return 12;
	}
	const auto now_before = time_conversion::to_epoch_milliseconds(std::chrono::system_clock::now());
	const auto now = time_conversion::now_epoch_milliseconds();
	const auto now_after = time_conversion::to_epoch_milliseconds(std::chrono::system_clock::now());
	if (now < now_before || now > now_after) {
		std::cerr << "Current epoch-millisecond conversion mismatch\n";
		return 13;
	}

#ifdef _WIN32
	if (_putenv_s("TZ", "IST-5:30") != 0) {
#else
	if (setenv("TZ", "IST-5:30", 1) != 0) {
#endif
		std::cerr << "Could not set fractional-offset test timezone\n";
		return 18;
	}
#ifdef _WIN32
	_tzset();
#else
	tzset();
#endif
	if (time_conversion::format_iso_datetime(*utc_timestamp, false) != "2026-08-26T23:30:00+05:30"
		|| time_conversion::format_iso_date(*utc_timestamp, false) != "2026-08-26+05:30"
		|| time_conversion::format_filename_datetimestamp(*utc_timestamp, false) != "20260826233000+0530") {
		std::cerr << "Positive fractional local offset mismatch\n";
		return 19;
	}

	std::cout << "OK\n";
	return 0;
}
