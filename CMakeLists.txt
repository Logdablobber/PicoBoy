# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico2 CACHE STRING "Board type")

cmake_minimum_required(VERSION 3.12)

set(CMAKE_C_COMPILER gcc)
set(CMAKE_CXX_COMPILER g++)
set(CMAKE_ASM_COMPILER gcc)
# set(PICO_TOOLCHAIN_PATH C:/ProgramData/arm-gnu-toolchain-15.3.rel1-mingw-w64-x86_64-arm-none-eabi)

# Pull in PICO SDK (must be before project)
include(pico_sdk_import.cmake)

project(PicoBoy C CXX ASM)
set(CMAKE_C_STANDARD 23)
set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialize the SDK
pico_sdk_init()

pico_find_compiler(PICO_COMPILER_LD ${PICO_GCC_TRIPLE}-ld)

function(add_resource target file)
	get_filename_component(NAME ${ARGV1} NAME_WE)
	set(FILENAME ${ARGV1})

	add_custom_command(
		OUTPUT ${NAME}.o

		COMMAND ${CMAKE_COMMAND} -E copy
			${CMAKE_CURRENT_SOURCE_DIR}/${FILENAME}
			${CMAKE_CURRENT_BINARY_DIR}

		COMMAND ${PICO_COMPILER_LD} -r -b binary -o ${NAME}.o ${FILENAME}
		DEPENDS ${FILENAME}
	)

	target_sources(${ARGV0} PRIVATE ${NAME}.o)
endfunction(add_resource)

include_directories(
	${CMAKE_CURRENT_LIST_DIR}
)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Werror")

add_subdirectory(common)
add_subdirectory(drivers)
add_subdirectory(libraries)
add_subdirectory(glm)

set(OUTPUT_NAME PicoBoy)

add_executable(
  ${OUTPUT_NAME}
  main.cpp
)

# Pull in pico libraries that we need
target_link_libraries(${OUTPUT_NAME} pico_stdlib pimoroni_i2c hardware_spi hardware_pwm hardware_dma hardware_i2c pico_binary_info rgbled button pico_display_28 st7789 pico_graphics qwst_controller picoboy)

pico_enable_stdio_usb(PicoBoy 1)
pico_enable_stdio_uart(PicoBoy 0)

# create map/bin/hex file etc.
pico_add_extra_outputs(${OUTPUT_NAME})