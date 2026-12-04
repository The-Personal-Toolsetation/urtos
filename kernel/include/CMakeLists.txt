# FreeRTOS internal cmake file. Do not use it in user top-level project

add_library(freertos_kernel_include INTERFACE)

target_include_directories(freertos_kernel_include
    INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/api
        ${CMAKE_CURRENT_SOURCE_DIR}/port
        ${CMAKE_CURRENT_SOURCE_DIR}/../list
        ${CMAKE_CURRENT_SOURCE_DIR}/../tasks
        ${CMAKE_CURRENT_SOURCE_DIR}/../queue
        ${CMAKE_CURRENT_SOURCE_DIR}/../timers
        ${CMAKE_CURRENT_SOURCE_DIR}/../event_groups
        ${CMAKE_CURRENT_SOURCE_DIR}/../stream_buffer
        # Note: DEPRECATED but still supported, may be removed in a future release.
        $<$<NOT:$<TARGET_EXISTS:freertos_config>>:${FREERTOS_CONFIG_FILE_DIRECTORY}>
)

target_link_libraries(freertos_kernel_include
    INTERFACE
        $<$<TARGET_EXISTS:freertos_config>:freertos_config>
)
