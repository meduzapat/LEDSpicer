/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 4; tab-width: 4 -*-  */
/**
 * @file      CoinOp.hpp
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


#include "Input.hpp"
#include "utilities/Socks.hpp"

#pragma once

#define COINOP_PORT "16163"

/// Seconds between connection attempts.
#define COINOP_RETRY_SECONDS 1

namespace LEDSpicer::Inputs {

using LEDSpicer::Utilities::Socks;

/**
 * LEDSpicer::Inputs::CoinOp
 *
 * Connects to the LEDSpicer MAME CoinOp plugin and follows the running game's coins, credits and starts.
 * The messages are defined in the plugin's PROTOCOL.md.
 * The plugin writes to its client until it hears bye: closing without it terminates MAME.
 */
class CoinOp: public Input {

public:

	CoinOp(StringUMap& parameters, ItemPtrUMap& inputMaps);

	virtual ~CoinOp();

	void drawConfig() const override;
	void process()          override;
	void activate()         override {}
	void deactivate()       override;

protected:

	/// A player that can start with an input.
	struct Player {

		/// Triggers of the inputs that start the player.
		vector<string> triggers;

		uint8_t
			/// Credits a start takes, 0 is free play.
			price   = 1,
			/// Credits the player can use, shared or its own.
			credits = 0;

		/// True when the start is paid and not used yet.
		bool canStart = false;
	};

	struct CoinSlot {

		string trigger;

		/// Player that owns the slot, 0 when shared.
		uint8_t player = 0;
	};

	Socks socks;

	string
		port,
		/// Received data waiting for the rest of its line.
		pending;

	steady_clock::time_point nextAttempt = {};

	/// Players in order, empty when the coin starts the game.
	vector<Player> players;

	vector<CoinSlot> coinSlots;

	/// True when a coin from a shared slot waits for any player to start.
	bool sharedCoin = false;

	/**
	 * Connects to the plugin, once every COINOP_RETRY_SECONDS.
	 */
	void connect();

	/**
	 * Says bye if connected, closes and forgets the game.
	 */
	void disconnect();

	/**
	 * Forgets the running game.
	 */
	void clearGame();

	/**
	 * Processes one message from the plugin, unknown messages are ignored.
	 * @param line
	 * @throws Error if the message has invalid values.
	 */
	void processLine(const string& line);

	/**
	 * Sets the game from its header.
	 * @param entries header split by spaces.
	 */
	void processHeader(const vector<string>& entries);

	/**
	 * Sets the current credits.
	 * @param credits one value when shared, otherwise one per player.
	 */
	void processCredits(const vector<string>& credits);

	/**
	 * A coin button was pressed in a game without credit counter.
	 * @param slot position in the header, starts at 1.
	 */
	void processCoin(const string& slot);

	/**
	 * A player started, a start that takes several times the first player's price starts the previous players too.
	 * @param player
	 */
	void processStart(const string& player);

	/**
	 * @param number starts at 1.
	 * @return the player.
	 * @throws Error if the game does not have that player.
	 */
	Player& getPlayer(int number);

	/**
	 * Converts a MAME input name, START1 is P1_START, COIN1 is P1_COIN, others are the same.
	 * @param input
	 * @return the trigger.
	 */
	static string input2trigger(const string& input);

};
} // namespace
