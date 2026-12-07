#pragma once

/*
khronos\timeofday.hpp
(c) Garth Santor
Created: 2015-09-22
Last Updated: 2015-09-22

Khronos library 'time-of-day' declarations.

Arian Rrafshi
October 2026
*/


#include <khronos/def.hpp>
#include <cmath>

namespace khronos {
	// LITERALS
	/* UDL - converts an 'AM' hour to 'military' hour. */
	constexpr hour_t operator"" _am(unsigned long long h) {
		return static_cast<hour_t>(h % 12);
	}//end function 


	/* UDL - converts an 'PM' hour to 'military' hour. */
	constexpr hour_t operator"" _pm(unsigned long long h) {
		return static_cast<hour_t>((h % 12) + 12);
	}//end function 
	

	/* Seconds per day. */
	constexpr int SECONDS_PER_DAY = 24 * 60 * 60;


	/* H:M:S.S to time-of-day [0.0..1.0) */
	constexpr tod_t hms_to_tod(hour_t h, minute_t m, second_t s) {
		return (static_cast<tod_t>(h * 3600 + m * 60) + s) / SECONDS_PER_DAY;
	}//end function 

	// convert hours, minutes, seconds to time-of-day [0.0..1.0)
	constexpr tod_t tod(hour_t h, minute_t m, second_t s) {
		return hms_to_tod(h, m, s);
	}//end function


	/**	Convert Time-of-day (TOD) to hours, minutes, seconds.  Civil days run from midnight to midnight.
		@param tod [in] a time-of-day [0..1)
		@param hours [out] 0-23
		@param minutes [out] 0-59
		@param seconds [out] [0.0..60.0)
		*/
	inline void tod_to_hms(tod_t tod, hour_t& hours, minute_t& minutes, second_t& seconds) {
		//round total seconds to nearest whole
		long long totalSec = static_cast<long long>(std::round(tod * SECONDS_PER_DAY));


		//extract all whole hours from the total seconds.
		hours = static_cast<hour_t>(totalSec / 3600);

		// find all minutes remaining.
		minutes = static_cast<minute_t>((totalSec % 3600) / 60);
		
		//find all remaining seconds
		seconds = static_cast<second_t>(totalSec % 60);
	}//end function

} // end-of-namespace khronos
