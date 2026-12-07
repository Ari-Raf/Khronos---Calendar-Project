#pragma once
/*
khronos\gregorian_calendar.hpp
(c) Garth Santor
Created: 2015-09-22
Last Updated: 2015-09-22

Khronos library 'Gregorian calendar' declarations.

Arian Rrafshi
October 2026
*/


#include <khronos/def.hpp>
#include <khronos/calendar.hpp>
#include <khronos/julian_day.hpp>
#include <string>
#include <sstream>
#include <iomanip>
#include <ostream>
#include <ctime>
#include <cmath>

namespace khronos {
	// LITERALS
	/* UDL - converts a Gregorian year CE to an astronomical Gregorian year. */
	constexpr year_t operator"" _CE(unsigned long long year) {
		return static_cast<year_t>(year);
	}

	/* UDL - converts a Gregorian year BCE to an astronomical Gregorian year. */
	constexpr year_t operator"" _BCE(unsigned long long year) {
		return -static_cast<year_t>(year - 1);
	}
	


	// VALUES
	constexpr jd_t GREGORIAN_EPOCH = 1721425.5;


	// OPERATIONS
	/**	Leap year test for Proleptic Gregorian Calendar.
		@return 'true' if leap year, 'false' if not.
		@param year [in] Astronomical Gregorian year (1 CE = 1, 1 BCE = 0, 2 BCE = -1, etc.)
		*/
	constexpr bool is_gregorian_leapyear(year_t year) {
		return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
	}//end function

	/** Provide the number of days in the month of the Gregorian Calendar. */
	constexpr day_t gregorian_days_in_month(month_t month, bool isLeapYear) {
		return civil::days_in_month(month, isLeapYear);
	}


	/** Provide the name of the given month in the Gregorian calendar. */
	constexpr char const* gregorian_month_name(month_t month) {
		return civil::month_name_long(month);
	}


	/** Provide the short name of the given month in the Gregorian calendar. */
	constexpr char const* gregorian_short_month_name(month_t month) {
		return civil::month_name_short(month);
	}

	/* floor division */
	/* we use this to get aroundd for negative years. */
	constexpr year_t floor_div(year_t num, year_t denom) {
		year_t quotient = num / denom;
		year_t remainder = num % denom;

		//if remainder is negatiev, subtract 1 from quotient, if not, keep quotient
		return (remainder < 0) ? quotient - 1 : quotient;
	}//end function

	/* convert Julian Date to Julian Day Num */
	inline jdn_t jd_to_jdn(jd_t jd) {
		return static_cast<jdn_t>(std::floor(jd + 0.5L));
	}//end conversion

	/* Converting Gregorian date to Julian Date */
	constexpr jd_t gregorian_to_jd(year_t year, month_t month, day_t day) {
		//jan & feb are previous year months
		if (month <= 2) {
			year -= 1;
			month += 12;
		}//end check

		//correct for leap years
		year_t century = floor_div(year, 100);
		year_t correction = 2 - century + floor_div(century, 4);

		//calculate julian date
		return static_cast<jd_t>(
			static_cast<year_t>(365.25L * (year + 4716))
			+ static_cast<year_t>(30.6001L * (month + 1))
			+ day + correction - 1524.5L
			);
	}//end conversion

	/* Converting Gregorian date to Julian Date - overloaded for date & time */
	constexpr jd_t gregorian_to_jd(year_t year, month_t month, day_t day, hour_t hour, minute_t minute, second_t second) {
		//convert date
		jd_t jd = gregorian_to_jd(year, month, day);

		//get fractional day & call conversion to hour/minute/second
		tod_t timeOfDay = hms_to_tod(hour, minute, second);

		//return values
		return jd + timeOfDay;
	}//end conversion overload

	/* converting Julian Date to Gregorian Date */
	inline void jd_to_gregorian(jd_t jd, year_t& year, month_t& month, day_t& day) {
		//find the julian day number
		jdn_t j = jd_to_jdn(jd);

		//apply formula
		jdn_t a = j + 32044,
			b = (4 * a + 3) / 146097,
			c = a - (146097 * b) / 4,
			d = (4 * c + 3) / 1461,
			e = c - (1461 * d) / 4,
			m = (5 * e + 2) / 153;

		//calculate the gregorian day/month/year
		day = static_cast<day_t>(e - (153 * m + 2) / 5 + 1);
		month = static_cast<month_t>(m + 3 - 12 * (m / 10));
		year = static_cast<year_t>(100 * b + d - 4800 + m / 10);

	}//end conversion

