#ifndef STDINT_H
#define STDINT_H

/**
* Stacky - A lightweight container library for embedded projects
* Copyright (C) 2026  cybercats-team <alexcyberneticist@gmail.com>.
*
* This program is free software: you can redistribute it and/or modify
* it under the terms of the GNU General Public License as published by
* the Free Software Foundation, either version 3 of the License, or
* (at your option) any later version.

* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
* GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public License
* along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#if defined(_MSC_VER) || defined(__GNUC__)
#include <cstdint>
#else
using int8_t   = signed char;
using uint8_t  = unsigned char;
using int16_t  = short;
using uint16_t = unsigned short;
using int32_t  = long;
using uint32_t = unsigned long;
using float_t  = float;
using double_t = double;
#endif

#endif
