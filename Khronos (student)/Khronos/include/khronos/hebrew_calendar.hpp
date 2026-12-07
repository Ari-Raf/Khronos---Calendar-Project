#pragma once

/**	@file khronos/hebrew_calendar.hpp
	@author Garth Santor
	@date 2013-09-26

	Hebrew calendar class.

	Arian Rrafshi
	October 2026
	*/

#include <khronos/julian_day.hpp>
#include <khronos/gregorian_calendar.hpp>
#include <khronos/calendar.hpp>
#include <khronos/islamic_calendar.hpp>
#include <string>
#include <sstream>
#include <iomanip>
#include <ostream>
#include <cmath>
#include <ctime>

namespace khronos {

	//LITERALS & VALUES
	//----------------------------

	/* Hebrew calendar epoch */
	constexpr jd_t HEBREW_EPOCH = 347995.5L;

	/* Hebrew month codes */
	enum hebrew_month_codes {
		Nisan = 1,
		Iyyar,
		Sivan,
		Tammuz,
		Av,
		Elul,
		Tishri,
		Heshvan,
		Kislev,
		Teveth,
		Shevat,
		Adar,
		Veadar
	};


	// OPERATIONS
	//----------------------------

	/* Determine if Hebrew year is a leap year */
	constexpr bool is_hebrew_leapyear(year_t year) {
		return (((7 * year + 1) % 19 + 19) % 19) < 7;
	}//end function


	/* Get number of months in a Hebrew year */
	constexpr month_t hebrew_months_in_year(year_t year) {
		return is_hebrew_leapyear(year) ? 13 : 12;
	}//end function


	/* Get name of Hebrew month */
	constexpr char const* hebrew_month_name(month_t month) {

		//initialize month names
		constexpr char const* names[14] = {
			"",
			"Nisan",
			"Iyyar",
			"Sivan",
			"Tammuz",
			"Av",
			"Elul",
			"Tishri",
			"Heshvan",
			"Kislev",
			"Teveth",
			"Shevat",
			"Adar",
			"Veadar"
		};

		//check if month is within valid range
		if (month < 1 || month > 13)
			return "";

		//return month name
		return names[month];

	}//end function


	/* Calculate Hebrew delay of week */
	inline jdn_t hebrew_delay_of_week(year_t year) {

		//calculate months elapsed
		jdn_t months = static_cast<jdn_t>(
			std::floor((235.0L * year - 234.0L) / 19.0L)
			);

		//calculate parts elapsed
		jdn_t parts = 12084 + 13753 * months;

		//calculate days elapsed
		jdn_t days = months * 29
			+ static_cast<jdn_t>(std::floor(static_cast<long double>(parts) / 25920.0L));

		//apply delay of week adjustment
		if ((3 * (days + 1)) % 7 < 3)
			++days;

		return days;

	}//end function


	/* Calculate Hebrew delay of adjacent year */
	inline day_t hebrew_delay_adjacent_year(year_t year) {

		//find previous, current, and next year delays
		jdn_t last = hebrew_delay_of_week(year - 1);
		jdn_t present = hebrew_delay_of_week(year);
		jdn_t next = hebrew_delay_of_week(year + 1);

		//initialize adjustment
		day_t days = 0;

		//check for adjacent year conditions
		if (next - present == 356)
			days = 2;

		if ((next - present != 356) && (present - last == 382))
			days = 1;

		return days;

	}//end function


	/* Forward declaration for Hebrew date conversion */
	inline jd_t hebrew_to_jd(year_t year, month_t month, day_t day);


	/* Get number of days in a Hebrew year */
	inline day_t hebrew_days_in_year(year_t year) {

		//calculate difference between consecutive Tishri dates
		return static_cast<day_t>(
			hebrew_to_jd(year + 1, Tishri, 1)
			- hebrew_to_jd(year, Tishri, 1)
			);

	}//end function


