/* -*- Mode: C; indent-tabs-mode: t; c-basic-offset: 4; tab-width: 4 -*-  */
/**
 * @file      DataLoader.hpp
 * @since     Jun 22, 2018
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

#include "utilities/Messages.hpp"
#include "utilities/XMLHelper.hpp"

#ifdef ALSAAUDIO
#include "animations/AlsaAudio.hpp"
#endif
#include "animations/FileReader.hpp"
#include "animations/Filler.hpp"
#include "animations/Gradient.hpp"
#include "animations/Pulse.hpp"
#ifdef PULSEAUDIO
#include "animations/PulseAudio.hpp"
#endif
#include "animations/Random.hpp"
#include "animations/Serpentine.hpp"

#include "inputs/Actions.hpp"
#include "inputs/Credits.hpp"
#include "inputs/Impulse.hpp"
#include "inputs/Blinker.hpp"
#include "inputs/Network.hpp"
#include "inputs/Mame.hpp"
#include "inputs/CoinOp.hpp"

#include "devices/transitions/FadeOutIn.hpp"
#include "devices/transitions/CrossFade.hpp"
#include "devices/transitions/Curtain.hpp"
#include "devices/DeviceHandler.hpp"

#pragma once

// data files location
#define PROJECTS_DIR "projects/"
#define ACTOR_DIR    "animations/"
#define PROFILE_DIR  "profiles/"
#define INPUT_DIR    "inputs/"
#define MAXIMUM_FPS  60

#define PARAM_FPS             "fps"
#define PARAM_COLORS          "colors"
#define PARAM_COLOR           "color"
#define PARAM_RANDOM_COLORS   "randomColors"
#define PARAM_PORT            "port"
#define PARAM_LOG_LEVEL       "logLevel"
#define PARAM_NAME            "name"
#define PARAM_DEFAULT_COLOR   "defaultColor"
#define PARAM_LED             "led"
#define PARAM_TIMED           "solenoid"
#define PARAM_TIME_ON         "timeOn"
#define PARAM_RED             "red"
#define PARAM_GREEN           "green"
#define PARAM_BLUE            "blue"
#define PARAM_STRIP           "stripSize"
#define PARAM_POSITION        "position"
#define PARAM_POSITIONS       "positions"
#define PARAM_COLORFORMAT     "colorFormat"
#define PARAM_DEFAULT_PROFILE "defaultProfile"
#define PARAM_DEFAULT_PROJECT "defaultProject"
#define PARAM_USER_ID         "userId"
#define PARAM_GROUP_ID        "groupId"
#define PARAM_FILTER          "filter"
#define PARAM_BRIGHTNESS      "brightness"

#define NODE_DEVICES           "devices"
#define NODE_DEVICE            "device"
#define NODE_ELEMENT           "element"
#define NODE_LAYOUT            "layout"
#define NODE_GROUP             "group"
#define NODE_COLOR             "color"
#define NODE_ANIMATIONS        "animations"
#define NODE_ANIMATION         "animation"
#define NODE_INPUTS            "inputs"
#define NODE_INPUT             "input"
#define NODE_ACTOR             "actor"
#define NODE_TRANSITION        "transition"

#define REQUIRED_PARAM_ROOT           {"colors", "fps", "port", "userId", "groupId"}
#define REQUIRED_PARAM_COLOR          {"name", "color"}
#define REQUIRED_PARAM_DEVICE         {"name"}
#define REQUIRED_PARAM_DEVICE_ELEMENT {"name", "type"}
#define REQUIRED_PARAM_RGB_LED        {"red", "green", "blue"}
#define REQUIRED_PARAM_LAYOUT         {"defaultProfile"}
#define REQUIRED_PARAM_NAME_ONLY      {"name"}
#define REQUIRED_PARAM_MAP            {"type", "target", "trigger"}

#define EMPTY_PROFILE     "profile_"
#define DEFAULT_COLOR     "White"
#define DEFAULT_ENDCYCLES 1
#define DEFAULT_ENDTIME   5
#define DEFAULT_SOLENOID  50
#define DEFAULT_ORDER     "rgb"

namespace LEDSpicer {

using namespace Utilities;
using namespace Animations;
using namespace Devices;
using namespace Inputs;
using namespace Transitions;

/**
 * LEDSpicer::DataLoader
 *
 * Data loader will load any data file and configuration and process it.
 * It also works as an storage for the loaded files.
 */
class DataLoader: public XMLHelper {

public:

	/// Running modes.
	enum class Modes : uint8_t {
		Foreground, /// Do not detach from head.
		Dump,       /// Dump Config and exit.
		Profile,    /// Dump Profile and exit.
		Normal,     /// Run as a daemon.
		TestLed,    /// Run LEDs test.
		TestElement /// Run Elements test.
	};

	struct LayoutProperties {
		string project;
		string profile;
	};

	using XMLHelper::XMLHelper;

	virtual ~DataLoader() = default;

	/**
	 * Reads and process the configuration file.
	 *
	 * @param projectDir if set, overrides the default directory where projects are stored.
	 * @param project    if set, overrides the project defined in the configuration file.
	 * @param profile    if set, overrides the profile defined in the configuration file.
	 */
	void readConfiguration(
		const string& projectDir,
		const string& project,
		const string& profile
	);

	/**
	 * Check if a profile exists in the cache.
	 *
	 * @param name
	 * @return the profile or nullptr
	 */
	static Profile* getProfileFromCache(const string& name);

