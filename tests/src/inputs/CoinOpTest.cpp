/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 4; tab-width: 4 -*-  */
/**
 * @file      CoinOpTest.cpp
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


#include <gtest/gtest.h>
#include <arpa/inet.h>
#include "inputs/CoinOp.hpp"

using namespace LEDSpicer::Inputs;

static StringUMap noParameters;
static ItemPtrUMap noMaps;

class TestCoinOp : public CoinOp {

public:

	TestCoinOp() : CoinOp(noParameters, noMaps) {}

	TestCoinOp(StringUMap& parameters) : CoinOp(parameters, noMaps) {}

	using CoinOp::processLine;
	using CoinOp::players;
	using CoinOp::coinSlots;
	using CoinOp::socks;

	/// Sends a line and returns who can start, one digit per player.
	string feed(const string& line) {
		processLine(line);
		string starts;
		for (const Player& player : players) starts += player.canStart ? '1' : '0';
		return starts;
	}
};

TEST(CoinOpTest, Header) {
	TestCoinOp coinOp;
	coinOp.feed("rom tmnt begin=START1:1,P1_BUTTON2:1,P2_BUTTON1:2 coin=COIN1:1,COIN2:2 price=1,3 max=9");

	ASSERT_EQ(coinOp.players.size(), 2);
	EXPECT_EQ(coinOp.players[0].triggers, (vector<string>{"P1_START", "P1_BUTTON2"}));
	EXPECT_EQ(coinOp.players[1].triggers, vector<string>{"P2_BUTTON1"});
	EXPECT_EQ(coinOp.players[0].price, 1);
	EXPECT_EQ(coinOp.players[1].price, 3);

	ASSERT_EQ(coinOp.coinSlots.size(), 2);
	EXPECT_EQ(coinOp.coinSlots[1].trigger, "P2_COIN");
	EXPECT_EQ(coinOp.coinSlots[1].player, 2);
}

// The start of player 2 takes both credits.
TEST(CoinOpTest, Pacman) {
	TestCoinOp coinOp;
	EXPECT_EQ(coinOp.feed("rom pacman begin=START1:1,START2:2 coin=COIN1:0,COIN2:0 price=1,2"), "00");
	EXPECT_EQ(coinOp.feed("credits 0"), "00");
	EXPECT_EQ(coinOp.feed("credits 1"), "10");
	EXPECT_EQ(coinOp.feed("credits 2"), "11");
	EXPECT_EQ(coinOp.feed("credits 0"), "00");
	EXPECT_EQ(coinOp.feed("started 2"), "00");
	EXPECT_EQ(coinOp.feed("credits 2"), "11");
	EXPECT_EQ(coinOp.feed("credits 1"), "10");
	EXPECT_EQ(coinOp.feed("started 1"), "00");
	EXPECT_EQ(coinOp.feed("credits 2"), "11");
}

// A 2 player start with credits left turns off both players.
TEST(CoinOpTest, StartCoversPreviousPlayers) {
	TestCoinOp coinOp;
	coinOp.feed("rom pacman begin=START1:1,START2:2 coin=COIN1:0 price=1,2");
	EXPECT_EQ(coinOp.feed("credits 4"), "11");
	EXPECT_EQ(coinOp.feed("credits 2"), "11");
	EXPECT_EQ(coinOp.feed("started 2"), "00");
}

TEST(CoinOpTest, MortalKombat) {
	TestCoinOp coinOp;
	EXPECT_EQ(coinOp.feed("rom mk begin=START1:1,START2:2 coin=COIN1:0,COIN2:0 price=2,2"), "00");
	EXPECT_EQ(coinOp.feed("credits 0"), "00");
	EXPECT_EQ(coinOp.feed("credits 1"), "00");
	EXPECT_EQ(coinOp.feed("credits 2"), "11");
	EXPECT_EQ(coinOp.feed("credits 0"), "00");
	EXPECT_EQ(coinOp.feed("started 1"), "00");
	// With credits left the other player can join.
	EXPECT_EQ(coinOp.feed("credits 4"), "11");
	EXPECT_EQ(coinOp.feed("credits 2"), "11");
	EXPECT_EQ(coinOp.feed("started 1"), "01");
}

TEST(CoinOpTest, TeenageMutantNinjaTurtles) {
	TestCoinOp coinOp;
	EXPECT_EQ(coinOp.feed(
		"rom tmnt begin=P1_BUTTON1:1,P1_BUTTON2:1,P2_BUTTON1:2,P2_BUTTON2:2,P3_BUTTON1:3,P3_BUTTON2:3,P4_BUTTON1:4,P4_BUTTON2:4"
		" coin=COIN1:1,COIN2:2,COIN3:3,COIN4:4 price=1,1,1,1"
	), "0000");
	EXPECT_EQ(coinOp.feed("credits 0,0,0,0"), "0000");
	EXPECT_EQ(coinOp.feed("credits 2,0,0,0"), "1000");
	EXPECT_EQ(coinOp.feed("credits 1,0,0,0"), "1000");
	EXPECT_EQ(coinOp.feed("started 1"),       "0000");
	EXPECT_EQ(coinOp.feed("credits 1,0,1,0"), "0010");
}

// No credit counter, each slot has its player.
TEST(CoinOpTest, Gauntlet) {
	TestCoinOp coinOp;
	coinOp.feed(
		"rom gauntlet begin=P1_BUTTON2:1,P2_BUTTON2:2,P3_BUTTON2:3,P4_BUTTON2:4"
		" coin=COIN1:1,COIN2:2,COIN3:3,COIN4:4 price=1,1,1,1"
	);
	EXPECT_EQ(coinOp.feed("coin 1"),    "1000");
	EXPECT_EQ(coinOp.feed("coin 2"),    "1100");
	EXPECT_EQ(coinOp.feed("coin 3"),    "1110");
	EXPECT_EQ(coinOp.feed("coin 4"),    "1111");
	EXPECT_EQ(coinOp.feed("started 1"), "0111");
	EXPECT_EQ(coinOp.feed("started 2"), "0011");
	EXPECT_EQ(coinOp.feed("started 3"), "0001");
	EXPECT_EQ(coinOp.feed("started 4"), "0000");
}

// The coin starts the game, there is nobody to follow.
TEST(CoinOpTest, CoinStarts) {
	for (const string rom : {"gunfight", "seawolf"}) {
		TestCoinOp coinOp;
		coinOp.feed("rom " + rom + " begin=coin coin=COIN1:0");
		ASSERT_EQ(coinOp.coinSlots.size(), 1);
		EXPECT_EQ(coinOp.coinSlots[0].trigger, "P1_COIN");
		for (const string line : {"credits 0", "started 1", "credits 1", "credits 2", "credits 1", "started 1", "coin 1"})
			EXPECT_EQ(coinOp.feed(line), "");
	}
}

// Without data a coin is for whoever starts first.
TEST(CoinOpTest, NoData) {
	TestCoinOp coinOp;
	EXPECT_EQ(coinOp.feed("rom unknown begin=START1:1,START2:2 coin=COIN1:0,COIN2:0"), "00");
	EXPECT_EQ(coinOp.feed("press 1"), "00");
	EXPECT_EQ(coinOp.feed("coin 2"),  "11");
	EXPECT_EQ(coinOp.feed("press 2"), "00");
}

TEST(CoinOpTest, FreePlay) {
	TestCoinOp coinOp;
	EXPECT_EQ(coinOp.feed("rom pacman begin=START1:1,START2:2 coin=COIN1:0 price=0,0"), "11");
	EXPECT_EQ(coinOp.feed("credits 1"), "11");
	EXPECT_EQ(coinOp.feed("credits 0"), "11");
	// The DIP switch changed.
	EXPECT_EQ(coinOp.feed("rom pacman begin=START1:1,START2:2 coin=COIN1:0 price=1,2"), "00");
}

TEST(CoinOpTest, UnknownMessages) {
	TestCoinOp coinOp;
	EXPECT_EQ(coinOp.feed("credits 1"), "");
	coinOp.feed("rom pacman begin=START1:1 coin=COIN1:0 price=1 future=x:y,z");
	EXPECT_EQ(coinOp.feed("credits 1"), "1");
	EXPECT_EQ(coinOp.feed("game idle"), "1");
	EXPECT_EQ(coinOp.feed(""),          "1");
}

TEST(CoinOpTest, InvalidValues) {
	TestCoinOp coinOp;
	coinOp.feed("rom game begin=START1:1,START2:2 coin=COIN1:1 price=1,1");
	EXPECT_EQ(coinOp.feed("credits 0,1"), "01");
	for (const string line : {"credits x", "credits 1,x", "credits 1,", "coin 0", "coin 2", "started 0", "started 3", "started x"}) {
		EXPECT_THROW(coinOp.processLine(line), Error) << line;
		EXPECT_EQ(coinOp.feed("game idle"), "01") << line;
	}
	EXPECT_THROW(coinOp.processLine("rom game begin=START1:0"), Error);
	EXPECT_THROW(coinOp.processLine("rom game begin=START1"),   Error);
}

/// The plugin side: one client at a time.
class CoinOpConnectionTest : public ::testing::Test {

protected:

	int
		listener = 0,
		peer     = 0;

	StringUMap parameters;

	void SetUp() override {
		sockaddr_in address {};
		socklen_t size {sizeof(address)};
		address.sin_family      = AF_INET;
		address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
		listener = socket(AF_INET, SOCK_STREAM, 0);
		ASSERT_EQ(::bind(listener, reinterpret_cast<sockaddr*>(&address), size), 0);
		ASSERT_EQ(listen(listener, 1), 0);
		getsockname(listener, reinterpret_cast<sockaddr*>(&address), &size);
		parameters.emplace("port", to_string(ntohs(address.sin_port)));
	}

	void TearDown() override {
		close(listener);
	}

	void say(const string& text) {
		ASSERT_EQ(write(peer, text.data(), text.size()), static_cast<ssize_t>(text.size()));
		sleep_for(std::chrono::milliseconds(50));
	}

	/// What the client said, empty when it closed.
	string hear() {
		char data[64];
		return string(data, std::max<ssize_t>(recv(peer, data, sizeof(data), 0), 0));
	}
};

TEST_F(CoinOpConnectionTest, Conversation) {
	TestCoinOp coinOp(parameters);
	coinOp.activate();
	coinOp.process();
	peer = accept(listener, nullptr, nullptr);
	EXPECT_EQ(hear(), "hi\n");

	// A line in two parts, with an invalid message in the middle.
	say("rom pacman begin=START1:1 coin=COIN1:0 price=1\ncredits x\ncred");
	coinOp.process();
	ASSERT_EQ(coinOp.players.size(), 1);
	EXPECT_FALSE(coinOp.players[0].canStart);
	say("its 1\n");
	coinOp.process();
	EXPECT_TRUE(coinOp.players[0].canStart);

	coinOp.deactivate();
	EXPECT_EQ(hear(), "bye\n");
	EXPECT_EQ(hear(), "");
	EXPECT_TRUE(coinOp.players.empty());
	close(peer);
}

TEST_F(CoinOpConnectionTest, ByeOnDestruction) {
	{
		TestCoinOp coinOp(parameters);
		coinOp.process();
		peer = accept(listener, nullptr, nullptr);
		EXPECT_EQ(hear(), "hi\n");
	}
	EXPECT_EQ(hear(), "bye\n");
	close(peer);
}

TEST_F(CoinOpConnectionTest, Reconnects) {
	TestCoinOp coinOp(parameters);
	coinOp.process();
	peer = accept(listener, nullptr, nullptr);
	EXPECT_EQ(hear(), "hi\n");
	say("rom pacman begin=START1:1 coin=COIN1:0 price=1\ncred");
	coinOp.process();
	EXPECT_EQ(coinOp.players.size(), 1);

	// MAME exits in the middle of a line.
	close(peer);
	sleep_for(std::chrono::milliseconds(50));
	coinOp.process();
	EXPECT_FALSE(coinOp.socks.isConnected());
	EXPECT_TRUE(coinOp.players.empty());

	// Too soon.
	coinOp.process();
	EXPECT_FALSE(coinOp.socks.isConnected());

	sleep_for(std::chrono::seconds(COINOP_RETRY_SECONDS));
	coinOp.process();
	ASSERT_TRUE(coinOp.socks.isConnected());
	peer = accept(listener, nullptr, nullptr);
	EXPECT_EQ(hear(), "hi\n");
	say("rom mk begin=START1:1,START2:2 coin=COIN1:0 price=2,2\n");
	coinOp.process();
	EXPECT_EQ(coinOp.players.size(), 2);
	coinOp.deactivate();
	close(peer);
}
