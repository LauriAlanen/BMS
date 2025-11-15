cmake_minimum_required(VERSION 3.22)

# FreeModbus Library CMake configuration
# This builds only the core FreeModbus library without platform-specific code

# Define the FreeModbus library target
add_library(freemodbus STATIC)

# Define include directories for FreeModbus
set(FREEMODBUS_INCLUDE_DIRS
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/rtu
    ${CMAKE_CURRENT_SOURCE_DIR}/ascii
    ${CMAKE_CURRENT_SOURCE_DIR}/tcp
    ${CMAKE_CURRENT_SOURCE_DIR}/port
    ${CMAKE_CURRENT_SOURCE_DIR}/../../CMSIS/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../CMSIS/Device/ST/STM32L1xx/Include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../STM32L1xx_HAL_Driver/Inc
)

# Use FREEMODBUS_INCLUDE_DIRS in target_include_directories
target_include_directories(freemodbus PUBLIC
    ${FREEMODBUS_INCLUDE_DIRS}
)

# Core FreeModbus library source files
set(FREEMODBUS_CORE_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/mb.c
    # Functions
    ${CMAKE_CURRENT_SOURCE_DIR}/functions/mbfunccoils.c
    #${CMAKE_CURRENT_SOURCE_DIR}/functions/mbfuncdiag.c
    ${CMAKE_CURRENT_SOURCE_DIR}/functions/mbfuncdisc.c
    ${CMAKE_CURRENT_SOURCE_DIR}/functions/mbfuncholding.c
    ${CMAKE_CURRENT_SOURCE_DIR}/functions/mbfuncinput.c
    ${CMAKE_CURRENT_SOURCE_DIR}/functions/mbfuncother.c
    ${CMAKE_CURRENT_SOURCE_DIR}/functions/mbutils.c
    # RTU mode
    ${CMAKE_CURRENT_SOURCE_DIR}/rtu/mbcrc.c
    ${CMAKE_CURRENT_SOURCE_DIR}/rtu/mbrtu.c
    # ASCII mode (include for completeness)
    ${CMAKE_CURRENT_SOURCE_DIR}/ascii/mbascii.c
    # Port
    ${CMAKE_CURRENT_SOURCE_DIR}/port/portevent.c
    ${CMAKE_CURRENT_SOURCE_DIR}/port/portserial.c
    ${CMAKE_CURRENT_SOURCE_DIR}/port/porttimer.c

)

# Add all sources to the library target
target_sources(freemodbus PRIVATE
    ${FREEMODBUS_CORE_SOURCES}
)
# Enable position-independent code (if needed)
set_property(TARGET freemodbus PROPERTY POSITION_INDEPENDENT_CODE ON)

# Set compiler options
target_compile_options(freemodbus PRIVATE
    -DSTM32_CMAKE
    -DSTM32L152xE
)

target_link_libraries(freemodbus PUBLIC stm32cubemx)