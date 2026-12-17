/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 4; tab-width: 4 -*-  */
/**
 * @file      Emiter.cpp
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

#include "Emitter.hpp"

using pclose_type = int (*)(FILE*);

int main(int argc, char **argv) {

	string
		commandline,
		configFile = "",
		port,
		flagsStr;

	Message msg;

	vector<string> dataSource;

	bool
		craftProfile = false,
		rotate       = true,
		useColors    = false;

	uint8_t flags = 0;

	for (int i = 1; i < argc; i++) {

		commandline = argv[i];

		// Help text.
		if (commandline == "-h" or commandline == "--help") {
			cout <<
				"Emitter command line usage:\n"
				"emitter <options> <command>\n\n"
				"command:\n" <<
				Message::type2str(Message::Types::LoadProfile) <<
				" profile1 profile2 ... profileX  Attempts to load the first valid profile from a list of profiles.\n" <<
				Message::type2str(Message::Types::LoadProfileByEmulator) <<
				" rom platform  Attempts to load a profile based on the platform and the ROM name.\n" <<
				Message::type2str(Message::Types::FinishLastProfile) <<
				"                           Terminates the current profile (doesn't affect the default).\n" <<
				Message::type2str(Message::Types::FinishAllProfiles) <<
				"                           Removes every profile (doesn't affect the default).\n" <<
				Message::type2str(Message::Types::SetElement) <<
				" elementName color filter         Changes an element's background color until the profile ends.\n" <<
				Message::type2str(Message::Types::ClearElement) <<
				" elementName                    Removes an element's background color.\n" <<
				Message::type2str(Message::Types::ClearAllElements) <<
				"                            Removes all elements' background color.\n" <<
				Message::type2str(Message::Types::SetGroup) <<
				" groupName color filter             Changes a group's background color until the profile ends.\n" <<
				Message::type2str(Message::Types::ClearGroup) <<
				" groupName                        Removes a group's background color.\n" <<
				Message::type2str(Message::Types::ClearAllGroups) <<
				"                              Removes all groups' background color.\n" <<
				"options:\n"
				"-v or --version               Display version information.\n"
				"-h or --help                  Display this help screen.\n"
				"-c <conf> or --config <conf>  Use an alternative configuration file.\n"
				"-n or --no-rotate             Will raise NO_ROTATOR flag\n"
				"-r or --replace               Same as REPLACE flag.\n"
				"-f <flags> or --flags <flags> Send extra flags to LEDSPicer, pipe separated surrounded by quotes.\n"
				"  Available Flags:\n"
				"  * NO_ANIMATIONS  The animations of the profile will be ignored.\n"
				"  * NO_INPUTS      The inputs of the profile will be ignored.\n"
				"  * NO_TRANSITIONS Transitions will be ignored.\n"
				"  * NO_ROTATOR     Avoid trigger rotators (only used when LoadProfileByEmulator).\n"
				"  * FORCE_RELOAD   The profile will be load from the file instead of using cache.\n"
				"  * REPLACE        Replace the previous profile if possible (only used with LoadProfile or LoadProfileByEmulator)\n"
				"  example: -f \"NO_ANIMATIONS|NO_INPUTS|FORCE_RELOAD\"\n"
				"If -c or --config is not provided, emitter will use " CONFIG_FILE
				<< endl;
			return EXIT_SUCCESS;
		}

		// Version Text.
		if (commandline == "-v" or commandline == "--version") {
			cout << endl << "Emitter is part of " << LEDSpicer::LICENSE_BLOCK << endl;
			return EXIT_SUCCESS;
		}

		// Alternative configuration.
		if (commandline == "-c" or commandline == "--config") {
			try {
				configFile = getNext(++i, argc, argv);
			}
			catch (Error& e) {
				LogError(e.getMessage());
				return EXIT_FAILURE;
			}
			continue;
		}

		// Replace.
		if (commandline == "-r" or commandline == "--replace") {
			flags |= FLAG_REPLACE;
			continue;
		}

		// No Rotate.
		if (commandline == "-n" or commandline == "--no-rotate") {
			flags |= FLAG_NO_ROTATOR;
			continue;
		}

		// Flags.
		if (commandline == "-f" or commandline == "--flags") {
			try {
				flagsStr = getNext(++i, argc, argv);
			}
			catch (Error& e) {
				LogError(e.getMessage());
				return EXIT_FAILURE;
			}
			continue;
		}

		if (msg.getType() == Message::Types::Invalid) {
			try {
				msg.setType(Message::str2type(commandline));
				continue;
			}
			catch (Error& e) {
				LogError(e.getMessage());
				return EXIT_FAILURE;
			}
		}
		else {
			msg.addData(commandline);
		}
	}

	// Convert flag string into flags.
	Message::str2flag(flags, flagsStr);
	if (flags & FLAG_NO_ROTATOR) {
		rotate = false;
	}
	msg.setFlags(flags);

	if (msg.getType() == Message::Types::Invalid) {
		LogError("Nothing to do");
		return EXIT_SUCCESS;
	}

	Log::initialize(true);

	if (configFile.empty())
		configFile = CONFIG_FILE;

	try {
		// Read Configuration.
		XMLHelper config(configFile, "Configuration");
		StringUMap configValues = XMLHelper::processNode(config.getRoot());

		// Set log level.
		if (configValues.exists("logLevel"))
			Log::setLogLevel(Log::str2level(configValues["logLevel"]));

		// Set craft profile mode.
		if (configValues.exists("craftProfile"))
			craftProfile = configValues["craftProfile"] == "True";

		// Set use colors file.
		if (configValues.exists("colorsFile")) {
			ignoreMissingColors = configValues["colorsFile"] == "Strict";
			useColors = ignoreMissingColors or configValues["colorsFile"] == "True";
			LogDebug(ignoreMissingColors ? "ignoreMissingColors ON" : "ignoreMissingColors OFF");
		}

		// Port.
		if (configValues.exists("port"))
			port = configValues["port"];
		else
			throw Error("Missing port attribute");

		// Check restrictors.
		if (rotate) {
			tinyxml2::XMLElement* xmlElement = config.getRoot()->FirstChildElement("restrictors");
			rotate = (xmlElement and xmlElement->FirstChildElement("restrictor"));
		}

		// Check request
		vector<string> data = msg.getData();
		if (msg.getType() == Message::Types::LoadProfileByEmulator) {
			// parameter 1 is ROM, parameter 2 is system.
			if (data.size() < 2) {
				LogError("Error: Invalid request");
				return EXIT_FAILURE;
			}
			// Check for path and extension and clean.
			data[0] = Utility::explode(Utility::explode(data[0], '/').back(), '.')[0];
			msg.reset();
			msg.setType(Message::Types::LoadProfile);
			msg.addData(string(data[1]).append("/").append(data[0]));
			// Arcades (mame and others).
			if (data[1] == ARCADE_SYSTEM) {

				// Set data source, default to file.
				if (configValues.exists(PARAM_DATA_SOURCE))
					dataSource = Utility::explode(configValues[PARAM_DATA_SOURCE], ',');
				else
					dataSource = {DATA_SOURCE_FILE};

				GameRecord gd;
				for (string& ds : dataSource) {
					Utility::trim(ds);
					try {
						if (ds == DATA_SOURCE_MAME) {
							gd = parseMame(data[0]);
							break;
						}
						if (ds == DATA_SOURCE_FILE) {
							gd = parseMameDataFile(data[0]);
							break;
						}
						if (ds == DATA_SOURCE_CONTROLSINI) {
							gd = parseControlsIni(data[0]);
							break;
						}
					}
					catch (Error& e) {
						LogDebug("Error: " + e.getMessage());
						continue;
					}
					if (gd.players == "0") continue;
					LogDebug("got " + gd.players + " players data from " + ds);
				}
				if (gd.players == "0") {
					LogNotice("No player data detected");
				}
				else {
					// Craft Profile mode
					if (craftProfile) {
						if (useColors)
							decorateWithColorsIni(data[0], gd);
						msg.setType(Message::Types::CraftProfile);
						for (string& s : gd.toString())
							msg.addData(s);
					}
					// Legacy profile mode.
					else {
						// Create a message that sends player + buttons information.
						msg.addData("P" + gd.players + "_B" + gd.playersData.begin()->second.buttons);
						// Create a message that sends controller + buttons information.
						msg.addData(gd.playersData.begin()->second.controllers.front() + gd.players + "_B" + gd.playersData.begin()->second.buttons);
					}

					// Rotate restrictors.
					if (rotate) {
						string parameters(configFile != CONFIG_FILE ? "-c \"" + configFile + "\"" : "");
						gd.rotate(parameters);
					}
					else {
						LogDebug("Restrictors ignored or not found");
					}
				}
			}
			msg.addData(data[1]);
		}

		// Open connection and send message.
		Socks sock(LOCALHOST, port);
		bool r = sock.send(msg.toString());
		LogDebug("Message " + string(r ? "sent successfully" : "failed to send") + " Task: " + Message::type2str(msg.getType()) + "\nData: " + msg.toHumanString() + "\nFlags: " + Message::flag2str(msg.getFlags()));
	}
	catch(Error& e) {
		LogError("Error: " + e.getMessage());
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}

string getNext(int index, int total, char **argv) {
	if (index == total)
		throw Error("Invalid number of parameters");
	return argv[index];
}

GameRecord parseMameDataFile(const string& rom) {

	std::ifstream file(CONTROLLERS_FILE);
	if (not file.is_open())
		throw Error("Failed to read " CONTROLLERS_FILE);

	string
		line,
		machine = "<M n=\"" + rom + "\"";

	std::getline(file, line);
	if (line.compare(0, 3, "<GD") == 0)
		return parseGameDataV2(rom, file, line);

	do {
		if (line.compare(0, machine.size(), machine) != 0)
			continue;

		LogDebug("Game data: " + line);

		tinyxml2::XMLDocument xml;
		if (xml.Parse(line.c_str(), line.size()) != tinyxml2::XML_SUCCESS)
			throw Error("Invalid games data file ") << line;

		return parseMameData(rom, xml.RootElement(), true);
	} while (std::getline(file, line));
	throw Error("Game ") << rom << " no player data found";
}

GameRecord parseGameDataV2(const string& rom, std::ifstream& file, const string& header) {

	if (header.compare(0, 9, "<GD v=\"2\"") != 0)
		throw Error("Unsupported games data file version ") << header;

	StringUMap layouts;
	bool isClone = false;
	string
		line,
		parentLine,
		machine = "<M n=\"" + rom + "\"",
		clone   = "<K n=\"" + rom + "\"";

	while (std::getline(file, line)) {

		if (line.compare(0, 7, "<L id=\"") == 0) {
			layouts.emplace(line.substr(7, line.find('"', 7) - 7), line);
			continue;
		}

		if (line.compare(0, 3, "<M ") == 0) {
			if (line.compare(0, machine.size(), machine) == 0)
				break;
			parentLine = line;
			continue;
		}

		if (line.compare(0, clone.size(), clone) == 0) {
			isClone = true;
			break;
		}
	}

	if (not file)
		throw Error("Game ") << rom << " no player data found";

	LogDebug("Game data: " + line);

	GameRecord tempData;
	tinyxml2::XMLDocument xml;
	if (xml.Parse(line.c_str(), line.size()) != tinyxml2::XML_SUCCESS)
		throw Error("Invalid games data file ") << line;

	StringUMap attrs = XMLHelper::processNode(xml.RootElement());

	// Clone: parent attributes, overridden by the clone's own.
	if (isClone) {
		if (xml.Parse(parentLine.c_str(), parentLine.size()) != tinyxml2::XML_SUCCESS)
			throw Error("Invalid games data file ") << parentLine;
		StringUMap parentAttrs = XMLHelper::processNode(xml.RootElement());
		tempData.parent = parentAttrs["n"];
		LogDebug("Clone of: " + parentLine);
		attrs.merge(parentAttrs);
	}

	if (not attrs.exists(PLAYERS))
		throw Error("Missing players attribute for ") << rom;
	tempData.players = attrs[PLAYERS];

	if (attrs.exists(COINS))
		tempData.coins = attrs[COINS];

	tempData.shared = attrs[PLAY_MODE] == PLAY_MODE_SHARED;

	vector<string>
		layoutIds = Utility::explode(attrs[LAYOUTS], ','),
		buttons   = Utility::explode(attrs[BUTTONS], ',');

	if (buttons.size() > 1 and buttons.size() != layoutIds.size())
		throw Error("Invalid buttons list for ") << rom;

	for (size_t pIx = 0; pIx < layoutIds.size(); ++pIx) {

		// Shared: every player uses player 1's controls.
		if (tempData.shared and pIx)
			break;

		if (layoutIds[pIx].empty())
			continue;

		string player = to_string(pIx + 1);
		PlayerData& pd = tempData.playersData[player];
		pd.player = player;
		if (not buttons.empty())
			pd.buttons = buttons.size() == 1 ? buttons[0] : buttons[pIx];

		if (not layouts.exists(layoutIds[pIx]))
			throw Error("Unknown layout ") << layoutIds[pIx] << " for " << rom;

		const string& layout = layouts[layoutIds[pIx]];
		if (xml.Parse(layout.c_str(), layout.size()) != tinyxml2::XML_SUCCESS)
			throw Error("Invalid games data file ") << layout;

		for (auto element = xml.RootElement()->FirstChildElement(CONTROL); element; element = element->NextSiblingElement()) {
			StringUMap controlAttrs = XMLHelper::processNode(element);
			processControl(pd, controlAttrs, true);
		}
	}
	LogDebug("Controller data for game " + rom + " found");
	return tempData;
}

GameRecord parseMame(const string& rom) {

	// The name goes into a shell command, only MAME set names are allowed.
	if (not std::all_of(rom.begin(), rom.end(), [](char c) { return (c >= 'a' and c <= 'z') or (c >= '0' and c <= '9') or c == '_'; }))
		throw Error("Invalid MAME set name ") << rom;

	string
		output,
		cmd = "mame -lx '" + rom + "'";
	LogDebug("running: " + cmd);

	std::unique_ptr<FILE, pclose_type> pipe(popen(cmd.c_str(), "r"), pclose);
	if (not pipe)
		throw Error("Failed to gather MAME data");

	std::array<char, 128> buffer;
	while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr)
		output += buffer.data();

	if (not output.size())
		throw Error("Game ") << rom << " no player data found";

	tinyxml2::XMLDocument xml;
	if (xml.Parse(output.c_str(), output.size()) != tinyxml2::XML_SUCCESS)
		throw Error("Invalid games data file") << output;

	tinyxml2::XMLElement* machine = xml.RootElement()->FirstChildElement(MAME_MACHINE_NODE);
	if (not machine)
		throw Error("Game ") << rom << " no player data found";

	tinyxml2::XMLElement* element = machine->FirstChildElement(MAME_INPUT_NODE);
	if (not element)
		throw Error("Missing input node for ") << rom;

	GameRecord tempData = parseMameData(rom, element, false);
	if (machine->Attribute(MAME_CLONEOF))
		tempData.parent = machine->Attribute(MAME_CLONEOF);
	return tempData;
}

GameRecord parseControlsIni(const string& rom) {

	GameRecord tempData;
	bool mirror = false;

	vector<string> buttons;
	vector<string> controls;

	for (const string& line : readIniSection(CONTROLINI_FILE, rom)) {

		auto parts = Utility::explode(line, '=');
		if (parts.size() != 2)
			continue;

		if (parts[0] == "numPlayers") {
			tempData.players = parts[1];
			continue;
		}

		// Alternating games take turns on player 1's controls.
		if (parts[0] == "alternating") {
			tempData.shared = parts[1] == "1";
			continue;
		}

		if (parts[0] == "mirrored") {
			mirror = parts[1] == "1";
			continue;
		}

		if (parts[0].find("NumButtons") != string::npos) {
			buttons.push_back(parts[1]);
			continue;
		}

		if (parts[0].find("Controls") != string::npos) {
			controls.push_back(parts[1]);
			continue;
		}
	}
	uint8_t ps = Utility::parseNumber(tempData.players, "Invalid player number");
	if (not ps)
		throw Error("Game ") << rom << " no player data found";

	if (not mirror and not tempData.shared and controls.size() != ps)
		throw Error("Game ") << rom << " with " << ps << " players, invalid mirrored value or missing players information";

	if (controls.empty() or buttons.size() != controls.size())
		throw Error("Game ") << rom << " controls and buttons information mismatch";

	for (uint8_t pIx = 0 ; pIx < (tempData.shared ? 1 : ps) ; ++pIx) {
		string player = to_string(pIx + 1);
		PlayerData& pd = tempData.playersData[player];
		pd.player  = player;
		if (mirror) {
			controlIniController2ledspicer(controls[0], pd);
			pd.buttons = buttons[0];
		}
		else {
			controlIniController2ledspicer(controls[pIx], pd);
			pd.buttons = buttons[pIx];
		}
	}
	tempData.coins = tempData.shared ? "1" : tempData.players;
	LogDebug("Controller data for game " + rom + " found");
	return tempData;
}

GameRecord parseMameData(const string& rom, tinyxml2::XMLElement* inputNode, bool compressed) {

	GameRecord tempData;

	StringUMap tempAttr = XMLHelper::processNode(inputNode);

	string target = compressed ? PLAYERS : CPLAYERS;
	if (not tempAttr.exists(target))
		throw Error("Missing players attribute for ") << rom;

	tempData.players = tempAttr[target];

	target = compressed ? COINS : CCOINS;
	if (tempAttr.exists(target))
		tempData.coins = tempAttr[target];

	tinyxml2::XMLElement*element = inputNode->FirstChildElement(compressed ? CONTROL : CCONTROL);
	if (not element)
		throw Error("Missing control section ") << rom;

	string
		type   = compressed ? TYPE   : CTYPE,
		player = compressed ? PLAYER : CPLAYER;

	for (; element; element = element->NextSiblingElement()) {

		tempAttr = XMLHelper::processNode(element);
		if (not tempAttr.exists(type)) continue;

		string p = tempAttr.exists(player) ? tempAttr[player] : "1";

		PlayerData& pd = tempData.playersData[p];
		pd.player = p;
		processControl(pd, tempAttr, compressed);
	}
	LogDebug("Controller data for game " + rom + " found");
	return tempData;
}

void processControl(PlayerData& pd, StringUMap& attrs, bool compressed) {

	string
		type    = attrs[compressed ? TYPE : CTYPE],
		ways    = compressed ? WAYS : CWAYS,
		buttons = compressed ? BUTTONS : CBUTTONS;

	if (type == "stick")
		pd.ways.push_back("analog");
	pd.controllers.push_back(mameController2ledspicer(type));

	if (attrs.exists(ways))
		pd.ways.push_back(attrs[ways]);

	if (attrs.exists(buttons))
		pd.buttons = attrs[buttons];

	if ((type == "doublejoy" or type == "triplejoy") and attrs.exists(ways + "2")) {
		pd.ways.push_back(attrs[ways + "2"]);
		pd.controllers.push_back(JOYSTICK);
	}
	if (type == "triplejoy" and attrs.exists(ways + "3")) {
		pd.ways.push_back(attrs[ways + "3"]);
		pd.controllers.push_back(JOYSTICK);
	}
}

void decorateWithColorsIni(const string& rom, GameRecord& gr) {

	vector<string> lines = readIniSection(COLORINI_FILE, rom);
	if (lines.empty() and not gr.parent.empty())
		lines = readIniSection(COLORINI_FILE, gr.parent);

	for (const string& line : lines) {

		auto parts = Utility::explode(line, '=');
		if (parts.size() != 2)
			continue;

		auto pair = Utility::explode(parts[0], '_');
		if (pair.size() != 2 or pair[0].empty())
			continue;

		string player = string() + pair[0].back();

		// Shared games have no controls or buttons beyond player 1's.
		if (gr.shared and player != "1" and pair[1] != "COIN" and pair[1] != "START")
			continue;

		PlayerData& pd = gr.playersData[player];
		if (pd.player.empty())
			pd.player = player;
		/*
		 * Looks like the color file does not provide
		 * information on the controller number, all games are one
		 * controller only, but ledspicer supports multiple.
		 * Some games with different controllers are provided check aafb
		 */
		if (pair[1] != "COIN" and pair[1] != "START" and pair[1].find("BUTTON") == string::npos) {
			uint8_t jIdx = 1;
			for (auto& c : pd.controlColors) {
				if (c.first.find(JOYSTICK) != string::npos)
					++jIdx;
			}
			if (pair[1] == "STICK")
				parts[0] = "P" + player + "_" + JOYSTICK;
			parts[0] +=  to_string(jIdx);
			LogDebug("Found color " + parts[1] + " for controller " + parts[0]);
			pd.controlColors.emplace(parts[0], parts[1]);
			continue;
		}
		LogDebug("Found color " + parts[1] + " for button " + parts[0]);
		pd.buttonColors.emplace(parts[0], parts[1]);
	}
}

