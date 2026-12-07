#pragma once

/**	@file khronos/Islamic_calendar.hpp
	@author Garth Santor
	@date 2013-09-19

	Islamic calendar class and functions.

	Arian Rrafshi
	October 2026
	*/

#include <khronos/calendar.hpp>
#include <khronos/julian_day.hpp>
#include <khronos/gregorian_calendar.hpp>
#include <string>
#include <sstream>
#include <iomanip>
#include <ostream>
#include <cmath>
#include <ctime>
#include <algorithm>

namespace khronos {

	//LITERALS & VALUES
	//----------------------------

	/* Islamic calendar epoch */
	constexpr jd_t ISLAMIC_EPOCH = 1948439.5L;

	/* Islamic month codes */
	enum islamic_month_codes {
		Muharram = 1,
		Safar,
		RabialAwwal,
		RabiathThani,
		JumadaUla,
		JumadatTania,
		Rajab,
		Shaban,
		Ramadan,
		Shawwal,
		DhulQadah,
		DhulHijja
	};


	// OPERATIONS
	//----------------------------

	/* Determine if Islamic year is a leap year */
	constexpr bool is_islamic_leapyear(year_t year) { return (11 * year + 14) % 30 < 11; }

	/* Get number of days in an Islamic month */
	constexpr day_t islamic_days_in_month(month_t month, bool isLeapYear) {
		if (month < 1 || month > 12)
			return 0;

		if (month % 2 == 1 || (month == 12 && isLeapYear))
			return 30;

		return 29;
	}//end function

	/* Get name of Islamic month */
	constexpr char const* islamic_month_name(month_t month) {

		//initialize month names
		constexpr char const* names[13] = {
			"",
			"Muharram",
			"Safar",
			"Rabi'al-Awwal",
			"Rabi'ath-Thani",
			"Jumada I-Ula",
			"Jumada t-Tania",
			"Rajab",
			"Sha'ban",
			"Ramadan",
			"Shawwal",
			"Dhu I-Qa'da",
			"Dhu I-Hijja"
		};

		//check if month is within valid range
		if (month < 1 || month > 12)
			return "";

		//return month name
		return names[month];

	}//end function


	/* Convert Islamic date to Julian Day */
	inline jd_t islamic_to_jd(year_t year, month_t month, day_t day) {

		//calculate Julian Day
		return day
			+ std::ceil(29.5L * (month - 1))
			+ (year - 1) * 354
			+ std::floor((3.0L + 11.0L * year) / 30.0L)
			+ ISLAMIC_EPOCH - 1;

	}//end function


	/* Convert Islamic date to Julian Day - Overload for time inclusion */
	inline jd_t islamic_to_jd(year_t year, month_t month, day_t day, hour_t hour, minute_t minute, second_t second) {

		//get date and time
		jd_t jd = islamic_to_jd(year, month, day);
		tod_t timeOfDay = hms_to_tod(hour, minute, second);

		//adjust for Islamic days running from noon to noon
		if (timeOfDay >= 0.5)
			timeOfDay -= 1;

		//return converted Julian Day
		return jd + timeOfDay;

	}//end function


	/* Convert Julian Day to Islamic date */
	inline void jd_to_islamic(jd_t jd, year_t& year, month_t& month, day_t& day) {

		//adjust JD to the Islamic calendar date
		jd_t dateJd = std::floor(jd) + 0.5L;

		//calculate Islamic year
		year = static_cast<year_t>(
			std::floor((30.0L * (dateJd - ISLAMIC_EPOCH) + 10646.0L) / 10631.0L)
			);

		//calculate Islamic month
		jd_t monthValue = std::ceil(
			(dateJd - (29.0L + islamic_to_jd(year, 1, 1))) / 29.5L
		) + 1;

		month = static_cast<month_t>(std::min(12.0L, monthValue));

		//calculate day of month
		day = static_cast<day_t>(dateJd - islamic_to_jd(year, month, 1) + 1);

	}//end function


