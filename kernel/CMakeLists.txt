# FreeRTOS internal cmake file. Do not use it in user top-level project

add_subdirectory(include)
add_subdirectory(heap)

target_sources(freertos_kernel PRIVATE
    list/list.c
    tasks/tasks.c
    queue/queue.c
    timers/timers.c
    event/event.c
    stream/stream.c
)
