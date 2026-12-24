/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 4; tab-width: 4 -*-  */
/**
 * @file      CoinOp.cpp
 * @since     Dec 24, 2026
 * @author    Patricio A. Rossi (MeduZa)
 *
 * @copyright Copyright © 2018 - 2027 Patricio A. Rossi (MeduZa)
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


#include "CoinOp.hpp"

using namespace LEDSpicer::Inputs;

CoinOp::CoinOp(StringUMap& parameters, ItemPtrUMap& inputMaps) :
	Input(parameters, inputMaps),
	port(parameters.exists("port") ? parameters["port"] : COINOP_PORT) {}

CoinOp::~CoinOp() {
	disconnect();
}

void CoinOp::drawConfig() const {
	cout <<
		"CoinOp"         << endl <<
		"Port: " << port << endl;
	Input::drawConfig();
}

void CoinOp::process() {

	if (not socks.isConnected()) {
		connect();
		return;
	}

	string buffer;
	if (not socks.receive(buffer)) {
		// MAME is gone.
		if (not socks.isConnected()) clearGame();
		return;
	}

	pending += buffer;
	size_t
		start = 0,
		end;
	while ((end = pending.find('\n', start)) != string::npos) {
		const string line {pending.substr(start, end - start)};
		start = end + 1;
		LogDebug("Message received " + line);
		try {
			processLine(line);
		}
		catch (Error& e) {
			LogWarning("Ignoring CoinOp message " + line + ": " + e.getMessage());
		}
	}
	pending.erase(0, start);
}

void CoinOp::deactivate() {
	disconnect();
}

void CoinOp::connect() {
	const auto now {steady_clock::now()};
	if (now < nextAttempt) return;
	nextAttempt = now + std::chrono::seconds(COINOP_RETRY_SECONDS);
	try {
		socks.prepare(LOCALHOST, port, false, SOCK_STREAM);
		pending.clear();
		socks.send("hi\n");
	}
	catch (Error& e) {}
}

void CoinOp::disconnect() {
	if (socks.isConnected()) {
		socks.send("bye\n");
		socks.disconnect();
	}
	clearGame();
	nextAttempt = {};
}

void CoinOp::clearGame() {
	players.clear();
	coinSlots.clear();
	sharedCoin = false;
}

void CoinOp::processLine(const string& line) {

	const auto parts {Utility::explode(line, ' ')};
	if (parts.size() < 2) return;

	if (parts[0] == "rom") {
		processHeader(parts);
		return;
	}

	// The coin starts the game, there is nothing to follow.
	if (players.empty()) return;

	if (parts[0] == "credits")
		processCredits(Utility::explode(parts[1], ID_SEPARATOR));
	else if (parts[0] == "coin")
		processCoin(parts[1]);
	else if (parts[0] == "started" or parts[0] == "press")
		processStart(parts[1]);
}

void CoinOp::processHeader(const vector<string>& entries) {

	clearGame();

	for (const string& entry : entries) {

		const auto parts {Utility::explode(entry, '=')};
		if (parts.size() != 2 or parts[1] == "coin") continue;

		const auto values {Utility::explode(parts[1], ID_SEPARATOR)};

		if (parts[0] == "price") {
			for (size_t c = 0; c < values.size(); ++c) {
				Player& player {getPlayer(c + 1)};
				player.price    = Utility::parseNumber(values[c], "Invalid price");
				player.canStart = player.price == 0;
			}
			continue;
		}

		if (parts[0] != "begin" and parts[0] != "coin") continue;

		// Inputs as name:player.
		for (const string& value : values) {
			const auto input {Utility::explode(value, ':')};
			if (input.size() != 2) throw Error("Invalid input ") << value;
			const string trigger {input2trigger(input[0])};
			const uint8_t number = Utility::parseNumber(input[1], "Invalid player");
			if (parts[0] == "coin") {
				coinSlots.push_back({trigger, number});
				continue;
			}
			if (number > players.size()) players.resize(number);
			getPlayer(number).triggers.push_back(trigger);
		}
	}
}

void CoinOp::processCredits(const vector<string>& credits) {

	const bool shared {credits.size() == 1};
	if (not shared and credits.size() < players.size()) throw Error("Missing players");

	vector<uint8_t> counts;
	for (const string& count : credits) counts.push_back(Utility::parseNumber(count, "Invalid credits"));

	for (size_t c = 0; c < players.size(); ++c) {
		Player& player {players[c]};
		const uint8_t current {counts[shared ? 0 : c]};
		// Unused credits do not bring back a used start, new ones do.
		if (current > player.credits)
			player.canStart = current >= player.price;
		else if (current < player.price)
			player.canStart = false;
		player.credits = current;
	}
}

void CoinOp::processCoin(const string& slot) {
	const size_t number = Utility::parseNumber(slot, "Invalid coin slot");
	if (number < 1 or number > coinSlots.size()) throw Error("Unknown coin slot");

	const uint8_t owner {coinSlots[number - 1].player};
	if (owner) {
		getPlayer(owner).canStart = true;
		return;
	}
	sharedCoin = true;
	for (Player& player : players) player.canStart = true;
}

void CoinOp::processStart(const string& player) {
	const int number {Utility::parseNumber(player, "Invalid player")};
	const uint8_t
		price {getPlayer(number).price},
		first {players.front().price};
	if (not first) throw Error("Start under free play");

	if (sharedCoin) {
		sharedCoin = false;
		for (Player& p : players) p.canStart = false;
		return;
	}

	for (int c = number; c > number - std::max(price / first, 1); --c)
		getPlayer(c).canStart = false;
}

CoinOp::Player& CoinOp::getPlayer(int number) {
	if (number < 1 or number > static_cast<int>(players.size())) throw Error("Unknown player");
	return players[number - 1];
}

string CoinOp::input2trigger(const string& input) {
	for (const string name : {"START", "COIN"})
		if (input.compare(0, name.size(), name) == 0)
			return "P" + input.substr(name.size()) + "_" + name;
	return input;
}
