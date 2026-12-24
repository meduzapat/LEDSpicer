/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 4; tab-width: 4 -*-  */
/**
 * @file      Color.hpp
 * @since     Jun 22, 2018
 * @author    Patricio A. Rossi (MeduZa)
 *
 * @copyright Copyright © 2018 - 2026 Patricio A. Rossi (MeduZa)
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

#include "Error.hpp"

#pragma once

#define Color_Random "Random"
#define Color_On     "On"
#define Color_Off    "Off"

/// Channel difference that is hard to see.
#define COLOR_TOLERANCE 32

namespace LEDSpicer::Utilities {

/**
 * LEDSpicer::Color
 *
 * Handles a RGB Color.
 */
class Color {

public:

	/**
	 * Filter types for color operations.
	 *
	 * Normal:   Overwrites the background color.
	 * Combine:  Blends with the background using transition.
	 * Mask:     Covers the background using monochrome mask.
	 * Invert:   Inverts current color relative to input (clamped).
	 * Subtract: Subtracts input from current (wraps on underflow).
	 * Add:      Adds input to current (wraps on overflow).
	 * Max:      Keeps brightest channel from both colors.
	 * Min:      Keeps darkest channel from both colors.
	 * Multiply: Tints current color by input.
	 */
	enum class Filters : uint8_t {Normal, Combine, Mask, Invert, Add, Subtract, Max, Min, Multiply};

	enum Channels : uint8_t {Red, Green, Blue};

	/**
	 * Creates a new Color class (black color).
	 */
	Color() = default;

	/**
	 * Creates a new Color class from RGB independent values.
	 * @param r
	 * @param g
	 * @param b
	 */
	Color(uint8_t r, uint8_t g, uint8_t b) : r(r), g(g), b(b) {}

	/**
	 * Creates a new Color class from a color name from the color list.
	 * @param color
	 */
	Color(const string& color);

	/**
	 * Creates a new color class from a hex or dec color format.
	 * @param color
	 * @param format
	 */
	Color(const string& color, const string& format);

	virtual ~Color() = default;

	/**
	 * Compare same color.
	 * @param other
	 * @return
	 */
	bool operator==(const Color& other) const;

	/**
	 * Compare different Colors.
	 * @param other
	 * @return
	 */
	bool operator!=(const Color& other) const;

	/**
	 * Checks if two colors look alike.
	 * @param other
	 * @param tolerance maximum difference per channel.
	 * @return
	 */
	bool isClose(const Color& other, uint8_t tolerance = COLOR_TOLERANCE) const;

	void setR(uint8_t color);
	void setG(uint8_t color);
	void setB(uint8_t color);

	void set(uint8_t r, uint8_t g, uint8_t b);

	void set(uint32_t color);

	/**
	 * Sets the color from an hex(ex FFFFFF) or dec (ex: 255,255,255) string.
	 * TODO: implement dec if needed.
	 * @param color
	 * @param format true for hex (not used yet), false for dec.
	 */
	void set(const string& color, bool formatHex);
	void set(const string& color);
	void set(const Color& color);

	/**
	 * Applies a color with a filter.
	 * @param color
	 * @param filter
	 * @param percent 0 to 100, default 50. Percent only used for Combine.
	 * @return self
	 */
	Color* set(const Color& color, const Filters& filter, uint8_t percent = 50);

	uint8_t getR() const;
	uint8_t getG() const;
	uint8_t getB() const;
	uint32_t getRGB() const;

	/**
	 * Calculates the fade for this color.
	 * @param percent 0 to 100, invisible to visible.
	 * @return
	 */
	Color fade(float percent) const;

	/**
	 * Calculates the transition between this color and a destination color.
	 * @param destination
	 * @param percent
	 * @return
	 */
	Color transition(const Color& destination, float percent) const;

	/**
	 * Creates a mask over the color, more intense the mask, more visible the color.
	 * @param intensity 0 not visible 255 full visible
	 * @return
	 */
	Color mask(float intensity) const;

	/**
	 * Inverts this color relative to another (clamped, no underflow).
	 * @param color base to invert from.
	 * @return new Color with each channel = max(0, color - this).
	 */
	Color invert(const Color& color) const;

	/**
	 * Subtracts another color (wraps on underflow).
	 * @param color to subtract.
	 * @return new Color with each channel = this - color (may wrap).
	 */
	Color subtract(const Color& color) const;

	/**
	 * Adds another color (wraps on overflow).
	 * @param color to add.
	 * @return new Color with each channel = this + color (may wrap).
	 */
	Color add(const Color& color) const;

	/**
	 * Returns the brightest channels from both colors.
	 * @param color to compare.
	 * @return new Color with each channel = max(this, color).
	 */
	Color max(const Color& color) const;

	/**
	 * Returns the darkest channels from both colors.
	 * @param color to compare.
	 * @return new Color with each channel = min(this, color).
	 */
	Color min(const Color& color) const;

	/**
	 * Multiplies (tints) this color by another.
	 * @param color to multiply by.
	 * @return new Color with each channel = (this * color) / 255.
	 */
	Color multiply(const Color& color) const;

	/**
	 * Returns the monochrome version of the color.
	 * @return
	 */
	uint8_t getMonochrome() const;

	/**
	 * Creates a linear transition between two colors tones.
	 * @param colorA
	 * @param colorB
	 * @param percent
	 * @return
	 */
	static uint8_t transition(uint8_t colorA, uint8_t colorB, float percent);

	/**
	 * Imports a set of colors to be used by the program.
	 * @param colorsData
	 * @param format (not used yet, only hex) hex or dec
	 */
	static void loadColors(const StringUMap& colorsData, const string& format);

	/**
	 * Output the internal list of colors.
	 */
	static void drawColors();

	/**
	 * Output the colors from an array of colors.
	 * @param colors
	 */
	static void drawColors(const vector<const Color*>& colors);

	/**
	 * @return the color as #RRGGBB.
	 */
	string getHex() const;

	/**
	 * Draws the current color name.
	 */
	void drawColor() const;

	/**
	 * Converts the filter code into string.
	 * @param filter
	 * @return
	 */
	static string filter2str(const Filters filter);

	/**
	 * Converts a string into a filter.
	 * @param filter
	 * @return
	 */
	static Filters str2filter(const string& filter);

	/**
	 * @param color the desired color.
	 * @return Returns a color by name.
	 * @throws Error if the color is not found.
	 */
	static const Color& getColor(const string& color);

	/**
	 * Check if a color exists by name (ignores pseudo colors).
	 * @param color
	 * @return true if exists.
	 */
	static bool hasColor(const string& color);

	/**
	 * @return Returns a pointer to an array of color names.
	 */
	static const vector<string>& getNames();

	/**
	 * Returns the color name.
	 * @return
	 */
	string getName() const;

	/**
	 * Specifies the random colors to use.
	 * @param colors
	 */
	static void setRandomColors(vector<string> colors);

	/// Pseudo color to represent On state.
	static const Color On;

	/// Pseudo color to represent Off state.
	static const Color Off;

protected:

	/// Loaded colors.
	static unordered_map<string, const Color> colors;

	/// Possible values for random.
	static vector<const Color*> randomColors;

	/// List of color names.
	static vector<string> names;

	uint8_t
		r = 0,
		g = 0,
		b = 0;
};

} // namespace
