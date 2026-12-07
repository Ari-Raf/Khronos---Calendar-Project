#pragma once
/*	julian_day.hpp

	Khronos library Julian Day class declaration.

=============================================================
Revision History
-------------------------------------------------------------

Version 2021.09.25
	Repaced relational operators with <=>

Version 2016.09.30
	Added: Phase List

Version 2015.09.21
	Initial Release


=============================================================

Copyright Garth Santor/Trinh Han

The copyright to the computer program(s) herein
is the property of Garth Santor/Trinh Han, Canada.
The program(s) may be used and/or copied only with
the written permission of Garth Santor/Trinh Han
or in accordance with the terms and conditions
stipulated in the agreement/contract under which
the program(s) have been supplied.
=============================================================*/

#include <ctime>
#include <cmath>
#include <string>
#include <ostream>
#include <sstream>
#include <khronos/def.hpp>
#include <khronos/timeofday.hpp>
#include <khronos/utility.hpp>



namespace khronos {
	// TYPES
	// --------------------------------------------------------------------------------------

	using jd_t = long double;		// with the fractions of a day.
	using jdn_t = long long;		// without the fraction of a day.
	using month_duration_t = int;   //duration measured in whole months.

	/* struct to differentiate year duration from other types of durations */
	struct year_duration_t { int count; };

	constexpr jd_t gregorian_to_jd(year_t year, month_t month, day_t day, hour_t hour, minute_t minute, second_t second); //conversion declaration


	// OPERATIONS
	// --------------------------------------------------------------------------------------

	/* Convert num of days into duration measured in days */
	constexpr jd_t days(double count) {	return count; }

	/* Convert num of weeks into days */
	constexpr jd_t weeks(double count) { return count * 7; }

	/* Convert num of years into days using earth orbital period */
	constexpr jd_t years(double count) { return count * EARTH_ORBITAL_PERIOD_DAYS; }

	/* Convert num into duration of whole months */
	constexpr month_duration_t months(int count) { return count; }

	/* Convert num into duration of whole years*/
	constexpr year_duration_t years(int count) { return { count }; }


	// CLASSES
	// --------------------------------------------------------------------------------------

	/* Julian Day */
	class Jd {
	private:
		jd_t jd_;
	public:
		// CONSTRUCTORS
		// ---------------------
		//zero-arg
		Jd() {
			//current timestamp
			time_t utcTime = time(NULL);

			//convert timestamp
			struct tm tmLocal;
			localtime_s(&tmLocal, &utcTime);

			jd_ = gregorian_to_jd(year_t(tmLocal.tm_year) + 1900, //convert years since 1900 to actual year
				month_t(tmLocal.tm_mon + 1), //convert zero-based to one-based month
				day_t(tmLocal.tm_mday),
				hour_t(tmLocal.tm_hour),
				minute_t(tmLocal.tm_min),
				second_t(tmLocal.tm_sec));

		}

		// constructor that optionally includes current time/day
		Jd(now_t mode) {
			time_t utcTime = time(NULL);

			struct tm tmLocal;
			localtime_s(&tmLocal, &utcTime);

			jd_ = gregorian_to_jd(
				year_t(tmLocal.tm_year) + 1900,
				month_t(tmLocal.tm_mon + 1),
				day_t(tmLocal.tm_mday),
				0, 0, 0 //initalizing all zeroes to get jd for current local time (hour/minute/second)
			);

			// add time only if requested
			if (mode == WTIMEOFDAY) {
				jd_ += hms_to_tod(
					hour_t(tmLocal.tm_hour),
					minute_t(tmLocal.tm_min),
					second_t(tmLocal.tm_sec)
				);
			}
		}//end constructor

		//one-arg  - jd
		constexpr Jd(jd_t jd) : jd_(jd) {}

		// ACCESSORS
		// ---------------------
		constexpr jd_t jd() const { return jd_; }
		constexpr operator jd_t() const { return jd_; }

		// CLASS OPERATORS
		// ---------------------
		constexpr jd_t operator-(Jd const& other) const { return  jd_ - other.jd_; } //difference between two dates
		constexpr Jd operator-(jd_t duration) const { return Jd(jd_ - duration); } //subtract a duration in days

		/* Jd-to-Jd comparison operators */
		constexpr bool operator==(Jd const& other) const { return jd_ == other.jd_; }
		constexpr bool operator!=(Jd const& other) const { return jd_ != other.jd_; }

		constexpr bool operator<(Jd const& other) const { return jd_ < other.jd_; }
		constexpr bool operator<=(Jd const& other) const { return jd_ <= other.jd_; }

		constexpr bool operator>(Jd const& other) const { return jd_ > other.jd_; }
		constexpr bool operator>=(Jd const& other) const { return jd_ >= other.jd_; }


		/* Jd-to-jd_t comparison operators */
		constexpr bool operator==(jd_t other) const { return jd_ == other; }
		constexpr bool operator!=(jd_t other) const { return jd_ != other; }

		constexpr bool operator<(jd_t other) const { return jd_ < other; }
		constexpr bool operator<=(jd_t other) const { return jd_ <= other; }

		constexpr bool operator>(jd_t other) const { return jd_ > other; }
		constexpr bool operator>=(jd_t other) const { return jd_ >= other; }

		// CLASS METHODS
		// ---------------------

		/* converts julian date to a string */
		std::string to_string() const {
			std::ostringstream oss;
			oss << "JD " << jd_;
			return oss.str();
		}//end method

	};

	//Jd opertor assignment for output stream
	inline std::ostream& operator<<(std::ostream& os, Jd const& value) {
		return os << "JD " << value.jd();
	}//end assignment


} // end-of-namespace khronos