#pragma once

/**	@file khronos/julian_calendar.hpp
	@author Garth Santor
	@date 2013-09-19

	Julian calendar functions and class declaration.

	Arian Rrafshi
	October 2026
	*/


#include <khronos/julian_day.hpp>
#include <khronos/gregorian_calendar.hpp>
#include <khronos/calendar.hpp>
#include <string>
#include <sstream>
#include <iomanip>
#include <ostream>
#include <cmath>
#include <ctime>

namespace khronos {

	//LITERALS & VALUES
	//----------------------------

	/* Converts Julian year BC to an astronomical Julian year. */
	constexpr year_t operator"" _BC(unsigned long long year) {
		return -static_cast<year_t>(year - 1);
	}

	/* Julian calendar epoch */
	constexpr jd_t JULIAN_EPOCH = 1721423.5L;


	// OPERATIONS
	//----------------------------

	/* Determine if Julian year is a leap year */
	constexpr bool is_julian_leapyear(year_t year) { return year % 4 == 0; }

	/* Get num of days in a Julian month */
	constexpr day_t julian_days_in_month(month_t month, bool isLeapYear) { return civil::days_in_month(month, isLeapYear); }

	/* Get name of Julian month */
	constexpr char const* julian_month_name(month_t month) { return civil::month_name_long(month); }

	/* Get abbreviated name of Julian month */
	constexpr char const* julian_short_month_name(month_t month) { return civil::month_name_short(month); }

	/* Convert Julian date to Julidan Day */
	constexpr jd_t julian_to_jd(year_t year, month_t month, day_t day) {

		//adjust  first two months to previous year.
		year_t a = (14 - month) / 12;

		year_t y = year + 4800 - a;
		year_t m = month + 12 * a - 3;

		//find julian day number
		jdn_t jdn = day + (153 * m + 2) / 5
			+ 365 * y
			+ y / 4
			- 32083;

		//convert & return
		return static_cast<jd_t>(jdn) - 0.5L;

	}//end method

	/* Convert Julian date to Julian Day - Overload for time inclusion */
	constexpr jd_t julian_to_jd(year_t year, month_t month, day_t day, hour_t hour, minute_t minute, second_t second) {
		return julian_to_jd(year, month, day) + hms_to_tod(hour, minute, second);
	}//end function

	/* Convert Julian day to Julian date */
	inline void jd_to_julian(jd_t jd, year_t& year, month_t& month, day_t& day) {
		//find jdn
		jdn_t j = static_cast<jdn_t>(std::floor(jd + 0.5L));

		//convert to julian calendar
		jdn_t c = j + 32082;
		jdn_t d = (4 * c + 3) / 1461;
		jdn_t e = c - (1461 * d) / 4;
		jdn_t m = (5 * e + 2) / 153;

		//find day/month/year
		day = static_cast<day_t>(e - (153 * m + 2) / 5 + 1);
		month = static_cast<month_t>(m + 3 - 12 * (m / 10));
		year = static_cast<year_t>(d - 4800 + m / 10);

	}//end function

	/* Convert Julian day to Julian date - Overload for time inclusion */
	inline void jd_to_julian(jd_t jd, year_t& year, month_t& month, day_t& day, hour_t& hour, minute_t& minute, second_t& second) {
		//retrieve date
		jd_to_julian(jd, year, month, day);

		//find the fractional day representing the tod
		tod_t timeOfDay = (jd + 0.5L) - std::floor(jd + 0.5L);

		//convert fraction of day into hours, min, seconds
		tod_to_hms(timeOfDay, hour, minute, second);

	}//end function


	//CLASSES
	//-----------------------------

	class Julian {
	private:
		year_t year_;
		month_t month_;
		day_t day_;
		hour_t hour_;
		minute_t minute_;
		second_t second_;

	public:
		// CONSTRUCTORS
		// ---------------------

