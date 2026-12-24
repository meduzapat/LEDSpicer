/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 4; tab-width: 4 -*-  */
/**
 * @file      SocksTest.cpp
 * @since     Aug 22, 2025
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

#include <gtest/gtest.h>
#include "utilities/Socks.hpp"

using namespace LEDSpicer::Utilities;

/// Address of a local port.
static sockaddr_in createLocalAddress(const string& port) {
	sockaddr_in address {};
	address.sin_family      = AF_INET;
	address.sin_port        = htons(std::stoi(port));
	address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	return address;
}

/// Plain socket bound to a local port, for what Socks cannot do: listen, raw reads and empty datagrams.
static int createLocalSocket(int type, const string& port) {
	int fd {socket(AF_INET, type, 0)};
	int on {1};
	setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
	sockaddr_in address {createLocalAddress(port)};
	EXPECT_EQ(::bind(fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)), 0);
	return fd;
}

TEST(SocksTest, DefaultConstructor) {
	Socks s;
	EXPECT_FALSE(s.isConnected());
}

TEST(SocksTest, PrepareInvalidHost) {
	Socks s;
	EXPECT_THROW(s.prepare("invalid_host", "12345", false), Error);
}

TEST(SocksTest, PrepareInvalidPort) {
	Socks s;
	EXPECT_THROW(s.prepare("127.0.0.1", "invalid_port", false), Error);
}

TEST(SocksTest, ClientServerTransmission) {
	// Use a high port to avoid conflicts.
	const string port = "54321";
	const string message = "Test message";
	string received;

	// Server: bind.
	Socks server;
	ASSERT_NO_THROW(server.prepare("127.0.0.1", port, true));
	EXPECT_TRUE(server.isConnected());

	// Client: connect.
	Socks client;
	ASSERT_NO_THROW(client.prepare("127.0.0.1", port, false));
	EXPECT_TRUE(client.isConnected());

	// Send from client.
	EXPECT_TRUE(client.send(message));

	// Small delay for non-blocking receive.
	sleep_for(std::chrono::milliseconds(100));

	// Receive on server.
	EXPECT_TRUE(server.receive(received));
	EXPECT_EQ(received, message);

	// Empty receive should return false.
	EXPECT_FALSE(server.receive(received));

	// Disconnect.
	client.disconnect();
	server.disconnect();
	EXPECT_FALSE(client.isConnected());
	EXPECT_FALSE(server.isConnected());
}

TEST(SocksTest, SendEmptyMessage) {
	Socks s;
	ASSERT_NO_THROW(s.prepare("127.0.0.1", "54322", false));
	EXPECT_TRUE(s.send(""));
}

TEST(SocksTest, SendLargeMessage) {

	const string port = "54321";
	const string message(BUFFER_SIZE * 5, 'A'); // bigger than BUFFER_SIZE (1024)
	string received;

	// Server: bind.
	Socks server;
	ASSERT_NO_THROW(server.prepare("127.0.0.1", port, true));
	EXPECT_TRUE(server.isConnected());

	// Client: connect.
	Socks client;
	ASSERT_NO_THROW(client.prepare("127.0.0.1", port, false));
	EXPECT_TRUE(client.isConnected());

	// Send from client.
	EXPECT_TRUE(client.send(message));

	// Small delay for non-blocking receive.
	sleep_for(std::chrono::milliseconds(100));

	// Receive on server.
	EXPECT_TRUE(server.receive(received));
	EXPECT_EQ(received, message);

	// Disconnect.
	client.disconnect();
	server.disconnect();
}

TEST(SocksTest, ReceiveOnDisconnected) {
	Socks s;
	string buffer;
	EXPECT_FALSE(s.receive(buffer));
}

TEST(SocksTest, DestructorDisconnects) {
	string port = "54323";
	{
		Socks s;
		s.prepare("127.0.0.1", port, false);
		EXPECT_TRUE(s.isConnected());
	} // Destructor called.
	// Attempt to bind on same port should succeed if disconnected.
	Socks s2;
	EXPECT_NO_THROW(s2.prepare("127.0.0.1", port, true));
	s2.disconnect();
}

TEST(SocksTest, SendExactBytes) {
	const string message = "hi\n";
	char data[8];

	int peer {createLocalSocket(SOCK_DGRAM, "54324")};

	Socks client("127.0.0.1", "54324");
	EXPECT_TRUE(client.send(message));

	ssize_t size {recv(peer, data, sizeof(data), 0)};
	EXPECT_EQ(string(data, size), message);
	close(peer);
}

TEST(SocksTest, EmptyDatagramDoesNotBlock) {
	const string
		port    = "54325",
		message = "Test message";
	string received;

	Socks server("127.0.0.1", port, true);
	Socks client("127.0.0.1", port);

	// Socks does not send empty messages.
	int peer {createLocalSocket(SOCK_DGRAM, "0")};
	sockaddr_in address {createLocalAddress(port)};
	ASSERT_EQ(sendto(peer, "", 0, 0, reinterpret_cast<sockaddr*>(&address), sizeof(address)), 0);
	close(peer);
	EXPECT_TRUE(client.send(message));

	sleep_for(std::chrono::milliseconds(100));

	EXPECT_FALSE(server.receive(received));
	EXPECT_TRUE(server.isConnected());
	EXPECT_TRUE(server.receive(received));
	EXPECT_EQ(received, message);
}

TEST(SocksTest, PeerCloseDisconnects) {
	const string port = "54326";
	string received;

	int listener {createLocalSocket(SOCK_STREAM, port)};
	ASSERT_EQ(listen(listener, 1), 0);

	Socks client;
	ASSERT_NO_THROW(client.prepare("127.0.0.1", port, false, SOCK_STREAM));
	int peer {accept(listener, nullptr, nullptr)};
	ASSERT_GT(peer, 0);

	// Nothing to read is not a disconnection.
	EXPECT_FALSE(client.receive(received));
	EXPECT_TRUE(client.isConnected());

	// Data sent before closing is still delivered.
	ASSERT_EQ(write(peer, "bye\n", 4), 4);
	close(peer);
	sleep_for(std::chrono::milliseconds(100));
	EXPECT_TRUE(client.receive(received));
	EXPECT_EQ(received, "bye\n");
	EXPECT_TRUE(client.isConnected());

	EXPECT_FALSE(client.receive(received));
	EXPECT_FALSE(client.isConnected());

	// Ready to connect again.
	EXPECT_NO_THROW(client.prepare("127.0.0.1", port, false, SOCK_STREAM));
	EXPECT_TRUE(client.isConnected());
	close(listener);
}

// Main function for running tests
int main(int argc, char **argv) {
	::testing::InitGoogleTest(&argc, argv);
	return RUN_ALL_TESTS();
}