	/* Convert Julian Day to Islamic date - Overload for time inclusion */
	inline void jd_to_islamic(jd_t jd, year_t& year, month_t& month, day_t& day,
		hour_t& hour, minute_t& minute, second_t& second) {

		//retrieve Islamic date
		jd_to_islamic(jd, year, month, day);

		//find the fractional day representing the time
		tod_t timeOfDay = (jd + 0.5L) - std::floor(jd + 0.5L);

		//convert fraction of day into hours, minutes, seconds
		tod_to_hms(timeOfDay, hour, minute, second);

	}//end function



	// CLASSES
	//-----------------------------

	class Islamic {
	private:

		year_t year_;
		month_t month_;
		day_t day_;
		hour_t hour_;
		minute_t minute_;
		second_t second_;

	public:

		// CONSTRUCTORS
		//---------------------

		//default constructor
		Islamic() {

			//get user's local time
			time_t utcTime = time(NULL);
			struct tm tmLocal;
			localtime_s(&tmLocal, &utcTime);

			//convert Gregorian date & time to Julian Day
			jd_t jd = gregorian_to_jd(
				year_t(tmLocal.tm_year) + 1900,
				month_t(tmLocal.tm_mon + 1),
				day_t(tmLocal.tm_mday),
				hour_t(tmLocal.tm_hour),
				minute_t(tmLocal.tm_min),
				second_t(tmLocal.tm_sec)
			);

			//convert Julian Day to Islamic calendar date
			jd_to_islamic(jd, year_, month_, day_, hour_, minute_, second_);

		}//end constructor


		//now_t constructor
		//this is here to include the time of day if needed
		Islamic(now_t mode) : Islamic() {
			if (mode == NOTIMEOFDAY) {

				//find the current Gregorian date at midnight
				jd_t today = std::floor(jd() + 0.5L) - 0.5L;

				//convert Gregorian midnight to Islamic date
				jd_to_islamic(today, year_, month_, day_, hour_, minute_, second_);

			}
		}//end constructor


		//three-arg constructor
		constexpr Islamic(year_t year, month_t month, day_t day)
			: year_(year), month_(month), day_(day), hour_(0), minute_(0), second_(0) {
		}


		//six-arg constructor
		constexpr Islamic(year_t year, month_t month, day_t day,
			hour_t hour, minute_t minute, second_t second)
			: year_(year), month_(month), day_(day),
			hour_(hour), minute_(minute), second_(second) {
		}


		//Julian Day constructor
		explicit Islamic(Jd const& jd)
			: year_(0), month_(0), day_(0), hour_(0), minute_(0), second_(0) {

			//convert Julian Day to Islamic calendar date
			jd_to_islamic(jd.jd(), year_, month_, day_, hour_, minute_, second_);

		}//end constructor


		// ACCESSORS
		//---------------------

		constexpr year_t year() const { return year_; }
		constexpr month_t month() const { return month_; }
		constexpr day_t day() const { return day_; }
		constexpr hour_t hour() const { return hour_; }
		constexpr minute_t minute() const { return minute_; }
		constexpr second_t second() const { return second_; }


		// METHODS
		//----------------------

		/* Returns the Islamic date's Julian Day equivalent */
		jd_t jd() const {
			return islamic_to_jd(year_, month_, day_, hour_, minute_, second_);
		}//end method


		/* Convert Islamic date & time to formatted string */
		std::string to_string() const {

			//initialize ostream
			std::ostringstream oss;

			//Islamic weekday names (0 = Sunday)
			constexpr char const* dayNames[7] = {
				"al-'ahad",
				"al-'ithnayn",
				"ath-thalatha",
				"al-'arb`a'",
				"al-khamis",
				"al-jum`a",
				"as-sabt"
			};

			//find weekday
			day_t weekday = static_cast<day_t>(utility::jwday(jd()));

			//convert 24 hour to 12 hour time
			hour_t displayHour = hour_ % 12;

			//if midnight, display as 12
			if (displayHour == 0)
				displayHour = 12;

			//display weekday, month, & day
			oss << dayNames[weekday] << ", "
				<< islamic_month_name(month_) << " "
				<< day_ << " " << year_;

			//display time with minute & second formatted to two digits
			oss << ", "
				<< displayHour << ":"
				<< std::setfill('0') << std::setw(2) << minute_ << ":"
				<< std::setw(2) << static_cast<int>(second_) << " ";

			//display AM or PM
			oss << (hour_ < 12 ? "am" : "pm");

			return oss.str();

		}//end method