	/* convert Julian Date to Gregorian Date - Overloaded for date & time */
	inline void jd_to_gregorian(jd_t jd, year_t& year, month_t& month, day_t& day, hour_t& hour, minute_t& minute, second_t& second) {
		//call the prevous version to get the day/month/year
		jd_to_gregorian(jd, year, month, day);

		//get fractional day & call conversion to hour/minute/second
		tod_t timeOfDay = (jd + 0.5L) - std::floor(jd + 0.5L);
		tod_to_hms(timeOfDay, hour, minute, second);

	}//end overload conversion

	// CLASSES
	// --------------------------------------------------------------------------------------

	/**	Proleptic Gregorian Calendar Date class. */
	class Gregorian {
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
		Gregorian() {
			//get the user's local time
			time_t utcTime = time(NULL);
			struct tm tmLocal;
			localtime_s(&tmLocal, &utcTime);

			year_ = year_t(tmLocal.tm_year) + 1900; //adding 1900 to get accurate year
			month_ = month_t(tmLocal.tm_mon) + 1; //adding 1 to get accurate month
			day_ = day_t(tmLocal.tm_mday);
			hour_ = hour_t(tmLocal.tm_hour);
			minute_ = minute_t(tmLocal.tm_min);
			second_ = second_t(tmLocal.tm_sec);
		}//end constructo

		//now_t constructor
		//this is here to include the time of day if needed
		Gregorian(now_t mode) : Gregorian() {
			if (mode == NOTIMEOFDAY) {
				hour_ = 0;
				minute_ = 0;
				second_ = 0;
			}
		}//end constructor

		// jd constructor
		Gregorian(Jd const& jd) : year_(0), month_(0), day_(0), hour_(0), minute_(0), second_(0) {
			jd_to_gregorian(jd.jd(), year_, month_, day_, hour_, minute_, second_);
		}//end constructor

		//three-arg constructor
		//initalizing the hour/minute/second to 0 as they are not called
		constexpr Gregorian(year_t year, month_t month, day_t day) : year_(year), month_(month), day_(day), hour_(0), minute_(0), second_(0) {}

		//six-arg constructor
		constexpr Gregorian(year_t year, month_t month, day_t day, hour_t hour, minute_t min, second_t sec) : year_(year), month_(month), day_(day), hour_(hour), minute_(min), second_(sec) {}


		// ACCESSORS
		// ---------------------
		constexpr year_t year() const { return year_; }
		constexpr month_t month() const { return month_; }
		constexpr day_t day() const { return day_; }
		constexpr hour_t hour() const { return hour_; }
		constexpr minute_t minute() const { return minute_; }
		constexpr second_t second() const { return second_; }

		// METHODS
		// ---------------------

		/* convert gregorian date & time to formatted string */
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
				<< gregorian_month_name(month_) << " "
				<< day_ << " ";

			//display year & era
			if (year_ > 0)
				oss << year_ << " CE";
			else
				oss << (1 - year_) << " BCE";

			//now displaying time with minute & sec formated to two digits
			oss << ", "
				<< displayHour << ":"
				<< std::setfill('0') << std::setw(2) << minute_ << ":"
				<< std::setw(2) << static_cast<int>(second_) << " ";
			
			//display if AM or PM
			oss << (hour_ < 12 ? "am" : "pm");

			return oss.str();

		}//end method
		
		/* convert gregorian date to julian date */
		constexpr jd_t jd() const { return gregorian_to_jd(year_, month_, day_, hour_, minute_, second_); }

		// CLASS OPERATORS
		// ---------------------
		constexpr day_t operator-(Gregorian const& other) const { return static_cast<day_t>(jd() - other.jd()); } //difference operator

