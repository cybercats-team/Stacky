#ifndef STACKY_STDINT_H
#define STACKY_STDINT_H

/**
 * Stacky - A lightweight container library for embedded projects
 * Copyright (C) 2026  cybercats-team <alexcyberneticist@gmail.com>.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://gnu.org>.
 */

 // 1. Microcontrollers with C99/C11 <stdint.h> (AVR, Arduino, STM32/ARM, ESP32/ESP8266, RISC-V)
 //    Checked BEFORE desktop compilers because avr-g++ and arm-none-eabi-g++ define __GNUC__.
#if defined(__AVR__) || defined(ARDUINO) || defined(__arm__) || defined(__thumb__) || \
    defined(ESP_PLATFORM) || defined(ESP8266) || defined(__riscv)
#define STACKY_NO_VIRTUAL_DTOR
#include <stdint.h>
#include <stddef.h>

// 2. Desktop / Hosted Compilers for PC unit tests (GCC, Clang, MSVC, Intel, MinGW, etc.)
#elif defined(_MSC_VER) || defined(__GNUC__) || defined(__clang__) || \
      defined(__INTEL_COMPILER) || (defined(__STDC_HOSTED__) && (__STDC_HOSTED__ == 1))
#include <cstdint>
#include <cstddef>
#include <stdint.h>
#include <stddef.h>

// 3. Fallback for bare-metal / custom toolchains without standard C headers
#else
#define STACKY_NO_VIRTUAL_DTOR
using int8_t = signed char;
using uint8_t = unsigned char;
using int16_t = short;
using uint16_t = unsigned short;
using int32_t = long;
using uint32_t = unsigned long;
using int64_t = long long;
using uint64_t = unsigned long long;
using size_t = decltype(sizeof(0));
#endif

// Define float_t and double_t only if <math.h> / <cmath> hasn't already defined them
#ifndef FLT_EVAL_METHOD
#if (defined(__FLT_EVAL_METHOD__) && (__FLT_EVAL_METHOD__ == 2)) || \
        (defined(_M_IX86) && (!defined(_M_IX86_FP) || (_M_IX86_FP < 2)))
using float_t = long double;
using double_t = long double;
#else
using float_t = float;
using double_t = double;
#endif
#endif

#endif // STACKY_STDINT_H