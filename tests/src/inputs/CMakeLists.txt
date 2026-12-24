# Test CoinOp class
add_test_executable(CoinOpTest
	"${CMAKE_CURRENT_SOURCE_DIR}/CoinOpTest.cpp"
	"${CMAKE_SOURCE_DIR}/src/inputs/CoinOp.cpp;${CMAKE_SOURCE_DIR}/src/inputs/Input.cpp;${CMAKE_SOURCE_DIR}/src/devices/Group.cpp;${CMAKE_SOURCE_DIR}/src/devices/Element.cpp;${CMAKE_SOURCE_DIR}/src/utilities/Socks.cpp;${CMAKE_SOURCE_DIR}/src/utilities/Log.cpp;${CMAKE_SOURCE_DIR}/src/utilities/Color.cpp;${CMAKE_SOURCE_DIR}/src/utilities/Time.cpp;${CMAKE_SOURCE_DIR}/src/utilities/Speed.cpp;${CMAKE_SOURCE_DIR}/src/utilities/Utility.cpp"
	""
)
