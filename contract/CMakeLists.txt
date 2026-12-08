# Integration contract for urtos.
#
# Provides the targets urtos needs from the consuming project:
#   freertos_config              INTERFACE, include directory of FreeRTOSConfig.h
#   freertos_kernel_port         INTERFACE, port sources (empty here: supplied by the project)
#   freertos_kernel_port_headers INTERFACE, include directory of portmacro.h
#
# Usage from the consuming project:
#   add_subdirectory(<path>/urtos/contract contract)   # or set PORT_INCLUDE_DIR, see below
#   add_subdirectory(<path>/urtos urtos)
#
# To build for the host without a real port, leave the defaults; the stub
# portmacro.h in port/ is used. For a real chip, set URTOS_PORT_DIR to the
# directory that contains your portmacro.h and add your port sources to
# freertos_kernel_port.

cmake_minimum_required(VERSION 3.15)

add_library(freertos_config INTERFACE)
target_include_directories(freertos_config SYSTEM
    INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

if(NOT DEFINED URTOS_PORT_DIR)
    set(URTOS_PORT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/port)
endif()

add_library(freertos_kernel_port INTERFACE)
add_library(freertos_kernel_port_headers INTERFACE)
target_include_directories(freertos_kernel_port_headers
    INTERFACE
        ${URTOS_PORT_DIR}
)
