cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME bms)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)
add_subdirectory(${CMAKE_SOURCE_DIR}/Drivers/ThirdParty/modbus)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/Core/Src/bms.c
    ${CMAKE_SOURCE_DIR}/Core/Src/modbus.c
    ${CMAKE_SOURCE_DIR}/Core/Src/utils.c
    ${FREEMODBUS_APP_SOURCES}
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/Core/Inc
     ${FREEMODBUS_INCLUDE_DIRS}
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx
    freemodbus
    # Add user defined libraries
)

set(BIN_FILE "$<TARGET_FILE_DIR:${CMAKE_PROJECT_NAME}>/${CMAKE_PROJECT_NAME}.bin")

add_custom_target(flash
    COMMAND "${CMAKE_COMMAND}" --build "${CMAKE_BINARY_DIR}" --target clean
    COMMAND "${CMAKE_COMMAND}" --build "${CMAKE_BINARY_DIR}" --target ${CMAKE_PROJECT_NAME}

    COMMAND openocd
        -f /usr/share/openocd/scripts/interface/stlink.cfg
        -f /usr/share/openocd/scripts/target/stm32l1x_dual_bank.cfg
        -c "init; reset halt; flash write_image erase ${BIN_FILE} 0x8000000; reset; exit"

    VERBATIM

    COMMENT "Cleaning, building, and flashing ${BIN_FILE} to target..."
)

add_custom_command(
    TARGET bms
    POST_BUILD

    COMMAND ${CMAKE_OBJCOPY} -O binary
            "$<TARGET_FILE:${CMAKE_PROJECT_NAME}>"
            "$<TARGET_FILE_DIR:${CMAKE_PROJECT_NAME}>/${CMAKE_PROJECT_NAME}.bin"
    COMMENT "Generating ${CMAKE_PROJECT_NAME}.bin from .elf file..."
    VERBATIM
)

find_program(CLANG_TIDY_EXECUTABLE clang-tidy)

if(CLANG_TIDY_EXECUTABLE)
    message(STATUS "Found clang-tidy: ${CLANG_TIDY_EXECUTABLE}")
    set(CMAKE_C_CLANG_TIDY 
        ${CLANG_TIDY_EXECUTABLE}
        )
else()
    message(WARNING "clang-tidy not found. Static analysis will be skipped.")
endif()