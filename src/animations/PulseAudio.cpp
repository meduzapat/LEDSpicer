/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 4; tab-width: 4 -*-  */
/**
 * @file      PulseAudio.cpp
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

#include "PulseAudio.hpp"

using namespace LEDSpicer::Animations;

pa_threaded_mainloop* PulseAudio::tml = nullptr;
pa_context* PulseAudio::context       = nullptr;
pa_stream* PulseAudio::stream         = nullptr;
pa_time_event* PulseAudio::retry      = nullptr;
uint8_t PulseAudio::instances         = 0;
string PulseAudio::sink;
bool
	PulseAudio::reconnecting = false,
	PulseAudio::failing      = false;
std::atomic<uint8_t>
	PulseAudio::peakL {0},
	PulseAudio::peakR {0};

PulseAudio::PulseAudio(StringUMap& parameters, Group* const group) :
	AudioActor(parameters, group)
{
	if (instances++) {
		LogInfo("Reusing PulseAudio connection");
		return;
	}

	LogInfo("Connecting to PulseAudio");
	tml = pa_threaded_mainloop_new();
	pa_mainloop_api* api = pa_threaded_mainloop_get_api(tml);
	retry = api->time_new(api, nullptr, onRetry, nullptr);
	connect();
	pa_threaded_mainloop_start(tml);
}

PulseAudio::~PulseAudio() {
	if (--instances)
		return;

	LogInfo("Closing PulseAudio connection");
	// Joins the main loop thread, no callback runs after this.
	pa_threaded_mainloop_stop(tml);
	disconnect();
	// Also frees the retry timer.
	pa_threaded_mainloop_free(tml);
}

void PulseAudio::connect() {

	// Derive the user's socket from the effective uid (already dropped to it).
	// PULSE_SERVER overrides.
	const char* envServer = getenv("PULSE_SERVER");
	string server(envServer ? "" : "unix:/run/user/" + to_string(getuid()) + "/pulse/native");

	context = pa_context_new(pa_threaded_mainloop_get_api(tml), PROJECT_NAME " " PROJECT_VERSION);
	pa_context_set_state_callback(context, onContextSetState, nullptr);
	// A failure here is reported through the state callback.
	pa_context_connect(context, envServer ? nullptr : server.c_str(), PA_CONTEXT_NOFLAGS, nullptr);
	LogDebug("PulseAudio connecting to " + (envServer ? string(envServer) : server));
}

void PulseAudio::disconnect() {

	if (stream) {
		pa_stream_disconnect(stream);
		pa_stream_unref(stream);
		stream = nullptr;
	}

	pa_context_disconnect(context);
	pa_context_unref(context);
	context = nullptr;

	sink.clear();
	peakL = peakR = 0;
}

void PulseAudio::scheduleReconnect() {

	if (reconnecting)
		return;
	reconnecting = true;

	timeval tv;
	pa_threaded_mainloop_get_api(tml)->time_restart(
		retry,
		pa_timeval_add(pa_gettimeofday(&tv), RECONNECT_WAIT * PA_USEC_PER_SEC)
	);
}

void PulseAudio::fail(const string& reason) {

	if (failing) {
		LogDebug(reason);
	}
	else {
		LogWarning(reason + ", retrying every " + to_string(RECONNECT_WAIT) + " seconds");
		failing = true;
	}
	scheduleReconnect();
}

void PulseAudio::onRetry(pa_mainloop_api* api, pa_time_event* event, const struct timeval* tv, void* userdata) {
	reconnecting = false;
	disconnect();
	connect();
}

void PulseAudio::drawConfig() const {
	cout << "PulseAudio" << endl;
	AudioActor::drawConfig();
}

void PulseAudio::onContextSetState(pa_context* context, void* userdata) {

	switch (pa_context_get_state(context)) {
	case PA_CONTEXT_READY: {
		LogDebug("Connection to PulseAudio context established");

		pa_context_set_subscribe_callback(context, onContextEvent, nullptr);
		pa_operation_unref(pa_context_subscribe(context, PA_SUBSCRIPTION_MASK_SERVER, nullptr, nullptr));
		pa_operation_unref(pa_context_get_server_info(context, onServerInfo, nullptr));

		pa_sample_spec ss {SAMPLE_FORMAT, RATE, CHANNELS};
		stream = pa_stream_new(context, STREAM_NAME, &ss, nullptr);
		pa_stream_set_state_callback(stream, onStreamSetState, nullptr);
		pa_stream_set_read_callback(stream, onStreamRead, nullptr);

		pa_buffer_attr ba;
		ba.maxlength = -1;
		ba.fragsize  = sizeof(float) * CHANNELS;
		ba.prebuf    = 0;
		// Killed instead of moved if the sink goes away, so it reconnects to the new default.
		pa_stream_flags_t flags = static_cast<pa_stream_flags_t>(PA_STREAM_PEAK_DETECT | PA_STREAM_DONT_MOVE);
		if (pa_stream_connect_record(stream, DEFAULT_MONITOR, &ba, flags) < 0)
			fail("PulseAudio stream connection failed: " + string(pa_strerror(pa_context_errno(context))));
		break;
	}

	case PA_CONTEXT_FAILED:
		fail("PulseAudio context failed: " + string(pa_strerror(pa_context_errno(context))));
		break;

	default:
		break;
	}
}

void PulseAudio::onContextEvent(pa_context* context, pa_subscription_event_type_t type, uint32_t idx, void* userdata) {
	// Only server events are subscribed.
	pa_operation_unref(pa_context_get_server_info(context, onServerInfo, nullptr));
}

void PulseAudio::onServerInfo(pa_context* context, const pa_server_info* info, void* userdata) {

	// No default sink while a session starts or ends, the stream fails on its own.
	if (not info->default_sink_name)
		return;

	if (sink.empty()) {
		sink = info->default_sink_name;
		return;
	}

	if (sink.compare(info->default_sink_name)) {
		LogInfo("PulseAudio default sink changed to " + string(info->default_sink_name));
		scheduleReconnect();
	}
}

void PulseAudio::onStreamSetState(pa_stream* stream, void* userdata) {

	switch (pa_stream_get_state(stream)) {
	case PA_STREAM_READY:
		LogInfo("PulseAudio stream ready on " + string(pa_stream_get_device_name(stream)));
		failing = false;
		break;

	case PA_STREAM_FAILED:
		fail("PulseAudio stream failed: " + string(pa_strerror(pa_context_errno(context))));
		break;

	default:
		break;
	}
}

void PulseAudio::onStreamRead(pa_stream* stream, size_t length, void* userdata) {

	const void* data;
	if (pa_stream_peek(stream, &data, &length) < 0) {
		LogWarning("Stream peek failed: " + string(pa_strerror(pa_context_errno(context))));
		return;
	}

	// Empty buffer, nothing to drop.
	if (not length)
		return;

	// Null data with length is a hole, dropped without reading.
	if (data) {
		const float* buffer = static_cast<const float*>(data);
		size_t samples      = length / sizeof(float);
		uint8_t l = 0, r = 0;
		for (size_t c = 0; c < samples; ++c) {
			uint8_t v = roundf(std::min(fabsf(buffer[c]), 1.0f) * 100.f);
			// Even for left, odd for right.
			uint8_t& peak = c % CHANNELS ? r : l;
			if (v > peak)
				peak = v;
		}
		peakL = l;
		peakR = r;
	}
	pa_stream_drop(stream);
}

void PulseAudio::calcPeak() {
	value.l = peakL;
	value.r = peakR;
}
