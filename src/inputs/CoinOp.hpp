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
#include "utilities/Speed.hpp"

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
 * Triggers without a map use the element with the trigger's name, if any.
 * The plugin writes to its client until it hears bye: closing without it terminates MAME.
 */
class CoinOp: public Input, public Speed {

public:

	enum class Modes : uint8_t {Off, On, Blink};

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

	/// Paints a map so it can be seen over the profile.
	struct Light : public Items {

		Items* const item;

		vector<Element*> elements;

		/// True to paint black the elements that already show the color.
		bool contrast = false;

		Light(Items* item);

		string getName() const override {
			return item->getName();
		}

		void process(uint8_t percent, Color::Filters* filterOverride) const override;
	};

	Socks socks;

	uint8_t
		frames,
		cframe = 0;

	/// Blink phase, shared by all the lights.
	bool on = false;

	Modes
		/// Start lights when the player can start.
		startMode,
		/// Coin lights when a start they pay for is lit.
		coinMode;

	string
		port,
		/// Received data waiting for the rest of its line.
		pending;

	steady_clock::time_point nextAttempt = {};

	/// Players in order, empty when the coin starts the game.
	vector<Player> players;

	vector<CoinSlot> coinSlots;

	/// Running game lights by trigger.
	unordered_map<string, Light> lights;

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
	 * Reads the messages received since the last frame.
	 */
	void readMessages();

	/**
	 * Forgets the running game and releases its lights.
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
	 * Creates the light for a trigger, from its map or from the element with its name.
	 * @param trigger
	 */
	void addLight(const string& trigger);

	/**
	 * Sets all the lights for this frame.
	 */
	void updateLights();

	/**
	 * Sets a light for this frame.
	 * @param trigger
	 * @param mode Off gives the light back to the profile.
	 * @param steady true to never blink, even if the profile shows the same color.
	 */
	void updateLight(const string& trigger, Modes mode, bool steady = false);

	/**
	 * @param slot
	 * @return true if a player that uses the slot can start.
	 */
	bool isPaid(const CoinSlot& slot) const;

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

	static Modes str2mode(const string& mode);

	static string mode2str(Modes mode);

};
} // namespace
