#pragma once

/**	@file vulcan_calendar.hpp
	@author Garth Santor
	@date 2014-09-29

	Vulcan calendar class and functions.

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

	/* Vulcan calendar epoch */
	constexpr jd_t VULCAN_EPOCH = 173651.6L;

	/* Vulcan month codes */
	enum vulcan_month_codes {
		Zat = 1,
		Druh,
		KriBrax,
		reTKhutai,
		TkeKhuti,
		Khuti,
		TaKrat,
		KriLior,
		Etkhior,
		Tlakht,
		TkeTas,
		Tasmeen
	};


	// OPERATIONS
	//----------------------------

	/* Get number of days in a Vulcan month */
	constexpr day_t vulcan_days_in_month() { return 21; }

	/* Get name of Vulcan month */
	constexpr char const* vulcan_month_name(month_t month) {

		//initialize month names
		constexpr char const* names[13] = {
			"",
			"Z'at",
			"D'ruh",
			"K'riBrax",
			"re'T'Khutai",
			"T'keKhuti",
			"Khuti",
			"Ta'Krat",
			"K'ri'lior",
			"et'khior",
			"T'lakht",
			"T'ke'Tas",
			"Tasmeen"
		};

		//check if month is within valid range
		if (month < 1 || month > 12)
			return "";

		//return month name
		return names[month];

	}//end function


	/* Convert Vulcan date to Julian Day */
	constexpr jd_t vulcan_to_jd(year_t year, month_t month, day_t day) {

		//calculate total Vulcan days
		jd_t vulcanDays = static_cast<jd_t>((year - 1) * 252
			+ (month - 1) * 21
			+ (day - 1));

		//convert Vulcan days into Earth days
		return VULCAN_EPOCH + vulcanDays * (266.4L / 252.0L);

	}//end function


	/* Convert Vulcan date to Julian Day - Overload for time inclusion */
	constexpr jd_t vulcan_to_jd(year_t year, month_t month, day_t day,
		hour_t hour, minute_t minute, second_t second) {

		//calculate Vulcan date
		jd_t jd = vulcan_to_jd(year, month, day);

		//convert Vulcan time into a fraction of a Vulcan day
		jd_t timeUnits = second + 54.0L * (minute + 54.0L * hour);
		jd_t timeOfDay = timeUnits / (18.0L * 54.0L * 54.0L);

		//convert Vulcan time into Earth days
		jd += timeOfDay * (266.4L / 252.0L);

		return jd;

	}//end function


	/* Convert Julian Day to Vulcan date - Overload for time inclusion */
	inline void jd_to_vulcan(jd_t jd, year_t& year, month_t& month, day_t& day,
		hour_t& hour, minute_t& minute, second_t& second) {

		//convert Julian Day into total Vulcan days
		jd_t totalVulcanDays = (jd - VULCAN_EPOCH) / (266.4L / 252.0L);

		//find the whole Vulcan day, allowing for floating-point precision
		jdn_t wholeDays = static_cast<jdn_t>(std::floor(totalVulcanDays + 0.0000000001L));

		//find the remaining fraction of the Vulcan day
		jd_t timeOfDay = totalVulcanDays - wholeDays;

		//correct any tiny negative rounding error
		if (timeOfDay < 0)
			timeOfDay = 0;

		//calculate Vulcan year
		year = static_cast<year_t>(std::floor(static_cast<jd_t>(wholeDays) / 252.0L)) + 1;

		//find day within the Vulcan year
		jdn_t dayOfYear = wholeDays - (year - 1) * 252;

		//calculate month and day
		month = static_cast<month_t>(dayOfYear / 21 + 1);
		day = static_cast<day_t>(dayOfYear % 21 + 1);

		//convert fractional Vulcan day into Vulcan hours
		jd_t totalHours = timeOfDay * 18.0L;
		hour = static_cast<hour_t>(std::floor(totalHours));

		//convert remaining fraction into Vulcan minutes
		jd_t totalMinutes = (totalHours - hour) * 54.0L;
		minute = static_cast<minute_t>(std::floor(totalMinutes));

		//convert remaining fraction into Vulcan seconds
		second = (totalMinutes - minute) * 54.0L;

	}//end function


	/* Convert Julian Day to Vulcan date */
	inline void jd_to_vulcan(jd_t jd, year_t& year, month_t& month, day_t& day) {

		//retrieve Vulcan date and discard time
		hour_t hour;
		minute_t minute;
		second_t second;

		jd_to_vulcan(jd, year, month, day, hour, minute, second);

	}//end function



	// CLASSES
	//-----------------------------

	class Vulcan {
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
		Vulcan() {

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

			//convert Julian Day to Vulcan calendar date
			jd_to_vulcan(jd, year_, month_, day_, hour_, minute_, second_);

		}//end constructor


		//three-arg constructor
		constexpr Vulcan(year_t year, month_t month, day_t day)
			: year_(year), month_(month), day_(day),
			hour_(0), minute_(0), second_(0) {
		}


		//six-arg constructor
		constexpr Vulcan(year_t year, month_t month, day_t day,
			hour_t hour, minute_t minute, second_t second)
			: year_(year), month_(month), day_(day),
			hour_(hour), minute_(minute), second_(second) {
		}


		//Julian Day constructor
		explicit Vulcan(Jd const& jd)
			: year_(0), month_(0), day_(0),
			hour_(0), minute_(0), second_(0) {

			//convert Julian Day to Vulcan calendar date
			jd_to_vulcan(jd.jd(), year_, month_, day_, hour_, minute_, second_);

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

		/* Returns the Vulcan date's Julian Day equivalent */
		constexpr jd_t jd() const {
			return vulcan_to_jd(year_, month_, day_, hour_, minute_, second_);
		}//end method


		/* Convert Vulcan date & time to formatted string */
		std::string to_string() const {

			//initialize ostream
			std::ostringstream oss;

			//display month, day, and year
			oss << vulcan_month_name(month_) << " "
				<< day_ << ", "
				<< year_ << " ";

			//display Vulcan time
			oss << hour_ << ":"
				<< std::setfill('0') << std::setw(2) << minute_ << ":"
				<< std::setw(2) << static_cast<int>(second_);

			return oss.str();

		}//end method


		// CLASS OPERATORS
		//----------------------

		/* Convert operation Vulcan date to Jd object */
		constexpr operator Jd() const { return Jd(jd()); }


		/* Assign operation Vulcan date from Jd */
		Vulcan& operator=(Jd const& jd) {

			//convert Jd to Vulcan calendar
			jd_to_vulcan(jd.jd(), year_, month_, day_, hour_, minute_, second_);

			return *this;

		}//end operator


		/* Duration addition operator */
		Vulcan operator+(jd_t duration) const {
			return Vulcan(Jd(jd() + duration));
		}//end operator


		/* Duration subtraction operator */
		Vulcan operator-(jd_t duration) const {
			return Vulcan(Jd(jd() - duration));
		}//end operator


		/* Addition operator that adds months */
		Vulcan operator+(month_duration_t duration) const {

			//find destination month
			year_t year = year_;
			month_t month = month_ + duration;

			//check if months proceed into the next year
			while (month > 12) {
				month -= 12;
				++year;
			}//end loop

			//check if months proceed into the previous year
			while (month < 1) {
				month += 12;
				--year;
			}//end loop

			//return adjusted date
			return Vulcan(year, month, day_, hour_, minute_, second_);

		}//end operator


		/* Month subtraction operator that uses the addition operator */
		Vulcan operator-(month_duration_t duration) const {
			return *this + (-duration);
		}//end operator


		/* Addition operator that adds whole years */
		Vulcan operator+(year_duration_t duration) const {

			//find destination year
			year_t year = year_ + duration.count;

			//return adjusted date
			return Vulcan(year, month_, day_, hour_, minute_, second_);

		}//end operator


		/* Year subtraction operator that uses the addition operator */
		Vulcan operator-(year_duration_t duration) const {
			return *this + year_duration_t{ -duration.count };
		}//end operator


		/* Vulcan date comparison operators */
		constexpr bool operator==(Vulcan const& other) const { return jd() == other.jd(); }
		constexpr bool operator!=(Vulcan const& other) const { return !(*this == other); }
		constexpr bool operator<(Vulcan const& other) const { return jd() < other.jd(); }
		constexpr bool operator<=(Vulcan const& other) const { return jd() <= other.jd(); }
		constexpr bool operator>(Vulcan const& other) const { return jd() > other.jd(); }
		constexpr bool operator>=(Vulcan const& other) const { return jd() >= other.jd(); }

	}; //end Vulcan Class



	// OPERATORS
	//-----------------------------

	/* Vulcan date difference operator */
	constexpr jd_t operator-(Vulcan const& lhs, Vulcan const& rhs) {
		return lhs.jd() - rhs.jd();
	}

	/* Output stream operator */
	inline std::ostream& operator<<(std::ostream& os, Vulcan const& date) {
		return os << date.to_string();
	}


	// Vulcan element functions for all time types
	//-------------------------------------------------

	constexpr year_t year(Vulcan const& v) { return v.year(); }
	constexpr month_t month(Vulcan const& v) { return v.month(); }
	constexpr day_t day(Vulcan const& v) { return v.day(); }
	constexpr hour_t hour(Vulcan const& v) { return v.hour(); }
	constexpr minute_t minute(Vulcan const& v) { return v.minute(); }
	constexpr second_t second(Vulcan const& v) { return v.second(); }


}//end of khronos