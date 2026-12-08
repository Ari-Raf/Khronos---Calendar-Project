# Khronos – Multi-Calendar Date & Time Library (C++20)

A header-oriented C++20 library for representing dates and times and converting between six calendar systems: **Julian Day**, **Gregorian**, **Julian**, **Islamic**, **Hebrew**, and the fictional **Vulcan** calendar. All conversions go through a shared Julian Day representation, with time of day stored to one-second precision.

> Developed for **INFO-3140 Object-Oriented Analysis and Modeling** (Fall 2026), Fanshawe College.

**Unit test result: 99.8 / 100** (119 of 119 test phases enabled).

---

## Overview

Each calendar date in Khronos is stored internally as a **Julian Day (JD)** value, a continuous count of days in which the fractional part represents the time of day (`.0` = noon). Every calendar converts to and from `Jd`, so any two calendars can convert between each other through that common value, and arithmetic and comparisons behave the same way everywhere.

The library is built around value-type classes with operator overloading, `constexpr` conversion functions, and user-defined literals. A date reads naturally in code:

```cpp
using namespace khronos;

Gregorian launch(2026_CE, October, 30, 11_pm, 59, 59);
Gregorian later = launch + months(1);      // clamps to the last valid day
Jd jd = launch;                            // implicit conversion to Julian Day
Islamic hijri(jd);                         // convert to the Islamic calendar
std::cout << later.to_string();            // "Monday, November 30 2026 CE, 11:59:59 pm"
```

## Features

**`Jd` (Julian Day)**
- Default constructor set to the current time, accurate to the second
- Construction from a literal real value
- All seven relational operators, including the C++20 three-way comparison (`<=>`)
- Addition and subtraction of seconds, minutes, hours, days, weeks, and orbital years
- A difference operator between dates

**`Gregorian` and `Julian`**
- Date-only and date-plus-time constructors, plus a "now" default
- Month and year arithmetic with correct end-of-month and leap-day clamping (for example, Jan 31 + 1 month → Feb 29 in a leap year)
- `to_string()` with a full 12-hour time (e.g. `Friday, September 27 2013 CE, 11:05:03 am`)
- Supporting functions: leap-year tests, days in month, month names, `CE`/`BCE` and `am`/`pm` user-defined literals

**`Islamic`, `Hebrew`, `Vulcan`**
- Two-way conversion algorithms to and from Julian Day
- Full class interfaces equivalent to `Gregorian` (constructors, arithmetic, relational operators, `to_string()`)
- Calendar-specific rules such as the Hebrew leap month and variable year lengths, and Islamic lunar months

## Technologies

- C++20 (`<=>`, `constexpr`, user-defined literals)
- Visual Studio 2026 (MSVC v145)
- GATS unit-test framework (provided by the course)

## Project Structure

```
Khronos (student)/
├── Khronos/
│   ├── include/khronos/   # Calendar class and conversion headers
│   │   ├── julian_day.hpp, timeofday.hpp
│   │   ├── gregorian_calendar.hpp, julian_calendar.hpp
│   │   └── islamic_calendar.hpp, hebrew_calendar.hpp, vulcan_calendar.hpp
│   ├── libsrc/            # Compilation units
│   └── ut/                # Unit tests (provided, not modified)
└── gatslib/               # Test framework (provided)
```

## Getting Started

1. Open `Khronos (student).slnx` in Visual Studio 2026.
2. Build the solution (x64).
3. Run the `Khronos` project to execute the unit-test suite. Results are written to `gats-test-log-file.txt`.

Test phases can be turned on or off in `Khronos/ut/ut_Khronos.hpp`.

## Skills Demonstrated

- Object-oriented design of a family of related value types around a shared abstraction
- Operator overloading and modern C++20 features (`<=>`, `constexpr`, UDLs)
- Turning published calendrical algorithms into correct, tested code
- Edge-case handling: leap years, month clamping, BCE/astronomical year numbering, fractional-day time
- Test-driven development against an existing unit-test suite

## Acknowledgements

This project was completed as a course assignment taught by **Professors Garth Santor and Janice Manning**. **Professor Garth Santor** provided the project framework: the library skeleton and file layout, the `Jd` class foundation (© Garth Santor / Trinh Han), the GATS unit-test framework, and the complete unit-test suite. The unit tests were not modified.

**My contributions:** time-of-day support, the full `Gregorian` and `Julian` class implementations (including month and year arithmetic and formatting), the Islamic, Hebrew, and Vulcan conversion algorithms, and their complete class implementations.

## Author

**Arian Rrafshi**
