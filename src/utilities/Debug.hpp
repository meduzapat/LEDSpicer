/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 4; tab-width: 4 -*-  */
/**
 * @file      Debug.hpp
 * @since     Dec 3, 2026
 * @author    Patricio A. Rossi (MeduZa)
 *
 * @copyright Copyright © 2026 Patricio A. Rossi (MeduZa)
 *
 * @copyright LEDSpicer is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * @copyright LEDSpicer is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details.
 *
 * @copyright You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */


#include "Defaults.hpp"

#pragma once

/// Prints one complete line to the terminal, formatted in its own stream.
#define DEBUG_PRINT(...) {std::ostringstream ss; ss << __VA_ARGS__; cout << ss.str() << endl;}

#ifdef DEBUG_ACTORS
	#define DebugActors(...)       DEBUG_PRINT(__VA_ARGS__)
	#define DebugActorsAppend(...) {debugLine << __VA_ARGS__;}
	#define DebugActorsFlush()     {DEBUG_PRINT("Actor " << actorNumber << ": " << debugLine.str()); debugLine = std::ostringstream();}
#else
	#define DebugActors(...)       {}
	#define DebugActorsAppend(...) {}
	#define DebugActorsFlush()     {}
#endif

#ifdef DEBUG_INPUTS
	#define DebugInputs(...) DEBUG_PRINT(__VA_ARGS__)
#else
	#define DebugInputs(...) {}
#endif

#ifdef DEBUG_DEVICES
	#define DebugDevices(...) DEBUG_PRINT(__VA_ARGS__)
#else
	#define DebugDevices(...) {}
#endif

#ifdef DEBUG_CORE
	#define DebugCore(...) DEBUG_PRINT(__VA_ARGS__)
#else
	#define DebugCore(...) {}
#endif

#ifdef BENCHMARK
	#define BenchmarkStart(timer)      const auto timer {std::chrono::steady_clock::now()}
	#define BenchmarkEnd(timer, label) DEBUG_PRINT(label << ": " << std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - timer).count() << "us")
#else
	#define BenchmarkStart(timer)      {}
	#define BenchmarkEnd(timer, label) {}
#endif
