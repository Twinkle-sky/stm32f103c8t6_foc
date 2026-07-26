cmake_minimum_required(VERSION 3.22)

#
# Top-level CMake for blink-f103
# ---------------------------------------------------------------------
# Project structure:
#   firmware/     — CubeMX generated code (HAL, CMSIS, BSP, startup, linker)
#   application/  — Application business logic (isolated from firmware)
#   components/   — Third-party libraries (shell, logging, etc.)
#   drivers/      — Custom hardware drivers
#   tests/        — Unit / integration tests
#   docs/         — Design documents
#   hardware/     — Schematics, PCB, BOM
#   scripts/      — Build, flash, CI helpers
#

project(blink-f103 C ASM)

# Fix linker-script path: CubeMX toolchain references
#   ${CMAKE_SOURCE_DIR}/STM32F103xx_FLASH.ld
# but the actual file lives under firmware/.  Patch CMAKE_EXE_LINKER_FLAGS
# after the toolchain has set it, so we don't need a copy of the ld script
# at the repository root.
string(REPLACE "${CMAKE_SOURCE_DIR}/STM32F103xx_FLASH.ld"
               "${CMAKE_SOURCE_DIR}/firmware/STM32F103xx_FLASH.ld"
               CMAKE_EXE_LINKER_FLAGS
               "${CMAKE_EXE_LINKER_FLAGS}")

# ---- Sub-projects -------------------------------------------------------

# Order matters: firmware must come first — it defines the
# 'stm32cubemx' INTERFACE library that 'app' depends on.
add_subdirectory(firmware)

# Third-party components
add_subdirectory(components/comp-lettershell)

# Custom hardware drivers
add_subdirectory(drivers)

# Application layer (static library)
add_subdirectory(application)

# ---- Top-level dependencies ---------------------------------------------
#
# Link the application library into the firmware executable.
# The executable target name equals CMAKE_PROJECT_NAME as set by
# firmware/CMakeLists.txt (inherited CubeMX convention).
#
# NOTE: Must use plain signature — CubeMX-generated cmake/stm32cubemx
# also uses plain target_link_libraries, and CMake forbids mixing styles.
target_link_libraries(firmware app m)   # m = libm, must follow app (link order)

# ---- Linker extras ------------------------------------------------------

# (1) Alias the auto-generated orphan-section boundary symbols to the
#     names that lettershell expects (shell.c references _shell_command_start
#     and _shell_command_end; GNU ld generates __start_shellCommand and
#     __stop_shellCommand for the orphan "shellCommand" section).
#     Separate "-T" and the path so CMake passes them as distinct arguments.
target_link_options(firmware PRIVATE
    "-T"
    "${CMAKE_SOURCE_DIR}/application/config/shell_sections.ld"
)

# (2) Prevent --gc-sections from discarding shell command tables.
#     SHELL_EXPORT_CMD places each command into a "shellCommand" input section.
#     Because commands are discovered at runtime by walking section boundaries,
#     no code references them by name — the linker would GC them.
#     --undefined forces retention: one anchor per object file that contributes
#     shell commands is sufficient because all commands within a single .o share
#     the same input section.
target_link_options(firmware PRIVATE
    -Wl,--undefined=shellCommandhelp           # built-in commands (shell.c.o)
    -Wl,--undefined=shellCommandtest           # test command     (shell_port.c.o)
    -Wl,--undefined=shellCommandas5600_test    # as5600 command   (as5600_port.c.o)
    -Wl,--undefined=shellCommandfoc_speed      # foc_speed cmd    (foc_openloop.c.o)
)