		//default constructor
		Julian() {
			//get user's local time
			time_t utcTime = time(NULL);
			struct tm tmLocal;
			localtime_s(&tmLocal, &utcTime);

			//convert Gregorian date & time to Julian Day
			jd_t jd = gregorian_to_jd(year_t(tmLocal.tm_year) + 1900,
				month_t(tmLocal.tm_mon + 1),
				day_t(tmLocal.tm_mday),
				hour_t(tmLocal.tm_hour),
				minute_t(tmLocal.tm_min),
				second_t(tmLocal.tm_sec)
			);

			//convert julian day to julian calendar date
			jd_to_julian(jd, year_, month_, day_, hour_, minute_, second_);
		}//end constructor

		//now_t constructor
		//this is here to include the time of day if needed
		Julian(now_t mode) : Julian() {
			if (mode == NOTIMEOFDAY) {
				hour_ = 0;
				minute_ = 0;
				second_ = 0;
			}
		}//end constructor

		//three-arg constructor
		constexpr Julian(year_t year, month_t month, day_t day) : year_(year), month_(month), day_(day), hour_(0), minute_(0), second_(0) {}

		//six-arg constructor
		constexpr Julian(year_t year, month_t month, day_t day, hour_t hour, minute_t minute, second_t second) : year_(year), month_(month), day_(day), hour_(hour), minute_(minute), second_(second) {}

		//Julian Day constructor
		explicit Julian (Jd const& jd) : year_(0), month_(0), day_(0), hour_(0), minute_(0), second_(0) {

			//convert julian day to julian calendar date 
			jd_to_julian(jd.jd(), year_, month_, day_, hour_, minute_, second_);

		}//end constructor

		// ACCESSORS
		// ---------------------
		constexpr year_t year() const { return year_; }
		constexpr month_t month() const { return month_; }
		constexpr day_t day() const { return day_; }
		constexpr hour_t hour() const { return hour_; }
		constexpr minute_t minute() const { return minute_; }
		constexpr second_t second() const { return second_; }

		// METHODS
		//----------------------
		/* Returns the Julian Day equivalent */
		constexpr jd_t jd() const { return julian_to_jd(year_, month_, day_, hour_, minute_, second_); }

		/* Convert julian date & time to formatted string */
		std::string to_string() const {
			//initialize ostream
			std::ostringstream oss;

			//calculate weekday
			day_t weekday = static_cast<day_t>((jd_to_jdn(jd()) % 7 + 7) % 7);

			//convert 24 hour to 12 hour time
			hour_t displayHour = hour_ % 12;

			//if midnight, should display as 12.
			if (displayHour == 0)
				displayHour = 12;

			//display the weekday, month, & day
			oss << civil::day_name(weekday) << ", "
				<< julian_month_name(month_) << " "
				<< day_ << " ";

			//display year & era
			if (year_ > 0)
				oss << year_ << " AD";
			else
				oss << (1 - year_) << " BC";

			//now displaying time with minute & sec formatted to two digits
			oss << ", "
				<< displayHour << ":"
				<< std::setfill('0') << std::setw(2) << minute_ << ":"
				<< std::setw(2) << static_cast<int>(second_) << " ";

			//display if AM or PM
			oss << (hour_ < 12 ? "am" : "pm");

			return oss.str();
		}//end method

		// CLASS OPERATORS
		//----------------------
		
		/* Convert operation Julian date to Jd object */
		constexpr operator Jd() const { return Jd(jd()); }

		/* Assign operation Julian date from Jd */
		Julian& operator=(Jd const& jd) {
			//convert Jd to Julian calendar
			jd_to_julian(jd.jd(), year_, month_, day_, hour_, minute_, second_);

			return *this;
		}//end operator

		/* duration addition operator */
		Julian operator+(jd_t duration) const { return Julian(Jd(jd() + duration)); }

		/* duration subtraction/difference operator */
		Julian operator-(jd_t duration) const { return Julian(Jd(jd() - duration)); }

