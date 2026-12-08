/*
 * Reference FreeRTOSConfig.h for urtos integration.
 *
 * Copy this file into your project, then adjust every value marked "PROJECT".
 * Values marked "PORT" must match the capabilities of your chip and port.
 * This file is consumed through the freertos_config CMake target (see CMakeLists.txt).
 */

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* ---- Scheduler (PROJECT) ------------------------------------------------ */
#define configUSE_PREEMPTION                    1       /* 1: preemptive scheduling */
#define configUSE_TICKLESS_IDLE                 0       /* 1 only if the port implements tickless idle */
#define configCPU_CLOCK_HZ                      ( ( unsigned long ) 1000000 )  /* PORT: CPU clock in Hz; read by the port, not by the kernel */
#define configTICK_RATE_HZ                      ( ( TickType_t ) 1000 )        /* PROJECT: tick frequency */
#define configMAX_PRIORITIES                    ( 5 )   /* PROJECT: number of priority levels, >= 1 */
#define configMINIMAL_STACK_SIZE                ( ( unsigned short ) 128 )     /* PROJECT: idle task stack, in words */
#define configMAX_TASK_NAME_LEN                 ( 16 )  /* PROJECT: task name length including NUL */
#define configNUMBER_OF_CORES                   1       /* PORT: 1 for single core, more only with an SMP port */

/* ---- Tick width (PORT) ------------------------------------------------- */
/* Define exactly one of configUSE_16_BIT_TICKS or configTICK_TYPE_WIDTH_IN_BITS. */
#define configTICK_TYPE_WIDTH_IN_BITS           TICK_TYPE_WIDTH_32_BITS

/* ---- Hooks (PROJECT) --------------------------------------------------- */
#define configUSE_IDLE_HOOK                     0       /* 1: implement vApplicationIdleHook() */
#define configUSE_TICK_HOOK                     0       /* 1: implement vApplicationTickHook() */
#define configUSE_PASSIVE_IDLE_HOOK             0
#define configCHECK_FOR_STACK_OVERFLOW          0       /* 1 or 2 with a matching hook */
#define configUSE_MALLOC_FAILED_HOOK            0

/* ---- Memory (PROJECT) -------------------------------------------------- */
#define configSUPPORT_DYNAMIC_ALLOCATION        1
#define configSUPPORT_STATIC_ALLOCATION         0
#define configTOTAL_HEAP_SIZE                   ( ( size_t ) ( 10 * 1024 ) )   /* PROJECT: bytes for the heap */
/* Heap implementation is chosen with CMake option FREERTOS_HEAP (singularity | divergence | <file>). */

/* ---- Timers (PROJECT) -------------------------------------------------- */
#define configUSE_TIMERS                        1
#define configTIMER_TASK_PRIORITY               ( 2 )
#define configTIMER_QUEUE_LENGTH                ( 4 )
#define configTIMER_TASK_STACK_DEPTH            ( 128 )

/* ---- Synchronisation features (PROJECT) -------------------------------- */
#define configUSE_EVENTS                        1       /* event groups */
#define configUSE_STREAMS                       1       /* stream and message buffers */
#define configUSE_QUEUE_SETS                    0
#define configUSE_TASK_NOTIFICATIONS            1
#define configUSE_MUTEXES                       0
#define configUSE_RECURSIVE_MUTEXES             0
#define configUSE_COUNTING_SEMAPHORES           0

/* ---- Debug (PROJECT) --------------------------------------------------- */
#define configUSE_TRACE_FACILITY                0
#define configGENERATE_RUN_TIME_STATS           0
#define configASSERT( x )                       do { if( ( x ) == 0 ) { for( ;; ) { } } } while( 0 )

/* ---- Include API functions (PROJECT) ----------------------------------- */
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_vTaskDelete                     1
#define INCLUDE_vTaskSuspend                    1
#define INCLUDE_xTaskDelayUntil                 1
#define INCLUDE_xTaskGetCurrentTaskHandle       1
#define INCLUDE_uxTaskGetStackHighWaterMark     0
#define INCLUDE_xTaskGetSchedulerState          0
#define INCLUDE_xTaskAbortDelay                 0
#define INCLUDE_xQueueGetMutexHolder            0

#endif /* FREERTOS_CONFIG_H */
