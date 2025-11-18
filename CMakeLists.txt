cmake_minimum_required(VERSION 3.10)
project(YugaConnector VERSION 1.0)

# Require C++17 for Poco and modern headers
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 💡 FIX 1: Add definition to suppress MSVC C4996 warning for getenv()
add_compile_definitions(_CRT_SECURE_NO_WARNINGS)

# 1. Integrate vcpkg (Tells CMake to find packages installed by D:\vcpkg)
# This block ensures PostgreSQL is found, which is needed by Poco::DataPostgreSQL
find_package(PostgreSQL CONFIG QUIET)
if(NOT TARGET PostgreSQL::PostgreSQL)
    find_package(PostgreSQL REQUIRED)
    if(NOT TARGET PostgreSQL::PostgreSQL)
        add_library(PostgreSQL::PostgreSQL UNKNOWN IMPORTED)
        set_target_properties(PostgreSQL::PostgreSQL PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${PostgreSQL_INCLUDE_DIRS}"
            INTERFACE_LINK_LIBRARIES "${PostgreSQL_LIBRARIES}"
        )
    endif()
endif()

# Find Poco components installed by Vcpkg
# Temporarily set CMAKE_MESSAGE_LOG_LEVEL to suppress verbose vcpkg output
if(DEFINED CMAKE_MESSAGE_LOG_LEVEL)
    set(_OLD_CMAKE_MESSAGE_LOG_LEVEL "${CMAKE_MESSAGE_LOG_LEVEL}")
else()
    set(_OLD_CMAKE_MESSAGE_LOG_LEVEL "")
endif()
set(CMAKE_MESSAGE_LOG_LEVEL WARNING)

find_package(Poco REQUIRED COMPONENTS Foundation Net Data DataPostgreSQL)

# Restore previous message log level
if(NOT "${_OLD_CMAKE_MESSAGE_LOG_LEVEL}" STREQUAL "")
    set(CMAKE_MESSAGE_LOG_LEVEL "${_OLD_CMAKE_MESSAGE_LOG_LEVEL}")
else()
    unset(CMAKE_MESSAGE_LOG_LEVEL)
endif()
unset(_OLD_CMAKE_MESSAGE_LOG_LEVEL)

# 2. Define the connector library
# NOTE: Changed to STATIC to match your previous build, though PUBLIC is used in linking.
add_library(YugaConnector STATIC
    src/YugaConnector.h
    src/YugaConnector.cpp
)

# Make the 'src' directory available for includes like #include "YugaConnector.h"
target_include_directories(YugaConnector PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

# 💡 CRITICAL FIX: Link the YugaConnector library to Poco dependencies.
# These must be PUBLIC because YugaConnector.h uses Poco headers (e.g., SharedPtr).
target_link_libraries(YugaConnector PUBLIC
    Poco::Foundation
    Poco::Net
    Poco::Data
    Poco::DataPostgreSQL
)

# 3. Define the executable (your test app)
add_executable(YugaTestApp main.cpp)

# 4. Link the executable to the connector and Poco
# YugaTestApp only needs YugaConnector, as YugaConnector's PUBLIC link takes care of Poco dependencies.
target_link_libraries(YugaTestApp PRIVATE
    YugaConnector
)

# Install target for convenience
install(TARGETS YugaConnector YugaTestApp
        RUNTIME DESTINATION bin
        LIBRARY DESTINATION lib
        ARCHIVE DESTINATION lib)

# 5. OPTIONAL: Add a POST_BUILD step to copy Poco DLLs for runtime execution (fixes runtime 'Not found: PostgreSQL' error)
if(WIN32)
    # The Poco DataPostgreSQL target carries all the runtime dependencies needed.
    # We grab the location of one dependency and use it as the source directory.
    get_target_property(POCO_BIN_DIR Poco::DataPostgreSQL LOCATION)
    get_filename_component(POCO_BIN_DIR "${POCO_BIN_DIR}" DIRECTORY)

    # Use the target directory to place the DLLs next to the EXE
    set(EXE_DIR $<TARGET_FILE_DIR:YugaTestApp>)

    # Define the list of DLLs required for runtime (using 'd' for Debug build)
    set(POCO_RUNTIME_DLLS
        PocoFoundationd.dll
        PocoNetd.dll
        PocoDatad.dll
        PocoDataPostgreSQLd.dll
    )
    
    foreach(DLL_FILE ${POCO_RUNTIME_DLLS})
        add_custom_command(TARGET YugaTestApp POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${POCO_BIN_DIR}/${DLL_FILE}"
                "${EXE_DIR}"
            COMMENT "Copying runtime dependency: ${DLL_FILE}"
        )
    endforeach()
endif()