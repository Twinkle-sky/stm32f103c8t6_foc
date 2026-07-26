#
# Custom hardware drivers — static library
#
# Each driver is pure logic (no MCU / HAL dependency).  HAL adaptation
# lives in application/<driver>_port.c so the driver can be reused on
# other platforms.
#

add_library(drivers STATIC)

target_sources(drivers PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/as5600/as5600.c
)

target_include_directories(drivers PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/as5600
)
