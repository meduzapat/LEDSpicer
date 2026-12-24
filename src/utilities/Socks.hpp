/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 4; tab-width: 4 -*-  */
/**
 * @file      Socks.hpp
 * @author    Patricio A. Rossi (MeduZa)
 * 
 * @copyright Copyright © 2015 - 2018 Patricio A. Rossi (MeduZa)
 *
 * @copyright	ledspicer is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * @copyright	ledspicer is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details.
 *
 * @copyright	You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

// For gethostbyname()
#include <netdb.h>

// For socket(), connect(), send(), and recv()
#include <sys/socket.h>
#include <fcntl.h>
#include <sys/ioctl.h>

#include "Error.hpp"
#include "Log.hpp"

#pragma once

namespace LEDSpicer::Utilities {

/**
 * Socks
 *
 * Class to handle IP connections using sockets.
 */
class Socks {

public:

	/**
	 * Creates a new socket instance, but does not connect.
	 */
	Socks() = default;

	Socks(const Socks&) = delete;
	Socks& operator=(const Socks&) = delete;
	Socks(Socks&& other) noexcept = delete;
	Socks& operator=(Socks&& other) noexcept = delete;

	/**
	 * Creates a new socked connection to hostAddress on the port hostPort.
	 *
	 * @param[in] hostAddress IP address.
	 * @param[in] hostPort port number.
	 * @param[in] bind, if set will open a listening port, server mode, false will create a client mode.
	 * @throws Error if fails to connect.
	 */
	Socks(const string& hostAddress, const string& hostPort, bool bind = false);

	/**
	 *
	 * @param hostAddress
	 * @param hostPort
	 * @param bind true will bind a port (server mode), false (default) will connect to a port (client mode).
	 */
	void prepare(const string& hostAddress, const string& hostPort, bool bind, int sockType = SOCK_DGRAM);

	/**
	 * Checks if is connected.
	 *
	 * @return boolean true if connected.
	 */
	bool isConnected() {
		return socketFB > 0;
	}

	/**
	 * Sends message.
	 *
	 * @param[in] message a string to send to the sock.
	 * @return true on success, false on fail, if the message is empty will return true but nothing will be done.
	 */
	bool send(const string& message) noexcept;

	/**
	 * Retrieves message, disconnects if the other side closed the connection (TCP).
	 *
	 * @param[out] buffer The received message.
	 * @return true on success (data received), false on fail or no data.
	 */
	bool receive(string& buffer) noexcept;

	/**
	 * Closes the connection.
	 */
	void disconnect();

	/**
	 * Clean up.
	 */
	~Socks();

private:

	/// Socket frame buffer.
	int socketFB = 0;

	/// Socket type, SOCK_DGRAM (UDP) or SOCK_STREAM (TCP).
	int sockType = SOCK_DGRAM;

	/// Time value structure.
	timeval tv = {0, 0};
};

} // namespace