vector<string> readIniSection(const string& file, const string& name) {

	std::ifstream ini(file);
	if (not ini.is_open())
		throw Error("Failed to read ") << file;

	vector<string> lines;
	string
		line,
		header = "[" + name + "]";

	while (std::getline(ini, line)) {
		Utility::trim(line);
		if (line == header)
			break;
	}

	while (std::getline(ini, line)) {
		Utility::trim(line);
		if (line.empty())
			continue;
		if (line.front() == '[')
			break;
		lines.push_back(line);
	}
	return lines;
}

string mameController2ledspicer(const string& controller) {
	if (controller == "mouse")
		return MOUSE;
	if (controller == "lightgun")
		return LIGHTGUN;
	if (controller == "trackball")
		return TRACKBALL;
	if (controller == "dial")
		return DIAL;
	if (controller == "paddle")
		return PADDLE;
	if (controller == "pedal")
		return PEDAL;
	if (controller == "only_buttons")
		return "";
	if (controller == "positional")
		return POSITIONAL;
	return JOYSTICK;
}

void controlIniController2ledspicer(const string& controller, PlayerData& pd) {

	// Order of search is important.
	if (controller.find("vjoy2way") != string::npos) {
		pd.controllers.push_back(JOYSTICK);
		pd.ways.push_back("vertical2");
		return;
	}

	if (controller.find("vdoublejoy2way") != string::npos) {
		pd.controllers.push_back(JOYSTICK);
		pd.controllers.push_back(JOYSTICK);
		pd.ways.push_back("vertical2");
		pd.ways.push_back("vertical2");
		return;
	}

	if (controller.find("joy2way") != string::npos) {
		pd.controllers.push_back(JOYSTICK);
		pd.ways    = {"2"};
		return;
	}

	if (controller.find("doublejoy4way") != string::npos) {
		pd.controllers.push_back(JOYSTICK);
		pd.controllers.push_back(JOYSTICK);
		pd.ways    = {"4", "4"};
		return;
	}

	if (controller.find("joy4way") != string::npos) {
		pd.controllers.push_back(JOYSTICK);
		if (controller.find("Diagonal") != string::npos)
			pd.ways    = {"4x"};
		else
			pd.ways    = {"4"};
		return;
	}

	if (controller.find("doublejoy8way") != string::npos) {
		pd.controllers.push_back(JOYSTICK);
		pd.controllers.push_back(JOYSTICK);
		pd.ways    = {"8", "8"};
		return;
	}

	if (controller.find("joy8way") != string::npos) {
		pd.controllers.push_back(JOYSTICK);
		pd.ways    = {"8"};
		return;
	}

	if (controller.find("dial") != string::npos) {
		pd.controllers.push_back(DIAL);
		return;
	}

	if (controller.find("trackball") != string::npos) {
		pd.controllers.push_back(TRACKBALL);
		return;
	}

	if (controller.find("lightgun") != string::npos) {
		pd.controllers.push_back(LIGHTGUN);
		return;
	}
}