		/* Julian date comparison operators */
		constexpr bool operator==(Julian const& other) const { return jd() == other.jd(); } //equal to operator
		constexpr bool operator<(Julian const& other) const { return jd() < other.jd(); }	//less than operator
		constexpr bool operator<=(Julian const& other) const { return jd() <= other.jd(); }  //less than or equal operator
		constexpr bool operator>(Julian const& other) const { return jd() > other.jd(); }	//more than operator
		constexpr bool operator>=(Julian const& other) const { return jd() >= other.jd(); }	//more than or equal operator
		constexpr bool operator!=(Julian const& other) const { return !(*this == other); } //does not equal operator

		/* Addition operaton that adds months */
		Julian operator+(month_duration_t duration) const {
			year_t year = year_;
			month_t month = month_ + duration;

			//check if num months proceed into new year
			while (month > 12) {
				month -= 12;
				++year;
			}//end loop

			//check if num months proceed into previous year
			while (month < 1) {
				month += 12;
				--year;
			}//end loop

			//prevent invalid dates
			day_t day = day_;

			if (day > julian_days_in_month(month, is_julian_leapyear(year)))
				day = julian_days_in_month(month, is_julian_leapyear(year)); //if the day exceeds the destination month's length, adjust it to last valid day of motnh

			//return adjusted date
			return Julian(year, month, day, hour_, minute_, second_);

		}//end operation

		/* Month subtraction operator that utilized addition operator */
		Julian operator-(month_duration_t duration) const { return *this + (-duration); }

		/* Addition operator that adds whole years */
		Julian operator+(year_duration_t duration) const {

			//find destination year
			year_t year = year_ + duration.count;

			//preserve original month & day
			month_t month = month_;
			day_t day = day_;

			//prevent invalid dates
			if (day > julian_days_in_month(month, is_julian_leapyear(year)))
				day = julian_days_in_month(month, is_julian_leapyear(year));

			//return adjusted date 
			return Julian(year, month, day, hour_, minute_, second_);

		}//end operator

		/* Year subtraction operaetor that uses the + operator utilized previously */
		Julian operator-(year_duration_t duration) const { return *this + year_duration_t{ -duration.count }; }

	}; //end Julian Class

	/* Julian date difference operator */
	constexpr jd_t operator-(Julian const& lhs, Julian const& rhs) { return lhs.jd() - rhs.jd(); }

	/* Output stream operator */
	inline std::ostream& operator<<(std::ostream& os, Julian const& j) { return os << j.to_string(); }

	// Julian element functions for all time types
	//-------------------------------------------------
	constexpr year_t year(Julian const& j) { return j.year(); }
	constexpr month_t month(Julian const& j) { return j.month(); }
	constexpr day_t day(Julian const& j) { return j.day(); }
	constexpr hour_t hour(Julian const& j) { return j.hour(); }
	constexpr minute_t minute(Julian const& j) { return j.minute(); }
	constexpr second_t second(Julian const& j) { return j.second(); }

	//MIXED-CLASS OPERATIONS
	//-------------------------------------------------

	/* Jd/Gregorian - difference operator */
	constexpr jd_t operator-(Jd const& lhs, Gregorian const& rhs) { return lhs.jd() - rhs.jd(); }
	constexpr jd_t operator-(Gregorian const& lhs, Jd const& rhs) { return lhs.jd() - rhs.jd(); }

	/* Julian/Gregorian - difference operator */
	constexpr jd_t operator-(Julian const& lhs, Gregorian const& rhs) { return lhs.jd() - rhs.jd(); }
	constexpr jd_t operator-(Gregorian const& lhs, Julian const& rhs) { return lhs.jd() - rhs.jd(); }

	/* Gregorian/Julian comparison operators */
	constexpr bool operator==(Gregorian const& g, Julian const& j) { return g.jd() == j.jd(); }
	constexpr bool operator==(Julian const& j, Gregorian const& g) { return j.jd() == g.jd(); }