		// CLASS OPERATORS
		//----------------------

		/* Convert Islamic date to Jd object */
		operator Jd() const { return Jd(jd()); }


		/* Assign Islamic date from Jd */
		Islamic& operator=(Jd const& jd) {

			//convert Julian Day to Islamic date
			jd_to_islamic(jd.jd(), year_, month_, day_, hour_, minute_, second_);

			return *this;

		}//end operator


		/* Duration addition operator */
		Islamic operator+(jd_t duration) const {
			return Islamic(Jd(jd() + duration));
		}//end operator


		/* Duration subtraction operator */
		Islamic operator-(jd_t duration) const {
			return Islamic(Jd(jd() - duration));
		}//end operator


		/* Addition operator that adds months */
		Islamic operator+(month_duration_t duration) const {

			year_t year = year_;
			month_t month = month_ + duration;

			//check if number of months proceeds into the next year
			while (month > 12) {
				month -= 12;
				++year;
			}//end loop

			//check if number of months proceeds into the previous year
			while (month < 1) {
				month += 12;
				--year;
			}//end loop

			//prevent invalid dates
			day_t day = day_;

			if (day > islamic_days_in_month(month, is_islamic_leapyear(year)))
				day = islamic_days_in_month(month, is_islamic_leapyear(year));

			//return adjusted date
			return Islamic(year, month, day, hour_, minute_, second_);

		}//end operator


		/* Month subtraction operator that uses the addition operator */
		Islamic operator-(month_duration_t duration) const {
			return *this + (-duration);
		}//end operator


		/* Addition operator that adds whole years */
		Islamic operator+(year_duration_t duration) const {

			//find destination year
			year_t year = year_ + duration.count;

			//preserve original month & day
			month_t month = month_;
			day_t day = day_;

			//prevent invalid dates
			if (day > islamic_days_in_month(month, is_islamic_leapyear(year)))
				day = islamic_days_in_month(month, is_islamic_leapyear(year));

			//return adjusted date
			return Islamic(year, month, day, hour_, minute_, second_);

		}//end operator


		/* Year subtraction operator that uses the addition operator */
		Islamic operator-(year_duration_t duration) const {
			return *this + year_duration_t{ -duration.count };
		}//end operator


		/* Islamic date comparison operators */
		bool operator==(Islamic const& other) const { return jd() == other.jd(); }
		bool operator!=(Islamic const& other) const { return !(*this == other); }
		bool operator<(Islamic const& other) const { return jd() < other.jd(); }
		bool operator<=(Islamic const& other) const { return jd() <= other.jd(); }
		bool operator>(Islamic const& other) const { return jd() > other.jd(); }
		bool operator>=(Islamic const& other) const { return jd() >= other.jd(); }

	}; //end islamic class



	// OPERATORS
	//-----------------------------

	/* Islamic date difference operator */
	inline jd_t operator-(Islamic const& lhs, Islamic const& rhs) {
		return lhs.jd() - rhs.jd();
	}

	/* Output stream operator */
	inline std::ostream& operator<<(std::ostream& os, Islamic const& date) {
		return os << date.to_string();
	}


	// Islamic element functions for all time types
	//-------------------------------------------------

	constexpr year_t year(Islamic const& i) { return i.year(); }
	constexpr month_t month(Islamic const& i) { return i.month(); }
	constexpr day_t day(Islamic const& i) { return i.day(); }
	constexpr hour_t hour(Islamic const& i) { return i.hour(); }
	constexpr minute_t minute(Islamic const& i) { return i.minute(); }
	constexpr second_t second(Islamic const& i) { return i.second(); }

}//end of khronos