	/**
	 * Reads and builds a profile from disk, storing it in the cache.
	 * @param name the profile file to read.
	 * @param cacheKey cache key and profile name; defaults to the file name. Crafted profiles
	 *        read a shared platform template (name) but cache under a per-game key.
	 * @throws Error if the profile is invalid.
	 */
	static Profile* processProfile(const string& name, const string& cacheKey = "");

	/**
	 * Adds a transition into the cache.
	 * @param profile
	 * @param transition
	 */
	static void addTransitionIntoCache(Profile* profile, Transition* transition);

	/**
	 * @param profile
	 * @return the transition for this profile or null.
	 */
	static Transition* getTransitionFromCache(Profile* profile);

	/**
	 * Process a transition.
	 * @param profile
	 * @param settings the setting to use to create the transition obj
	 */
	static void processTransition(Profile* profile, const StringUMap& settings);

	/**
	 * Removes a transition from the cache and frees its memory.
	 * @param profile the profile that owns the transition in cache.
	 * @param deleteTransition true to delete the instance.
	 */
	static void removeTransitionFromCache(Profile* profile, bool deleteTransition);

	/**
	 * Reads an animation file.
	 *
	 * @param file the file name to load
	 * @param extra used to differentiate between normal animations and modified animations like transitions.
	 * @return
	 */
	static vector<Actor*> processAnimation(const string& file, const string& extra = "");

	/**
	 * Reads an input file.
	 * @param profile
	 * @param file
	 */
	static void processInput(Profile* profile, const string& file);

	/**
	 * Returns the current mode.
	 * @return
	 */
	static Modes getMode();

	/**
	 * Sets the mode.
	 * @param mode
	 */
	static void setMode(Modes mode);

	/**
	 * Sets the interval ms.
	 * @param waitTime
	 */
	static void setInterval(uint8_t waitTime);

	/**
	 * Deletes all cached objects.
	 */
	static void destroyCache();

	/**
	 * @return Returns the base directory where the current project is stored.
	 */
	static string getProjectDir();

	/**
	 * Sets the base directory where the current project is stored.
	 * @param path
	 * @param project
	 */
	static void setProjectDir(const string& path, const string& project);

/* Storage */

	/// Port number to use for listening.
	inline static string portNumber {};

	/// Keeps the milliseconds to wait.
	inline static milliseconds waitTime {};

	static LayoutProperties getLayoutProperties() noexcept;

protected:

	/// Stores the running mode.
	inline static Modes mode = Modes::Normal;

	/// Keeps references to profiles.
	inline static ProfilePtrUMap profilesCache {};

	/// Stores the location where the project is stored.
	inline static string projectDir {};

	/// Stores the transitions for each unique profile.
	inline static unordered_map<Profile*, Transition*> transitions {};

	inline static LayoutProperties defaultLayoutProperties {};

	/**
	 * Loads the color File
	 * @param file
	 */
	static void processColorFile(const string& file);

	/**
	 * Reads the devices section from config.
	 */
	void processDevices();

	/**
	 * Reads the elements from device.
	 * @param deviceNode
	 * @param device
	 */
	void processDeviceElements(tinyxml2::XMLElement* deviceNode, Device* device);

	/**
	 * Resolves a colorFormat order (a permutation of R, G and B, case
	 * insensitive) into the three channel LED indices, advancing the running
	 * index and marking every consumed LED.
	 * @param colorFormat the channel order, e.g. "RGB" or "grb"
	 * @param c running LED index, advanced by 3
	 * @param r set to the red channel LED index
	 * @param g set to the green channel LED index
	 * @param b set to the blue channel LED index
	 * @param ledCheck per LED used flags, marked for each channel
	 * @param location context appended to error messages
	 */
	static void parseColorOrder(
		const string& colorFormat,
		uint16_t& c,
		uint16_t& r,
		uint16_t& g,
		uint16_t& b,
		vector<bool>& ledCheck,
		const string& location
	);

	/**
	 * Reads the layout and group sections from config.
	 * @return the default layout properties.
	 */
	const LayoutProperties processLayout();

	/**
	 * Reads elements from groups.
	 * @param groupNode
	 * @param name
	 */
	void processGroupElements(tinyxml2::XMLElement* groupNode, Group& group);

	/**
	 * Creates a device object.
	 * @param name
	 * @param boardId
	 * @return
	 */
	static Device* createDevice(StringUMap& deviceData);

	/**
	 * Creates a new animation object.
	 * @param actorData
	 * @return
	 */
	static Actor* createAnimation(StringUMap& actorData);

	/**
	 * Decorates input map data.
	 * @param inputNode XML node from where the maps will be extracted
	 * @param inputMap where the new maps will be stored.
	 * @param id only used to differentiate sources.
	 * @return
	 */
	static void processInputMap(tinyxml2::XMLElement* inputNode, ItemPtrUMap& inputMaps, const string& id = "");

	/**
	 * Creates an input from parameters.
	 * @param inputData
	 * @param inputMaps
	 * @return
	 */
	static Input* createInput(StringUMap& inputData, ItemPtrUMap& inputMaps);

	/**
	 * Prepares the filenames.
	 * @param name
	 * @return
	 */
	static string createFilename(const string& name);

	/**
	 * Drops root privileges if any and moves the directory to /.
	 * @param uid new user id
	 * @param gid new group id
	 */
	void static dropRootPrivileges(uid_t uid, gid_t gid);
};

} // namespace