	/* Get number of days in a Hebrew month */
	inline day_t hebrew_days_in_month(year_t year, month_t month) {

		//check if month is within valid range
		if (month < 1 || month > hebrew_months_in_year(year))
			return 0;

		//months that always contain 29 days
		if (month == 2 || month == 4 || month == 6 || month == 10 || month == 13)
			return 29;

		//Adar has 29 days in a common year
		if (month == 12 && !is_hebrew_leapyear(year))
			return 29;

		//check Heshvan
		if (month == 8 && hebrew_days_in_year(year) % 10 != 5)
			return 29;

		//check Kislev
		if (month == 9 && hebrew_days_in_year(year) % 10 == 3)
			return 29;

		//all remaining months contain 30 days
		return 30;

	}//end function


	/* Convert Hebrew date to Julian Day */
	inline jd_t hebrew_to_jd(year_t year, month_t month, day_t day) {

		//check if month is within valid range
		if (month < 1 || month > hebrew_months_in_year(year))
			return 0;

		//calculate initial Julian Day
		jd_t jd = HEBREW_EPOCH
			+ hebrew_delay_of_week(year)
			+ hebrew_delay_adjacent_year(year)
			+ day + 1;

		//add remaining months from the previous Hebrew new year
		if (month < 7) {

			//add months 7 through the final month of the year
			for (month_t m = 7; m <= hebrew_months_in_year(year); ++m)
				jd += hebrew_days_in_month(year, m);

			//add months before the requested month
			for (month_t m = 1; m < month; ++m)
				jd += hebrew_days_in_month(year, m);

		}
		else {

			//add months between Tishri and the requested month
			for (month_t m = 7; m < month; ++m)
				jd += hebrew_days_in_month(year, m);

		}

		return jd;

	}//end function


	/* Convert Hebrew date to Julian Day - Overload for time inclusion */
	inline jd_t hebrew_to_jd(year_t year, month_t month, day_t day,
		hour_t hour, minute_t minute, second_t second) {

		//get date and time
		jd_t jd = hebrew_to_jd(year, month, day);
		tod_t timeOfDay = hms_to_tod(hour, minute, second);

		//adjust for Hebrew days running from noon to noon
		if (timeOfDay >= 0.5)
			timeOfDay -= 1;

		//return converted Julian Day
		return jd + timeOfDay;

	}//end function


	/* Convert Julian Day to Hebrew date */
	inline void jd_to_hebrew(jd_t jd, year_t& year, month_t& month, day_t& day) {

		//adjust JD to the Hebrew calendar date
		jd_t dateJd = std::floor(jd) + 0.5L;

		//estimate Hebrew year
		jdn_t count = static_cast<jdn_t>(
			std::floor(((dateJd - HEBREW_EPOCH) * 98496.0L) / 35975351.0L)
			);

		year = static_cast<year_t>(count - 1);
		year_t i = static_cast<year_t>(count);

		//move forward until the correct Hebrew year is found
		while (dateJd >= hebrew_to_jd(i, Tishri, 1)) {
			++year;
			++i;
		}

		//move backward if the initial estimate was too high
		while (dateJd < hebrew_to_jd(year, Tishri, 1))
			--year;

		//determine the first month to search
		month_t first = Nisan;

		if (dateJd < hebrew_to_jd(year, Nisan, 1))
			first = Tishri;

		//find the correct Hebrew month
		month = first;

		while (dateJd > hebrew_to_jd(year, month,
			hebrew_days_in_month(year, month))) {
			++month;
		}

		//find the day of the month
		day = static_cast<day_t>(
			std::floor(dateJd - hebrew_to_jd(year, month, 1) + 1)
			);

	}//end function


	/* Convert Julian Day to Hebrew date - Overload for time inclusion */
	inline void jd_to_hebrew(jd_t jd, year_t& year, month_t& month, day_t& day,
		hour_t& hour, minute_t& minute, second_t& second) {

		//retrieve Hebrew date
		jd_to_hebrew(jd, year, month, day);

		//find the fractional day representing the time
		tod_t timeOfDay = (jd + 0.5L) - std::floor(jd + 0.5L);

		//convert fraction of day into hours, minutes, seconds
		tod_to_hms(timeOfDay, hour, minute, second);

	}//end function



	// CLASSES
	//-----------------------------

	class Hebrew {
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
		Hebrew() {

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

			//convert Julian Day to Hebrew calendar date
			jd_to_hebrew(jd, year_, month_, day_, hour_, minute_, second_);

		}//end constructor


