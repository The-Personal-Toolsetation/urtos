# FreeRTOS internal cmake file. Do not use it in user top-level project

if (DEFINED FREERTOS_HEAP)
    # User specified a heap implementation add heap implementation to freertos_kernel.
    # FREERTOS_HEAP is one of: singularity, divergence, or a path to a custom heap source file.
    if (FREERTOS_HEAP STREQUAL "singularity")
        target_sources(freertos_kernel PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/singularity.c)
    elseif (FREERTOS_HEAP STREQUAL "divergence")
        target_sources(freertos_kernel PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/divergence.c)
    else()
        target_sources(freertos_kernel PRIVATE ${FREERTOS_HEAP})
    endif()
endif()
