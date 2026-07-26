#
# Application layer — static library
#
# The app library contains all business logic, isolated from
# the CubeMX-generated firmware. It depends on the STM32 HAL
# but not on any particular main.c or BSP configuration.
#

add_library(app STATIC)

target_sources(app PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/app.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/shell_port.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/as5600_port.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/foc_openloop.c
)

target_include_directories(app PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
    ${CMAKE_CURRENT_SOURCE_DIR}/config
)

# HAL / CMSIS (from firmware), letter-shell console, and custom drivers
target_link_libraries(app PUBLIC
    stm32cubemx
    lettershell
    drivers
)
