/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 4; tab-width: 4 -*-  */
/**
 * @file      Emitter.hpp
 * @since     Jul 8, 2018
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

#include <memory>

#include "utilities/Messages.hpp"
#include "utilities/XMLHelper.hpp"

#define ARCADE_SYSTEM "arcade"

#define PARAM_DATA_SOURCE       "dataSource"
#define DATA_SOURCE_MAME        "mame"
#define DATA_SOURCE_FILE        "file"
#define DATA_SOURCE_CONTROLSINI "controls.ini"

// dataSource fields.
#define CONTROLLERS_FILE PROJECT_DATA_DIR "gameData.xml"
#define CONTROL   "C"
#define PLAYERS   "ps"
#define PLAYER    "p"
#define TYPE      "t"
#define BUTTONS   "b"
#define WAYS      "w"
#define COINS     "cs"
#define LAYOUTS   "c"
#define PLAY_MODE "pm"

// Play mode where every player takes turns on player 1's controls.
#define PLAY_MODE_SHARED "shared"

// MAME fields.
#define MAME_MACHINE_NODE "machine"
#define MAME_INPUT_NODE   "input"
#define MAME_CLONEOF      "cloneof"
#define CCONTROL "control"
#define CPLAYERS "players"
#define CPLAYER  "player"
#define CTYPE    "type"
#define CBUTTONS "buttons"
#define CWAYS    "ways"
#define CCOINS   "coins"

// controls.ini fields.
#define CONTROLINI_FILE PROJECT_DATA_DIR "controls.ini"

// Controllers
#define MOUSE      "MOUSE"
#define LIGHTGUN   "LIGHTGUN"
#define TRACKBALL  "TRACKBALL"
#define DIAL       "DIAL"
#define PADDLE     "PADDLE"
#define PEDAL      "PEDAL"
#define POSITIONAL "POSITIONAL"
#define JOYSTICK   "JOYSTICK"

#define COLORINI_FILE PROJECT_DATA_DIR "colors.ini"

bool ignoreMissingColors = false;

using namespace LEDSpicer::Utilities;

struct PlayerData {

	string
		player  = "",
		buttons = "";

	vector<string> controllers;
	vector<string> ways;

	StringUMap controlColors;
	StringUMap buttonColors;

	/**
	 * @param fallbackColors colors by element name without the player prefix, used when this player has none.
	 * @return The data-set as a string.
	 */
	string toString(const StringUMap& fallbackColors);

	/**
	 * @return the rotate code for this player
	 */
	string rotate();
};

struct GameRecord {

	string
		players = "0",
		coins   = "0",
		parent  = "";

	/// Players take turns on player 1's controls.
	bool shared = false;

	unordered_map<string, PlayerData> playersData;

	/**
	 * @return The data-set as a string.
	 */
	vector<string> toString();

	/**
	 * Call Rotate on every player.
	 * @param extraParameters
	 */
	void rotate(const string& extraParameters);
};

/**
 * Main function.
 * Handles command line and executes the program.
 *
 * @param argc
 * @param argv
 * @return exit code.
 */
int main(int argc, char **argv);

/**
 * Return the next parameter.
 * @param argv
 * @return
 */
string getNext(int index, int total, char **argv);

GameRecord parseMameDataFile(const string& rom);

/**
 * Reads a v2 games data file, the header line was already read.
 * Layouts (L) come first, a clone (K) inherits from the closest machine (M) above it.
 * @param rom
 * @param file
 * @param header
 * @return
 */
GameRecord parseGameDataV2(const string& rom, std::ifstream& file, const string& header);

GameRecord parseMame(const string& rom);
GameRecord parseControlsIni(const string& rom);

/**
 * Decorate the game record with colors from the color.ini file.
 * A clone without a section uses its parent's.
 * @param rom
 * @param gr
 */
void decorateWithColorsIni(const string& rom, GameRecord& gr);

/**
 * Reads the section [name] from an ini file.
 * @param file
 * @param name
 * @return the trimmed, non-empty lines of the section, empty if not found.
 */
vector<string> readIniSection(const string& file, const string& name);

/**
 * Process the mame game data.
 * examples:
 *   <M n="abcheck" ps="3" cs="1"><C t="only_buttons" p="1" b="2"/><C t="only_buttons" p="2" b="2"/><C t="only_buttons" p="3" b="2"/></M>
 *   <control type="joy" player="2" buttons="1" ways="2|4|8"/>
 *   <control type="stick" player="1" buttons="4" minimum="0" maximum="255" sensitivity="30" keydelta="30" reverse="yes"/>
 *   <control type="keypad" player="1" buttons="24"/>
 *   <control type="paddle" buttons="2" minimum="0" maximum="63" sensitivity="100" keydelta="1"/>
 *   <control type="pedal" buttons="3" minimum="0" maximum="31" sensitivity="100" keydelta="1"/>
 *   <control type="dial" buttons="4" minimum="0" maximum="255" sensitivity="25" keydelta="20"/>
 *   <control type="only_buttons" buttons="7"/>
 *   <control type="mouse" player="1" minimum="0" maximum="255" sensitivity="100" keydelta="5"/>
 *   <control type="lightgun" player="1" buttons="1" minimum="0" maximum="255" sensitivity="70" keydelta="10"/>
 *   <control type="trackball" player="1" buttons="1" minimum="0" maximum="255" sensitivity="100" keydelta="10" reverse="yes"/>
 *   <control type="doublejoy" buttons="1" ways="8" ways2="8"/>
 * The Controller node have information about the player's controllers
 * Types:
		joy
		doublejoy  << 2x joy
		triplejoy  << 3x joy
		stick      << analog
		paddle
		pedal
		lightgun
		positional
		dial
		trackball
		mouse
		all next are ignored:
		keypad
		keyboard
		mahjong
		hanafuda
		gambling
 * @param rom
 * @return
 */
GameRecord parseMameData(const string& rom, tinyxml2::XMLElement* inputNode, bool compressed);

/**
 * Adds one control node's controllers, ways and buttons to the player.
 * @param pd
 * @param attrs
 * @param compressed true for games data file names, false for MAME names.
 */
void processControl(PlayerData& pd, StringUMap& attrs, bool compressed);

void controlIniController2ledspicer(const string& controller, PlayerData& pd);

string mameController2ledspicer(const string& controller);