	constexpr bool operator!=(Gregorian const& g, Julian const& j) { return !(g == j); }
	constexpr bool operator!=(Julian const& j, Gregorian const& g) { return !(j == g); }

	constexpr bool operator<(Gregorian const& g, Julian const& j) { return g.jd() < j.jd(); }
	constexpr bool operator<(Julian const& j, Gregorian const& g) { return j.jd() < g.jd(); }

	constexpr bool operator<=(Gregorian const& g, Julian const& j) { return g.jd() <= j.jd(); }
	constexpr bool operator<=(Julian const& j, Gregorian const& g) { return j.jd() <= g.jd(); }

	constexpr bool operator>(Gregorian const& g, Julian const& j) { return g.jd() > j.jd(); }
	constexpr bool operator>(Julian const& j, Gregorian const& g) { return j.jd() > g.jd(); }

	constexpr bool operator>=(Gregorian const& g, Julian const& j) { return g.jd() >= j.jd(); }
	constexpr bool operator>=(Julian const& j, Gregorian const& g) { return j.jd() >= g.jd(); }

	/* Jd/Gregorian - comparison operators */
	constexpr bool operator==(Gregorian const& g, Jd const& j) { return g.jd() == j.jd(); }
	constexpr bool operator==(Jd const& j, Gregorian const& g) { return j.jd() == g.jd(); }

	constexpr bool operator>(Gregorian const& g, Jd const& j) { return g.jd() > j.jd(); }
	constexpr bool operator>(Jd const& j, Gregorian const& g) { return j.jd() > g.jd(); }

	constexpr bool operator<(Gregorian const& g, Jd const& j) { return g.jd() < j.jd(); }
	constexpr bool operator<(Jd const& j, Gregorian const& g) { return j.jd() < g.jd(); }

	constexpr bool operator>=(Gregorian const& g, Jd const& j) { return g.jd() >= j.jd(); }
	constexpr bool operator>=(Jd const& j, Gregorian const& g) { return j.jd() >= g.jd(); }

	constexpr bool operator<=(Gregorian const& g, Jd const& j) { return g.jd() <= j.jd(); }
	constexpr bool operator<=(Jd const& j, Gregorian const& g) { return j.jd() <= g.jd(); }

	constexpr bool operator!=(Gregorian const& g, Jd const& j) { return !(g == j); }
	constexpr bool operator!=(Jd const& j, Gregorian const& g) { return !(j == g); }

	/* Jd/Julian comparison operators */
	constexpr bool operator==(Jd const& jd, Julian const& julian) { return jd.jd() == julian.jd(); }
	constexpr bool operator==(Julian const& julian, Jd const& jd) { return julian.jd() == jd.jd(); }

	constexpr bool operator!=(Jd const& jd, Julian const& julian) { return !(jd == julian); }

	constexpr bool operator!=(Julian const& julian, Jd const& jd) { return !(julian == jd); }

	constexpr bool operator<(Jd const& jd, Julian const& julian) { return jd.jd() < julian.jd(); }

	constexpr bool operator<(Julian const& julian, Jd const& jd) { return julian.jd() < jd.jd(); }

	constexpr bool operator<=(Jd const& jd, Julian const& julian) { return jd.jd() <= julian.jd(); }
	constexpr bool operator<=(Julian const& julian, Jd const& jd) { return julian.jd() <= jd.jd(); }

	constexpr bool operator>(Jd const& jd, Julian const& julian) { return jd.jd() > julian.jd(); }
	constexpr bool operator>(Julian const& julian, Jd const& jd) { return julian.jd() > jd.jd(); }

	constexpr bool operator>=(Jd const& jd, Julian const& julian) { return jd.jd() >= julian.jd(); }
	constexpr bool operator>=(Julian const& julian, Jd const& jd) { return julian.jd() >= jd.jd(); }

}//end of khronos