vector<string> GameRecord::toString() {

	vector<string> result;
	uint8_t ps = Utility::parseNumber(players, "");

	// Colors by element without the player prefix, the lowest player that has one wins.
	StringUMap fallbackColors;
	for (uint8_t c = 1; c <= ps; ++c) {
		auto playerData = playersData.find(to_string(c));
		if (playerData == playersData.end())
			continue;
		const PlayerData& donor = playerData->second;
		for (auto& color : donor.controlColors)
			fallbackColors.emplace(color.first.substr(donor.player.size() + 2), color.second);
		for (auto& color : donor.buttonColors)
			fallbackColors.emplace(color.first.substr(donor.player.size() + 2), color.second);
	}

	string pd;
	for (auto& playerData : playersData)
		pd += playerData.second.toString(fallbackColors);
	result.push_back(pd.substr(0, pd.size()-1));
	pd.clear();

	// Shared: only player 1 has controls, so only its animations and inputs load.
	for (uint8_t c = 1; c <= (shared ? 1 : ps); ++c)
		pd += "PLAYER" + to_string(c) + FIELD_SEPARATOR;

	result.push_back(pd + (coins.empty() ? "" : coins + "_COINS") + FIELD_SEPARATOR + players + "_PLAYERS");
	return result;
}

void GameRecord::rotate(const string& extraParameters) {
	string command("rotator " + extraParameters + " ");
	for (auto& pd : playersData)
		command += pd.second.rotate();
	if (command == "rotator ") {
		LogDebug("No rotating information found");
		return;
	}
	LogDebug("Running: " + command);
	if (system(command.c_str()) != EXIT_SUCCESS)
		LogWarning("Failed to execute " + command);
}

