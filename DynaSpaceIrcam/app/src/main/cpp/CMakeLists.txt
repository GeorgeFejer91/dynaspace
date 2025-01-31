cmake_minimum_required(VERSION 3.4.1)

# Path to Oboe
set(OBOE_DIR ${CMAKE_SOURCE_DIR}/../../../../external/oboe)

# Add Oboe
add_subdirectory(${OBOE_DIR} ${CMAKE_BINARY_DIR}/oboe-bin)

# Add your library
add_library(
        native-lib
        SHARED
        native-lib.cpp
        WavAudioPlayer.cpp
        chrono.cpp
        VibrationController.cpp
        onsetDetector.cpp
        rand.cpp)

# Find NDK libraries
find_library(log-lib log)
find_library(android-lib android)

# Include JNI and Oboe directories
include_directories(
        ${OBOE_DIR}/include
        ${CMAKE_SOURCE_DIR}/../../../../../../jni/include)

# Link libraries
target_link_libraries(
        native-lib
        oboe
        ${log-lib}
        ${android-lib}
        OpenSLES
        atomic)