		Gregorian operator+(jd_t duration) const { return Gregorian(Jd(jd() + duration)); } //gregorian addition modifer
		Gregorian operator-(jd_t duration) const { return Gregorian(Jd(jd() - duration)); } //gregorian difference modifier

		/* Addition operator that adds months */
		Gregorian operator+(month_duration_t duration) const {
			year_t year = year_;
			month_t month = month_ + duration;

			//check if num of month proceed into the next year
			while (month > 12) {
				month -= 12;
				++year;
			}//end loop

			//incase num of months proceed into previous year
			while (month < 1) {
				month += 12;
				--year;
			}//end loop

			//prevent invalid dates
			day_t day = day_;

			if (day > gregorian_days_in_month(month, is_gregorian_leapyear(year)))
				day = gregorian_days_in_month(month, is_gregorian_leapyear(year)); //if the day exceeds the destination month's length, adjust it to last valid day of motnh

			//return the adjusted date
			return Gregorian(year, month, day, hour_, minute_, second_);

		}//end operator

		/* Month subtraction operator that uses the + operation utilized previously */
		Gregorian operator-(month_duration_t duration) const { return *this + (-duration); } 

		/* Addition operator that adds whole years */
		Gregorian operator+(year_duration_t duration) const {

			//find destination year
			year_t year = year_ + duration.count;

			//preserve original month & day
			month_t month = month_;
			day_t day = day_;

			//prevent invalid dates
			if (day > gregorian_days_in_month(month, is_gregorian_leapyear(year))) 
				day = gregorian_days_in_month(month, is_gregorian_leapyear(year));

			//return adjusted date 
			return Gregorian(year, month, day, hour_, minute_, second_);

		}//end operator

		/* Year subtraction operaetor that uses the + operator utilized previously */
		Gregorian operator-(year_duration_t duration) const { return *this + year_duration_t{ -duration.count }; }

		constexpr bool operator==(Gregorian const& other) const { return jd() == other.jd(); } //comparison operator
		operator Jd() const { return Jd(jd()); } // convert gregorian date to julian date
		constexpr bool operator<(Gregorian const& other) const { return jd() < other.jd(); }	//less than operator
		constexpr bool operator<=(Gregorian const& other) const { return jd() <= other.jd(); }  //less than or equal operator
		constexpr bool operator>(Gregorian const& other) const { return jd() > other.jd(); }	//more than operator
		constexpr bool operator>=(Gregorian const& other) const { return jd() >= other.jd(); }	//more than or equal operator

		/* assign julian day val to gregorian date operator */
		Gregorian& operator=(Jd const& jd) { 
			jd_to_gregorian(jd.jd(), year_, month_, day_, hour_, minute_, second_);
			return *this;
		}//end assignment operator

	}; //end gregorian class



	/* returns weekday for a gregorian date */
	inline civil_weekday_codes_long day_of_week(Gregorian const& date) {
		//first convert gregorian to julian
		jd_t jd = date.jd();

		//shift julian date so the day starts at midnight accordingly
		jdn_t jdn = static_cast<jdn_t>(jd_to_jdn(jd));

		//convert the jdn value to the according weekday
		return static_cast<civil_weekday_codes_long>((jdn % 7 + 7) % 7);

	}//end method

	/* overload of day_of_week, accepting a julian day */
	inline civil_weekday_codes_long day_of_week(jd_t jd) {
		//convert date to julian num
		jdn_t jdn = jd_to_jdn(jd);

		//convert the jdn value to the according weekday
		return static_cast<civil_weekday_codes_long>((jdn % 7 + 7) % 7);
	}//end method

	/* output stream operator for gregorian date */
	inline std::ostream& operator<<(std::ostream& os, Gregorian const& date) { return os << date.to_string(); }

	// Gregorian element functions for all time types
	//-------------------------------------------------
	constexpr year_t year(Gregorian const& g) { return g.year(); }
	constexpr month_t month(Gregorian const& g) { return g.month(); }
	constexpr day_t day(Gregorian const& g) { return g.day(); }
	constexpr hour_t hour(Gregorian const& g) { return g.hour(); }
	constexpr minute_t minute(Gregorian const& g) { return g.minute(); }
	constexpr second_t second(Gregorian const& g) { return g.second(); }

} // end-of-namespace khronos