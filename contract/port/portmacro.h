/*
 * Host stub for portmacro.h.
 *
 * This file lets urtos compile and link on a host machine so the kernel can be
 * checked without hardware. It does NOT provide real context switching, critical
 * sections or interrupt handling. Replace it with the portmacro.h of your port
 * and point URTOS_PORT_DIR at that directory.
 */

#ifndef PORTMACRO_STUB_H
#define PORTMACRO_STUB_H

#include <stdint.h>
#include <stddef.h>

#define portSTACK_GROWTH                        ( -1 )
#define portTICK_PERIOD_MS                      ( ( TickType_t ) 1000 / configTICK_RATE_HZ )
#define portBYTE_ALIGNMENT                      8
#define portPOINTER_SIZE_TYPE                   uintptr_t
#define portSTACK_TYPE                          uint32_t
#define portBASE_TYPE                           long

typedef portSTACK_TYPE  StackType_t;
typedef long            BaseType_t;
typedef unsigned long   UBaseType_t;
typedef uint32_t        TickType_t;

#define portMAX_DELAY                           ( TickType_t ) 0xffffffffUL
#define portYIELD()
#define portENTER_CRITICAL()
#define portEXIT_CRITICAL()
#define portDISABLE_INTERRUPTS()
#define portENABLE_INTERRUPTS()
#define portSET_INTERRUPT_MASK_FROM_ISR()       0
#define portCLEAR_INTERRUPT_MASK_FROM_ISR( x )  ( void ) ( x )
#define portYIELD_FROM_ISR( x )                 ( void ) ( x )
#define portNOP()
#define portTASK_FUNCTION_PROTO( vFunction, pvParameters )  void vFunction( void * pvParameters )
#define portTASK_FUNCTION( vFunction, pvParameters )        void vFunction( void * pvParameters )
#define portRESET_READY_PRIORITY( p, t )        do { ( void ) ( p ); ( void ) ( t ); } while( 0 )
#define portRECORD_READY_PRIORITY( p, t )       do { ( void ) ( p ); ( void ) ( t ); } while( 0 )
#define portGET_HIGHEST_PRIORITY( t, r )        do { ( t ) = 0; ( void ) ( r ); } while( 0 )
#define portALT_GET_RUN_TIME_COUNTER_VALUE( x ) ( void ) ( x )
#define portGET_RUN_TIME_COUNTER_VALUE()        0
#define portASSERT_IF_INTERRUPT_PRIORITY_INVALID()
#define portSOFTWARE_BARRIER()
#define portMEMORY_BARRIER()
#define portNUM_CONFIGURABLE_REGIONS            0
#define portUSING_MPU_WRAPPERS                  0
#define portHAS_STACK_OVERFLOW_CHECKING         0
#define portARCH_NAME                           "host-stub"
#define portPRIVILEGE_BIT                       0
#define portDONT_DISCARD
#define portREMOVE_STATIC_QUALIFIER
#define portBASE_TYPE_ENTER_CRITICAL()          0
#define portBASE_TYPE_EXIT_CRITICAL()           ( void ) 0

#endif /* PORTMACRO_STUB_H */
