/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 4; tab-width: 4 -*-  */
/**
 * @file      PulseAudio.hpp
 * @since     Dec 13, 2018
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

#include <pulse/pulseaudio.h>
#include <atomic>

#include "AudioActor.hpp"

#pragma once

#define STREAM_NAME "Peek Reader"
#define SAMPLE_FORMAT PA_SAMPLE_FLOAT32
#define RATE 60

/// Monitor of whatever sink is the default when the stream connects, resolved by the server.
#define DEFAULT_MONITOR "@DEFAULT_MONITOR@"

/// Seconds to wait between reconnection attempts.
#define RECONNECT_WAIT 3

namespace LEDSpicer::Animations {

/**
 * LEDSpicer::Animations::PulseAudio
 * PulseAudio (or pipewire-pulse) monitor actor.
 * All connection handling runs on the PulseAudio main loop thread, one connection feeds every instance.
 * Waits for the server (user login), reconnects on failure and follows default sink changes.
 */
class PulseAudio: public AudioActor {

public:

	PulseAudio(StringUMap& parameters, Group* const layout);

	virtual ~PulseAudio();

	void drawConfig() const override;

protected:

	static pa_threaded_mainloop* tml;
	static pa_context* context;
	static pa_stream* stream;

	/// One shot timer that runs the next connection attempt.
	static pa_time_event* retry;

	static uint8_t instances;

	/// Default sink at connection time, to detect changes.
	static string sink;

	static bool
		reconnecting, /// Retry timer armed.
		failing;      /// Outage in progress, already logged.

	/// Latest peaks in %, written by the main loop thread.
	static std::atomic<uint8_t>
		peakL,
		peakR;

	/**
	 * Creates a context and starts connecting it.
	 */
	static void connect();

	/**
	 * Releases the stream and context, clears the peaks.
	 */
	static void disconnect();

	/**
	 * Arms the retry timer, once per attempt.
	 */
	static void scheduleReconnect();

	/**
	 * Logs the first failure of an outage as a warning, the rest as debug, then schedules a reconnection.
	 * @param reason
	 */
	static void fail(const string& reason);

	/**
	 * Retry timer callback, replaces the current connection.
	 * @param api
	 * @param event
	 * @param tv
	 * @param userdata
	 */
	static void onRetry(pa_mainloop_api* api, pa_time_event* event, const struct timeval* tv, void* userdata);

	/**
	 * On ready, subscribes to server changes and opens the monitor stream.
	 * @param context
	 * @param userdata
	 */
	static void onContextSetState(pa_context* context, void* userdata);

	/**
	 * Server event (default sink or source changed), queries the server info.
	 * @param context
	 * @param type
	 * @param idx
	 * @param userdata
	 */
	static void onContextEvent(pa_context* context, pa_subscription_event_type_t type, uint32_t idx, void* userdata);

	/**
	 * Stores the default sink on first call, reconnects if it changed afterwards.
	 * @param context
	 * @param info
	 * @param userdata
	 */
	static void onServerInfo(pa_context* context, const pa_server_info* info, void* userdata);

	/**
	 * Clears the outage on ready, reconnects on failure.
	 * @param stream
	 * @param userdata
	 */
	static void onStreamSetState(pa_stream* stream, void* userdata);

	/**
	 * Stores the peaks of the fragment.
	 * @param stream
	 * @param length
	 * @param userdata
	 */
	static void onStreamRead(pa_stream* stream, size_t length, void* userdata);

	void calcPeak() override;

};

} // namespace