string PlayerData::toString(const StringUMap& fallbackColors) {

	string p;

	// Process controllers.
	for (uint8_t c = 0; c < controllers.size(); ++c) {
		// Button only players have an empty controller.
		if (controllers[c].empty())
			continue;
		uint8_t cIx = 1;
		string con("P" + player + "_" + controllers[c]);
		while (true) {
			if (p.find(con + to_string(cIx)) != string::npos)
				++cIx;
			else
				break;

		}
		con += to_string(cIx);

		const string element(con.substr(player.size() + 2));
		if (controlColors.exists(con)) {
			p += con + GROUP_SEPARATOR + controlColors[con] + FIELD_SEPARATOR;
		}
		else if (fallbackColors.exists(element)) {
			p += con + GROUP_SEPARATOR + fallbackColors.at(element) + FIELD_SEPARATOR;
		}
		else if (not ignoreMissingColors) {
			p += con + FIELD_SEPARATOR;
		}

		// Rotator information
		if (ways.size() > c) {
			p += con + "_" + ways[c] + WAYS_INDICATOR + FIELD_SEPARATOR;
		}
	}

	// Process buttons, assume no buttons if none or error.
	uint8_t bTo(0);
	try {
		bTo = Utility::parseNumber(buttons, "");
	}
	catch (...) {}
	for (uint8_t c = 0; c < bTo; ++c) {
		const string element("BUTTON" + to_string(c + 1));
		string but = "P" + player + "_" + element;
		if (buttonColors.exists(but)) {
			p += but + GROUP_SEPARATOR + buttonColors[but] + FIELD_SEPARATOR;
		}
		else if (fallbackColors.exists(element)) {
			p += but + GROUP_SEPARATOR + fallbackColors.at(element) + FIELD_SEPARATOR;
		}
		else if (not ignoreMissingColors) {
			p += but + FIELD_SEPARATOR;
		}
	}

	// Extra colors detected:
	for (auto& c : controlColors)
		if (p.find(c.first) == string::npos)
			p += c.first + GROUP_SEPARATOR + c.second + FIELD_SEPARATOR;

	for (auto& c : buttonColors)
		if (p.find(c.first) == string::npos)
			p += c.first + GROUP_SEPARATOR + c.second + FIELD_SEPARATOR;

	return p;
}

string PlayerData::rotate() {
	string command;
	for (uint8_t c = 0; c < ways.size(); ++c)
		command += player + " " + to_string(c + 1) + " '" + ways[c] + "' ";
	return command;
}