		//now_t constructor
		//this is here to include the time of day if needed
		Hebrew(now_t mode) : Hebrew() {
			if (mode == NOTIMEOFDAY) {

				//find the current Gregorian date at midnight
				jd_t today = std::floor(jd() + 0.5L) - 0.5L;

				//convert Gregorian midnight to Hebrew date
				jd_to_hebrew(today, year_, month_, day_, hour_, minute_, second_);

			}
		}//end constructor


		//three-arg constructor
		constexpr Hebrew(year_t year, month_t month, day_t day)
			: year_(year), month_(month), day_(day),
			hour_(0), minute_(0), second_(0) {
		}


		//six-arg constructor
		constexpr Hebrew(year_t year, month_t month, day_t day,
			hour_t hour, minute_t minute, second_t second)
			: year_(year), month_(month), day_(day),
			hour_(hour), minute_(minute), second_(second) {
		}


		//Julian Day constructor
		explicit Hebrew(Jd const& jd)
			: year_(0), month_(0), day_(0),
			hour_(0), minute_(0), second_(0) {

			//convert Julian Day to Hebrew calendar date
			jd_to_hebrew(jd.jd(), year_, month_, day_, hour_, minute_, second_);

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

		/* Returns the Hebrew date's Julian Day equivalent */
		jd_t jd() const {
			return hebrew_to_jd(year_, month_, day_, hour_, minute_, second_);
		}//end method


		/* Convert Hebrew date & time to formatted string */
		std::string to_string() const {

			//initialize ostream
			std::ostringstream oss;

			//convert 24 hour to 12 hour time
			hour_t displayHour = hour_ % 12;

			//if midnight, display as 12
			if (displayHour == 0)
				displayHour = 12;

			//display month, day, and year
			oss << hebrew_month_name(month_) << " "
				<< day_ << " "
				<< year_;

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

		/* Convert operation Hebrew date to Jd object */
		operator Jd() const { return Jd(jd()); }


		/* Assign operation Hebrew date from Jd */
		Hebrew& operator=(Jd const& jd) {

			//convert Jd to Hebrew calendar
			jd_to_hebrew(jd.jd(), year_, month_, day_, hour_, minute_, second_);

			return *this;

		}//end operator


		/* Duration addition operator */
		Hebrew operator+(jd_t duration) const {
			return Hebrew(Jd(jd() + duration));
		}//end operator


		/* Duration subtraction operator */
		Hebrew operator-(jd_t duration) const {
			return Hebrew(Jd(jd() - duration));
		}//end operator


		/* Hebrew date comparison operators */
		bool operator==(Hebrew const& other) const { return jd() == other.jd(); }
		bool operator!=(Hebrew const& other) const { return !(*this == other); }
		bool operator<(Hebrew const& other) const { return jd() < other.jd(); }
		bool operator<=(Hebrew const& other) const { return jd() <= other.jd(); }
		bool operator>(Hebrew const& other) const { return jd() > other.jd(); }
		bool operator>=(Hebrew const& other) const { return jd() >= other.jd(); }

	}; //end hebrew class



	// OPERATORS
	//-----------------------------

	/* Hebrew date difference operator */
	inline jd_t operator-(Hebrew const& lhs, Hebrew const& rhs) {
		return lhs.jd() - rhs.jd();
	}

	/* Output stream operator */
	inline std::ostream& operator<<(std::ostream& os, Hebrew const& date) {
		return os << date.to_string();
	}


	// Hebrew element functions for all time types
	//-------------------------------------------------

	constexpr year_t year(Hebrew const& h) { return h.year(); }
	constexpr month_t month(Hebrew const& h) { return h.month(); }
	constexpr day_t day(Hebrew const& h) { return h.day(); }
	constexpr hour_t hour(Hebrew const& h) { return h.hour(); }
	constexpr minute_t minute(Hebrew const& h) { return h.minute(); }
	constexpr second_t second(Hebrew const& h) { return h.second(); }

	//MIXED-CLASS OPERATIONS
	//-------------------------------------------------

	/* Islamic/Hebrew comparison operators */
	inline bool operator==(Islamic const& i, Hebrew const& h) { return i.jd() == h.jd(); }
	inline bool operator==(Hebrew const& h, Islamic const& i) { return h.jd() == i.jd(); }

}//end of khronos