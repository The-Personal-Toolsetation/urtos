/*
 * FreeRTOS Kernel <DEVELOPMENT BRANCH>
 * Copyright (C) 2021 Amazon.com, Inc. or its affiliates. All Rights Reserved.
 *
 * SPDX-License-Identifier: MIT
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of
 * this software and associated documentation files (the "Software"), to deal in
 * the Software without restriction, including without limitation the rights to
 * use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
 * the Software, and to permit persons to whom the Software is furnished to do so,
 * subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
 * FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
 * IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 * https://www.FreeRTOS.org
 * https://github.com/FreeRTOS
 *
 */

/* Standard includes. */
#include <string.h>

/* Defining MPU_WRAPPERS_INCLUDED_FROM_API_FILE prevents task.h from redefining
 * all the API functions to use the MPU wrappers.  That should only be done when
 * task.h is included from an application file. */
#define MPU_WRAPPERS_INCLUDED_FROM_API_FILE

/* FreeRTOS includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "stream.h"

/* The MPU ports require MPU_WRAPPERS_INCLUDED_FROM_API_FILE to be defined
 * for the header files above, but not in this file, in order to generate the
 * correct privileged Vs unprivileged linkage and placement. */
#undef MPU_WRAPPERS_INCLUDED_FROM_API_FILE

/* This entire source file will be skipped if the application is not configured
 * to include stream buffer functionality. This #if is closed at the very bottom
 * of this file. If you want to include stream buffers then ensure
 * configUSE_STREAMS is set to 1 in FreeRTOSConfig.h. */
#if ( configUSE_STREAMS == 1 )

    #if ( configUSE_TASK_NOTIFICATIONS != 1 )
        #error configUSE_TASK_NOTIFICATIONS must be set to 1 to build stream.c
    #endif

    #if ( INCLUDE_xTaskGetCurrentTaskHandle != 1 )
        #error INCLUDE_xTaskGetCurrentTaskHandle must be set to 1 to build stream.c
    #endif

/* If the user has not provided application specific Rx notification macros,
 * or #defined the notification macros away, then provide default implementations
 * that uses task notifications. */
    #ifndef sbRECEIVE_COMPLETED
        #define sbRECEIVE_COMPLETED( pxStream )                                 \
            do                                                                                \
            {                                                                                 \
                vTaskSuspendAll();                                                            \
                {                                                                             \
                    if( ( pxStream )->xTaskWaitingToSend != NULL )                      \
                    {                                                                         \
                        ( void ) xTaskNotifyIndexed( ( pxStream )->xTaskWaitingToSend,  \
                                                     ( pxStream )->uxNotificationIndex, \
                                                     ( uint32_t ) 0,                          \
                                                     eNoAction );                             \
                        ( pxStream )->xTaskWaitingToSend = NULL;                        \
                    }                                                                         \
                }                                                                             \
                ( void ) xTaskResumeAll();                                                    \
            } while( 0 )
    #endif /* sbRECEIVE_COMPLETED */

/* If user has provided a per-instance receive complete callback, then
 * invoke the callback else use the receive complete macro which is provided by default for all instances.
 */
    #if ( configUSE_SB_COMPLETED_CALLBACK == 1 )
        #define prvRECEIVE_COMPLETED( pxStream )                                           \
            do {                                                                                         \
                if( ( pxStream )->pxReceiveCompletedCallback != NULL )                             \
                {                                                                                        \
                    ( pxStream )->pxReceiveCompletedCallback( ( pxStream ), pdFALSE, NULL ); \
                }                                                                                        \
                else                                                                                     \
                {                                                                                        \
                    sbRECEIVE_COMPLETED( ( pxStream ) );                                           \
                }                                                                                        \
            } while( 0 )
    #else /* if ( configUSE_SB_COMPLETED_CALLBACK == 1 ) */
        #define prvRECEIVE_COMPLETED( pxStream )    sbRECEIVE_COMPLETED( ( pxStream ) )
    #endif /* if ( configUSE_SB_COMPLETED_CALLBACK == 1 ) */

    #ifndef sbRECEIVE_COMPLETED_FROM_ISR
        #define sbRECEIVE_COMPLETED_FROM_ISR( pxStream,                                \
                                              pxHigherPriorityTaskWoken )                    \
            do {                                                                                     \
                UBaseType_t uxSavedInterruptStatus;                                                  \
                                                                                             \
                uxSavedInterruptStatus = taskENTER_CRITICAL_FROM_ISR();                              \
                {                                                                                    \
                    if( ( pxStream )->xTaskWaitingToSend != NULL )                             \
                    {                                                                                \
                        ( void ) xTaskNotifyIndexedFromISR( ( pxStream )->xTaskWaitingToSend,  \
                                                            ( pxStream )->uxNotificationIndex, \
                                                            ( uint32_t ) 0,                          \
                                                            eNoAction,                               \
                                                            ( pxHigherPriorityTaskWoken ) );         \
                        ( pxStream )->xTaskWaitingToSend = NULL;                               \
                    }                                                                                \
                }                                                                                    \
                taskEXIT_CRITICAL_FROM_ISR( uxSavedInterruptStatus );                                \
            } while( 0 )
    #endif /* sbRECEIVE_COMPLETED_FROM_ISR */

    #if ( configUSE_SB_COMPLETED_CALLBACK == 1 )
        #define prvRECEIVE_COMPLETED_FROM_ISR( pxStream,                                                           \
                                               pxHigherPriorityTaskWoken )                                               \
            do {                                                                                                                 \
                if( ( pxStream )->pxReceiveCompletedCallback != NULL )                                                     \
                {                                                                                                                \
                    ( pxStream )->pxReceiveCompletedCallback( ( pxStream ), pdTRUE, ( pxHigherPriorityTaskWoken ) ); \
                }                                                                                                                \
                else                                                                                                             \
                {                                                                                                                \
                    sbRECEIVE_COMPLETED_FROM_ISR( ( pxStream ), ( pxHigherPriorityTaskWoken ) );                           \
                }                                                                                                                \
            } while( 0 )
    #else /* if ( configUSE_SB_COMPLETED_CALLBACK == 1 ) */
        #define prvRECEIVE_COMPLETED_FROM_ISR( pxStream, pxHigherPriorityTaskWoken ) \
            sbRECEIVE_COMPLETED_FROM_ISR( ( pxStream ), ( pxHigherPriorityTaskWoken ) )
    #endif /* if ( configUSE_SB_COMPLETED_CALLBACK == 1 ) */

/* If the user has not provided an application specific Tx notification macro,
 * or #defined the notification macro away, then provide a default
 * implementation that uses task notifications.
 */
    #ifndef sbSEND_COMPLETED
        #define sbSEND_COMPLETED( pxStream )                                  \
            vTaskSuspendAll();                                                              \
            {                                                                               \
                if( ( pxStream )->xTaskWaitingToReceive != NULL )                     \
                {                                                                           \
                    ( void ) xTaskNotifyIndexed( ( pxStream )->xTaskWaitingToReceive, \
                                                 ( pxStream )->uxNotificationIndex,   \
                                                 ( uint32_t ) 0,                            \
                                                 eNoAction );                               \
                    ( pxStream )->xTaskWaitingToReceive = NULL;                       \
                }                                                                           \
            }                                                                               \
            ( void ) xTaskResumeAll()
    #endif /* sbSEND_COMPLETED */

/* If user has provided a per-instance send completed callback, then
 * invoke the callback else use the send complete macro which is provided by default for all instances.
 */
    #if ( configUSE_SB_COMPLETED_CALLBACK == 1 )
        #define prvSEND_COMPLETED( pxStream )                                           \
            do {                                                                                      \
                if( ( pxStream )->pxSendCompletedCallback != NULL )                             \
                {                                                                                     \
                    ( pxStream )->pxSendCompletedCallback( ( pxStream ), pdFALSE, NULL ); \
                }                                                                                     \
                else                                                                                  \
                {                                                                                     \
                    sbSEND_COMPLETED( ( pxStream ) );                                           \
                }                                                                                     \
            } while( 0 )
    #else /* if ( configUSE_SB_COMPLETED_CALLBACK == 1 ) */
        #define prvSEND_COMPLETED( pxStream )    sbSEND_COMPLETED( ( pxStream ) )
    #endif /* if ( configUSE_SB_COMPLETED_CALLBACK == 1 ) */


    #ifndef sbSEND_COMPLETE_FROM_ISR
        #define sbSEND_COMPLETE_FROM_ISR( pxStream, pxHigherPriorityTaskWoken )          \
            do {                                                                                       \
                UBaseType_t uxSavedInterruptStatus;                                                    \
                                                                                               \
                uxSavedInterruptStatus = taskENTER_CRITICAL_FROM_ISR();                                \
                {                                                                                      \
                    if( ( pxStream )->xTaskWaitingToReceive != NULL )                            \
                    {                                                                                  \
                        ( void ) xTaskNotifyIndexedFromISR( ( pxStream )->xTaskWaitingToReceive, \
                                                            ( pxStream )->uxNotificationIndex,   \
                                                            ( uint32_t ) 0,                            \
                                                            eNoAction,                                 \
                                                            ( pxHigherPriorityTaskWoken ) );           \
                        ( pxStream )->xTaskWaitingToReceive = NULL;                              \
                    }                                                                                  \
                }                                                                                      \
                taskEXIT_CRITICAL_FROM_ISR( uxSavedInterruptStatus );                                  \
            } while( 0 )
    #endif /* sbSEND_COMPLETE_FROM_ISR */


    #if ( configUSE_SB_COMPLETED_CALLBACK == 1 )
        #define prvSEND_COMPLETE_FROM_ISR( pxStream, pxHigherPriorityTaskWoken )                                \
            do {                                                                                                              \
                if( ( pxStream )->pxSendCompletedCallback != NULL )                                                     \
                {                                                                                                             \
                    ( pxStream )->pxSendCompletedCallback( ( pxStream ), pdTRUE, ( pxHigherPriorityTaskWoken ) ); \
                }                                                                                                             \
                else                                                                                                          \
                {                                                                                                             \
                    sbSEND_COMPLETE_FROM_ISR( ( pxStream ), ( pxHigherPriorityTaskWoken ) );                            \
                }                                                                                                             \
            } while( 0 )
    #else /* if ( configUSE_SB_COMPLETED_CALLBACK == 1 ) */
        #define prvSEND_COMPLETE_FROM_ISR( pxStream, pxHigherPriorityTaskWoken ) \
            sbSEND_COMPLETE_FROM_ISR( ( pxStream ), ( pxHigherPriorityTaskWoken ) )
    #endif /* if ( configUSE_SB_COMPLETED_CALLBACK == 1 ) */

/* The number of bytes used to hold the length of a message in the buffer. */
    #define sbBYTES_TO_STORE_MESSAGE_LENGTH    ( sizeof( configMESSAGE_BUFFER_LENGTH_TYPE ) )

/* Bits stored in the ucFlags field of the stream buffer. */
    #define sbFLAGS_IS_MESSAGE_BUFFER          ( ( uint8_t ) 1 ) /* Set if the stream buffer was created as a message buffer, in which case it holds discrete messages rather than a stream. */
    #define sbFLAGS_IS_STATICALLY_ALLOCATED    ( ( uint8_t ) 2 ) /* Set if the stream buffer was created using statically allocated memory. */
    #define sbFLAGS_IS_BATCHING_BUFFER         ( ( uint8_t ) 4 ) /* Set if the stream buffer was created as a batching buffer, meaning the receiver task will only unblock when the trigger level exceededs. */

/*-----------------------------------------------------------*/

/* Structure that hold state information on the buffer. */
    typedef struct StreamDef_t
    {
        volatile size_t xTail;                       /* Index to the next item to read within the buffer. */
        volatile size_t xHead;                       /* Index to the next item to write within the buffer. */
        size_t xLength;                              /* The length of the buffer pointed to by pucBuffer. */
        size_t xTriggerLevelBytes;                   /* The number of bytes that must be in the stream buffer before a task that is waiting for data is unblocked. */
        volatile TaskHandle_t xTaskWaitingToReceive; /* Holds the handle of a task waiting for data, or NULL if no tasks are waiting. */
        volatile TaskHandle_t xTaskWaitingToSend;    /* Holds the handle of a task waiting to send data to a message buffer that is full. */
        uint8_t * pucBuffer;                         /* Points to the buffer itself - that is - the RAM that stores the data passed through the buffer. */
        uint8_t ucFlags;

        #if ( configUSE_TRACE_FACILITY == 1 )
            UBaseType_t uxStreamNumber; /* Used for tracing purposes. */
        #endif

        #if ( configUSE_SB_COMPLETED_CALLBACK == 1 )
            StreamCallbackFunction_t pxSendCompletedCallback;    /* Optional callback called on send complete. sbSEND_COMPLETED is called if this is NULL. */
            StreamCallbackFunction_t pxReceiveCompletedCallback; /* Optional callback called on receive complete.  sbRECEIVE_COMPLETED is called if this is NULL. */
        #endif
        UBaseType_t uxNotificationIndex;                               /* The index we are using for notification, by default tskDEFAULT_INDEX_TO_NOTIFY. */
    } Stream_t;

/*
 * The number of bytes available to be read from the buffer.
 */
    static size_t prvBytesInBuffer( const Stream_t * const pxStream ) PRIVILEGED_FUNCTION;

/*
 * Returns pdTRUE when the amount of buffered data should unblock a task that
 * is waiting to receive data. Stream batching buffers require the buffered
 * data to exceed the trigger level, whereas stream and message buffers unblock
 * when the trigger level is reached.
 */
    static BaseType_t prvBytesInBufferMeetTriggerLevel( const Stream_t * const pxStream,
                                                        size_t xBytesInBuffer ) PRIVILEGED_FUNCTION;

/*
 * Add xCount bytes from pucData into the pxStream's data storage area.
 * This function does not update the buffer's xHead pointer, so multiple writes
 * may be chained together "atomically". This is useful for Message Buffers where
 * the length and data bytes are written in two separate chunks, and we don't want
 * the reader to see the buffer as having grown until after all data is copied over.
 * This function takes a custom xHead value to indicate where to write to (necessary
 * for chaining) and returns the resulting xHead position.
 * To mark the write as complete, manually set the buffer's xHead field with the
 * returned xHead from this function.
 */
    static size_t prvWriteBytesToBuffer( Stream_t * const pxStream,
                                         const uint8_t * pucData,
                                         size_t xCount,
                                         size_t xHead ) PRIVILEGED_FUNCTION;

/*
 * If the stream buffer is being used as a message buffer, then reads an entire
 * message out of the buffer.  If the stream buffer is being used as a stream
 * buffer then read as many bytes as possible from the buffer.
 * prvReadBytesFromBuffer() is called to actually extract the bytes from the
 * buffer's data storage area.
 */
    static size_t prvReadMessageFromBuffer( Stream_t * pxStream,
                                            void * pvRxData,
                                            size_t xBufferLengthBytes,
                                            size_t xBytesAvailable ) PRIVILEGED_FUNCTION;

/*
 * If the stream buffer is being used as a message buffer, then writes an entire
 * message to the buffer.  If the stream buffer is being used as a stream
 * buffer then write as many bytes as possible to the buffer.
 * prvWriteBytestoBuffer() is called to actually send the bytes to the buffer's
 * data storage area.
 */
    static size_t prvWriteMessageToBuffer( Stream_t * const pxStream,
                                           const void * pvTxData,
                                           size_t xDataLengthBytes,
                                           size_t xSpace,
                                           size_t xRequiredSpace ) PRIVILEGED_FUNCTION;

/*
 * Copies xCount bytes from the pxStream's data storage area to pucData.
 * This function does not update the buffer's xTail pointer, so multiple reads
 * may be chained together "atomically". This is useful for Message Buffers where
 * the length and data bytes are read in two separate chunks, and we don't want
 * the writer to see the buffer as having more free space until after all data is
 * copied over, especially if we have to abort the read due to insufficient receiving space.
 * This function takes a custom xTail value to indicate where to read from (necessary
 * for chaining) and returns the resulting xTail position.
 * To mark the read as complete, manually set the buffer's xTail field with the
 * returned xTail from this function.
 */
    static size_t prvReadBytesFromBuffer( Stream_t * pxStream,
                                          uint8_t * pucData,
                                          size_t xCount,
                                          size_t xTail ) PRIVILEGED_FUNCTION;

/*
 * Called by both pxStreamCreate() and pxStreamCreateStatic() to
 * initialise the members of the newly created stream buffer structure.
 */
    static void prvInitialiseNewStream( Stream_t * const pxStream,
                                              uint8_t * const pucBuffer,
                                              size_t xBufferSizeBytes,
                                              size_t xTriggerLevelBytes,
                                              uint8_t ucFlags,
                                              StreamCallbackFunction_t pxSendCompletedCallback,
                                              StreamCallbackFunction_t pxReceiveCompletedCallback ) PRIVILEGED_FUNCTION;

/*-----------------------------------------------------------*/
    #if ( configSUPPORT_DYNAMIC_ALLOCATION == 1 )
        StreamHandle_t xStreamGenericCreate( size_t xBufferSizeBytes,
                                                         size_t xTriggerLevelBytes,
                                                         BaseType_t xStreamType,
                                                         StreamCallbackFunction_t pxSendCompletedCallback,
                                                         StreamCallbackFunction_t pxReceiveCompletedCallback )
        {
            void * pvAllocatedMemory;
            uint8_t ucFlags;

            traceENTER_xStreamGenericCreate( xBufferSizeBytes, xTriggerLevelBytes, xStreamType, pxSendCompletedCallback, pxReceiveCompletedCallback );

            /* In case the stream buffer is going to be used as a message buffer
             * (that is, it will hold discrete messages with a little meta data that
             * says how big the next message is) check the buffer will be large enough
             * to hold at least one message. */
            if( xStreamType == sbTYPE_MESSAGE_BUFFER )
            {
                /* Is a message buffer but not statically allocated. */
                ucFlags = sbFLAGS_IS_MESSAGE_BUFFER;
                configASSERT( xBufferSizeBytes > sbBYTES_TO_STORE_MESSAGE_LENGTH );
            }
            else if( xStreamType == sbTYPE_STREAM_BATCHING_BUFFER )
            {
                /* Is a batching buffer but not statically allocated. */
                ucFlags = sbFLAGS_IS_BATCHING_BUFFER;
                configASSERT( xBufferSizeBytes > 0 );
            }
            else
            {
                /* Not a message buffer and not statically allocated. */
                ucFlags = 0;
                configASSERT( xBufferSizeBytes > 0 );
            }

            configASSERT( xTriggerLevelBytes <= xBufferSizeBytes );

            /* A trigger level of 0 would cause a waiting task to unblock even when
             * the buffer was empty. */
            if( xTriggerLevelBytes == ( size_t ) 0 )
            {
                xTriggerLevelBytes = ( size_t ) 1;
            }

            /* A stream buffer requires a Stream_t structure and a buffer.
             * Both are allocated in a single call to pvPortMalloc().  The
             * Stream_t structure is placed at the start of the allocated memory
             * and the buffer follows immediately after.  The requested size is
             * incremented so the free space is returned as the user would expect -
             * this is a quirk of the implementation that means otherwise the free
             * space would be reported as one byte smaller than would be logically
             * expected. */
            if( xBufferSizeBytes < ( xBufferSizeBytes + 1U + sizeof( Stream_t ) ) )
            {
                xBufferSizeBytes++;
                pvAllocatedMemory = pvPortMalloc( xBufferSizeBytes + sizeof( Stream_t ) );
            }
            else
            {
                pvAllocatedMemory = NULL;
            }

            if( pvAllocatedMemory != NULL )
            {
                /* MISRA Ref 11.5.1 [Malloc memory assignment] */
                /* More details at: https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/MISRA.md#rule-115 */
                /* coverity[misra_c_2012_rule_11_5_violation] */
                prvInitialiseNewStream( ( Stream_t * ) pvAllocatedMemory,                         /* Structure at the start of the allocated memory. */
                                                                                                              /* MISRA Ref 11.5.1 [Malloc memory assignment] */
                                                                                                              /* More details at: https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/MISRA.md#rule-115 */
                                                                                                              /* coverity[misra_c_2012_rule_11_5_violation] */
                                              ( ( uint8_t * ) pvAllocatedMemory ) + sizeof( Stream_t ), /* Storage area follows. */
                                              xBufferSizeBytes,
                                              xTriggerLevelBytes,
                                              ucFlags,
                                              pxSendCompletedCallback,
                                              pxReceiveCompletedCallback );

                traceSTREAM_CREATE( ( ( Stream_t * ) pvAllocatedMemory ), xStreamType );
            }
            else
            {
                traceSTREAM_CREATE_FAILED( xStreamType );
            }

            traceRETURN_xStreamGenericCreate( pvAllocatedMemory );

            /* MISRA Ref 11.5.1 [Malloc memory assignment] */
            /* More details at: https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/MISRA.md#rule-115 */
            /* coverity[misra_c_2012_rule_11_5_violation] */
            return ( StreamHandle_t ) pvAllocatedMemory;
        }
    #endif /* configSUPPORT_DYNAMIC_ALLOCATION */
/*-----------------------------------------------------------*/

    #if ( configSUPPORT_STATIC_ALLOCATION == 1 )

        StreamHandle_t xStreamGenericCreateStatic( size_t xBufferSizeBytes,
                                                               size_t xTriggerLevelBytes,
                                                               BaseType_t xStreamType,
                                                               uint8_t * const pucStreamStorageArea,
                                                               StaticStream_t * const pxStaticStream,
                                                               StreamCallbackFunction_t pxSendCompletedCallback,
                                                               StreamCallbackFunction_t pxReceiveCompletedCallback )
        {
            /* MISRA Ref 11.3.1 [Misaligned access] */
            /* More details at: https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/MISRA.md#rule-113 */
            /* coverity[misra_c_2012_rule_11_3_violation] */
            Stream_t * const pxStream = ( Stream_t * ) pxStaticStream;
            StreamHandle_t xReturn;
            uint8_t ucFlags;

            traceENTER_xStreamGenericCreateStatic( xBufferSizeBytes, xTriggerLevelBytes, xStreamType, pucStreamStorageArea, pxStaticStream, pxSendCompletedCallback, pxReceiveCompletedCallback );

            configASSERT( pucStreamStorageArea );
            configASSERT( pxStaticStream );
            configASSERT( xTriggerLevelBytes <= xBufferSizeBytes );

            /* A trigger level of 0 would cause a waiting task to unblock even when
             * the buffer was empty. */
            if( xTriggerLevelBytes == ( size_t ) 0 )
            {
                xTriggerLevelBytes = ( size_t ) 1;
            }

            /* In case the stream buffer is going to be used as a message buffer
             * (that is, it will hold discrete messages with a little meta data that
             * says how big the next message is) check the buffer will be large enough
             * to hold at least one message. */

            if( xStreamType == sbTYPE_MESSAGE_BUFFER )
            {
                /* Statically allocated message buffer. */
                ucFlags = sbFLAGS_IS_MESSAGE_BUFFER | sbFLAGS_IS_STATICALLY_ALLOCATED;
                configASSERT( xBufferSizeBytes > sbBYTES_TO_STORE_MESSAGE_LENGTH );
            }
            else if( xStreamType == sbTYPE_STREAM_BATCHING_BUFFER )
            {
                /* Statically allocated batching buffer. */
                ucFlags = sbFLAGS_IS_BATCHING_BUFFER | sbFLAGS_IS_STATICALLY_ALLOCATED;
                configASSERT( xBufferSizeBytes > 0 );
            }
            else
            {
                /* Statically allocated stream buffer. */
                ucFlags = sbFLAGS_IS_STATICALLY_ALLOCATED;
            }

            #if ( configASSERT_DEFINED == 1 )
                {
                    /* Sanity check that the size of the structure used to declare a
                     * variable of type StaticStream_t equals the size of the real
                     * message buffer structure. */
                    volatile size_t xSize = sizeof( StaticStream_t );
                    configASSERT( xSize == sizeof( Stream_t ) );
                }
            #endif /* configASSERT_DEFINED */

            if( ( pucStreamStorageArea != NULL ) && ( pxStaticStream != NULL ) )
            {
                prvInitialiseNewStream( pxStream,
                                              pucStreamStorageArea,
                                              xBufferSizeBytes,
                                              xTriggerLevelBytes,
                                              ucFlags,
                                              pxSendCompletedCallback,
                                              pxReceiveCompletedCallback );

                /* Remember this was statically allocated in case it is ever deleted
                 * again. */
                pxStream->ucFlags |= sbFLAGS_IS_STATICALLY_ALLOCATED;

                traceSTREAM_CREATE( pxStream, xStreamType );

                /* MISRA Ref 11.3.1 [Misaligned access] */
                /* More details at: https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/MISRA.md#rule-113 */
                /* coverity[misra_c_2012_rule_11_3_violation] */
                xReturn = ( StreamHandle_t ) pxStaticStream;
            }
            else
            {
                xReturn = NULL;
                traceSTREAM_CREATE_STATIC_FAILED( xReturn, xStreamType );
            }

            traceRETURN_xStreamGenericCreateStatic( xReturn );

            return xReturn;
        }
    #endif /* ( configSUPPORT_STATIC_ALLOCATION == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configSUPPORT_STATIC_ALLOCATION == 1 )
        BaseType_t xStreamGetStaticBuffers( StreamHandle_t xStream,
                                                  uint8_t ** ppucStreamStorageArea,
                                                  StaticStream_t ** ppxStaticStream )
        {
            BaseType_t xReturn;
            Stream_t * const pxStream = xStream;

            traceENTER_xStreamGetStaticBuffers( xStream, ppucStreamStorageArea, ppxStaticStream );

            configASSERT( pxStream );
            configASSERT( ppucStreamStorageArea );
            configASSERT( ppxStaticStream );

            if( ( pxStream->ucFlags & sbFLAGS_IS_STATICALLY_ALLOCATED ) != ( uint8_t ) 0 )
            {
                *ppucStreamStorageArea = pxStream->pucBuffer;
                /* MISRA Ref 11.3.1 [Misaligned access] */
                /* More details at: https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/MISRA.md#rule-113 */
                /* coverity[misra_c_2012_rule_11_3_violation] */
                *ppxStaticStream = ( StaticStream_t * ) pxStream;
                xReturn = pdTRUE;
            }
            else
            {
                xReturn = pdFALSE;
            }

            traceRETURN_xStreamGetStaticBuffers( xReturn );

            return xReturn;
        }
    #endif /* configSUPPORT_STATIC_ALLOCATION */
/*-----------------------------------------------------------*/

    void vStreamDelete( StreamHandle_t xStream )
    {
        Stream_t * pxStream = xStream;

        traceENTER_vStreamDelete( xStream );

        configASSERT( pxStream );

        traceSTREAM_DELETE( xStream );

        if( ( pxStream->ucFlags & sbFLAGS_IS_STATICALLY_ALLOCATED ) == ( uint8_t ) pdFALSE )
        {
            #if ( configSUPPORT_DYNAMIC_ALLOCATION == 1 )
                {
                    /* Both the structure and the buffer were allocated using a single call
                    * to pvPortMalloc(), hence only one call to vPortFree() is required. */
                    vPortFree( ( void * ) pxStream );
                }
            #else
                {
                    /* Should not be possible to get here, ucFlags must be corrupt.
                     * Force an assert. */
                    configASSERT( xStream == ( StreamHandle_t ) ~0 );
                }
            #endif
        }
        else
        {
            /* The structure and buffer were not allocated dynamically and cannot be
             * freed - just scrub the structure so future use will assert. */
            ( void ) memset( pxStream, 0x00, sizeof( Stream_t ) );
        }

        traceRETURN_vStreamDelete();
    }
/*-----------------------------------------------------------*/

    BaseType_t xStreamReset( StreamHandle_t xStream )
    {
        Stream_t * const pxStream = xStream;
        BaseType_t xReturn = pdFAIL;
        StreamCallbackFunction_t pxSendCallback = NULL, pxReceiveCallback = NULL;

        #if ( configUSE_TRACE_FACILITY == 1 )
            UBaseType_t uxStreamNumber;
        #endif

        traceENTER_xStreamReset( xStream );

        configASSERT( pxStream );

        #if ( configUSE_TRACE_FACILITY == 1 )
            {
                /* Store the stream buffer number so it can be restored after the
                 * reset. */
                uxStreamNumber = pxStream->uxStreamNumber;
            }
        #endif

        /* Can only reset a message buffer if there are no tasks blocked on it. */
        taskENTER_CRITICAL();
        {
            if( ( pxStream->xTaskWaitingToReceive == NULL ) && ( pxStream->xTaskWaitingToSend == NULL ) )
            {
                #if ( configUSE_SB_COMPLETED_CALLBACK == 1 )
                    {
                        pxSendCallback = pxStream->pxSendCompletedCallback;
                        pxReceiveCallback = pxStream->pxReceiveCompletedCallback;
                    }
                #endif

                prvInitialiseNewStream( pxStream,
                                              pxStream->pucBuffer,
                                              pxStream->xLength,
                                              pxStream->xTriggerLevelBytes,
                                              pxStream->ucFlags,
                                              pxSendCallback,
                                              pxReceiveCallback );

                #if ( configUSE_TRACE_FACILITY == 1 )
                    {
                        pxStream->uxStreamNumber = uxStreamNumber;
                    }
                #endif

                traceSTREAM_RESET( xStream );

                xReturn = pdPASS;
            }
        }
        taskEXIT_CRITICAL();

        traceRETURN_xStreamReset( xReturn );

        return xReturn;
    }
/*-----------------------------------------------------------*/

    BaseType_t xStreamResetFromISR( StreamHandle_t xStream )
    {
        Stream_t * const pxStream = xStream;
        BaseType_t xReturn = pdFAIL;
        StreamCallbackFunction_t pxSendCallback = NULL, pxReceiveCallback = NULL;
        UBaseType_t uxSavedInterruptStatus;

        #if ( configUSE_TRACE_FACILITY == 1 )
            UBaseType_t uxStreamNumber;
        #endif

        traceENTER_xStreamResetFromISR( xStream );

        configASSERT( pxStream );

        #if ( configUSE_TRACE_FACILITY == 1 )
            {
                /* Store the stream buffer number so it can be restored after the
                 * reset. */
                uxStreamNumber = pxStream->uxStreamNumber;
            }
        #endif

        /* Can only reset a message buffer if there are no tasks blocked on it. */
        /* MISRA Ref 4.7.1 [Return value shall be checked] */
        /* More details at: https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/MISRA.md#dir-47 */
        /* coverity[misra_c_2012_directive_4_7_violation] */
        uxSavedInterruptStatus = taskENTER_CRITICAL_FROM_ISR();
        {
            if( ( pxStream->xTaskWaitingToReceive == NULL ) && ( pxStream->xTaskWaitingToSend == NULL ) )
            {
                #if ( configUSE_SB_COMPLETED_CALLBACK == 1 )
                    {
                        pxSendCallback = pxStream->pxSendCompletedCallback;
                        pxReceiveCallback = pxStream->pxReceiveCompletedCallback;
                    }
                #endif

                prvInitialiseNewStream( pxStream,
                                              pxStream->pucBuffer,
                                              pxStream->xLength,
                                              pxStream->xTriggerLevelBytes,
                                              pxStream->ucFlags,
                                              pxSendCallback,
                                              pxReceiveCallback );

                #if ( configUSE_TRACE_FACILITY == 1 )
                    {
                        pxStream->uxStreamNumber = uxStreamNumber;
                    }
                #endif

                traceSTREAM_RESET_FROM_ISR( xStream );

                xReturn = pdPASS;
            }
        }
        taskEXIT_CRITICAL_FROM_ISR( uxSavedInterruptStatus );

        traceRETURN_xStreamResetFromISR( xReturn );

        return xReturn;
    }
/*-----------------------------------------------------------*/

    BaseType_t xStreamSetTriggerLevel( StreamHandle_t xStream,
                                             size_t xTriggerLevel )
    {
        Stream_t * const pxStream = xStream;
        BaseType_t xReturn;

        traceENTER_xStreamSetTriggerLevel( xStream, xTriggerLevel );

        configASSERT( pxStream );

        /* It is not valid for the trigger level to be 0. */
        if( xTriggerLevel == ( size_t ) 0 )
        {
            xTriggerLevel = ( size_t ) 1;
        }

        /* The trigger level is the number of bytes that must be in the stream
         * buffer before a task that is waiting for data is unblocked. */
        if( xTriggerLevel < pxStream->xLength )
        {
            pxStream->xTriggerLevelBytes = xTriggerLevel;
            xReturn = pdPASS;
        }
        else
        {
            xReturn = pdFALSE;
        }

        traceRETURN_xStreamSetTriggerLevel( xReturn );

        return xReturn;
    }
/*-----------------------------------------------------------*/

    size_t xStreamSpacesAvailable( StreamHandle_t xStream )
    {
        const Stream_t * const pxStream = xStream;
        size_t xSpace;
        size_t xOriginalTail;

        traceENTER_xStreamSpacesAvailable( xStream );

        configASSERT( pxStream );

        /* The code below reads xTail and then xHead.  This is safe if the stream
         * buffer is updated once between the two reads - but not if the stream buffer
         * is updated more than once between the two reads - hence the loop. */
        do
        {
            xOriginalTail = pxStream->xTail;
            xSpace = pxStream->xLength + pxStream->xTail;
            xSpace -= pxStream->xHead;
        } while( xOriginalTail != pxStream->xTail );

        xSpace -= ( size_t ) 1;

        if( xSpace >= pxStream->xLength )
        {
            xSpace -= pxStream->xLength;
        }
        else
        {
            mtCOVERAGE_TEST_MARKER();
        }

        traceRETURN_xStreamSpacesAvailable( xSpace );

        return xSpace;
    }
/*-----------------------------------------------------------*/

    size_t xStreamBytesAvailable( StreamHandle_t xStream )
    {
        const Stream_t * const pxStream = xStream;
        size_t xReturn;

        traceENTER_xStreamBytesAvailable( xStream );

        configASSERT( pxStream );

        xReturn = prvBytesInBuffer( pxStream );

        traceRETURN_xStreamBytesAvailable( xReturn );

        return xReturn;
    }
/*-----------------------------------------------------------*/

    size_t xStreamSend( StreamHandle_t xStream,
                              const void * pvTxData,
                              size_t xDataLengthBytes,
                              TickType_t xTicksToWait )
    {
        Stream_t * const pxStream = xStream;
        size_t xReturn, xSpace = 0;
        size_t xRequiredSpace = xDataLengthBytes;
        TimeOut_t xTimeOut;
        size_t xMaxReportedSpace = 0;

        traceENTER_xStreamSend( xStream, pvTxData, xDataLengthBytes, xTicksToWait );

        configASSERT( pvTxData );
        configASSERT( pxStream );

        /* The maximum amount of space a stream buffer will ever report is its length
         * minus 1. */
        xMaxReportedSpace = pxStream->xLength - ( size_t ) 1;

        /* This send function is used to write to both message buffers and stream
         * buffers.  If this is a message buffer then the space needed must be
         * increased by the amount of bytes needed to store the length of the
         * message. */
        if( ( pxStream->ucFlags & sbFLAGS_IS_MESSAGE_BUFFER ) != ( uint8_t ) 0 )
        {
            xRequiredSpace += sbBYTES_TO_STORE_MESSAGE_LENGTH;

            /* Overflow? */
            configASSERT( xRequiredSpace > xDataLengthBytes );

            /* If this is a message buffer then it must be possible to write the
             * whole message. */
            if( xRequiredSpace > xMaxReportedSpace )
            {
                /* The message would not fit even if the entire buffer was empty,
                 * so don't wait for space. */
                xTicksToWait = ( TickType_t ) 0;
            }
            else
            {
                mtCOVERAGE_TEST_MARKER();
            }
        }
        else
        {
            /* If this is a stream buffer then it is acceptable to write only part
             * of the message to the buffer.  Cap the length to the total length of
             * the buffer. */
            if( xRequiredSpace > xMaxReportedSpace )
            {
                xRequiredSpace = xMaxReportedSpace;
            }
            else
            {
                mtCOVERAGE_TEST_MARKER();
            }
        }

        if( xTicksToWait != ( TickType_t ) 0 )
        {
            vTaskSetTimeOutState( &xTimeOut );

            do
            {
                /* Wait until the required number of bytes are free in the message
                 * buffer. */
                taskENTER_CRITICAL();
                {
                    xSpace = xStreamSpacesAvailable( pxStream );

                    if( xSpace < xRequiredSpace )
                    {
                        /* Clear notification state as going to wait for space. */
                        ( void ) xTaskNotifyStateClearIndexed( NULL, pxStream->uxNotificationIndex );

                        /* Should only be one writer. */
                        configASSERT( pxStream->xTaskWaitingToSend == NULL );
                        pxStream->xTaskWaitingToSend = xTaskGetCurrentTaskHandle();
                    }
                    else
                    {
                        taskEXIT_CRITICAL();
                        break;
                    }
                }
                taskEXIT_CRITICAL();

                traceBLOCKING_ON_STREAM_SEND( xStream );
                ( void ) xTaskNotifyWaitIndexed( pxStream->uxNotificationIndex, ( uint32_t ) 0, ( uint32_t ) 0, NULL, xTicksToWait );
                pxStream->xTaskWaitingToSend = NULL;
            } while( xTaskCheckForTimeOut( &xTimeOut, &xTicksToWait ) == pdFALSE );
        }
        else
        {
            mtCOVERAGE_TEST_MARKER();
        }

        if( xSpace == ( size_t ) 0 )
        {
            xSpace = xStreamSpacesAvailable( pxStream );
        }
        else
        {
            mtCOVERAGE_TEST_MARKER();
        }

        xReturn = prvWriteMessageToBuffer( pxStream, pvTxData, xDataLengthBytes, xSpace, xRequiredSpace );

        if( xReturn > ( size_t ) 0 )
        {
            traceSTREAM_SEND( xStream, xReturn );

            /* Was a task waiting for the data? */
            if( prvBytesInBufferMeetTriggerLevel( pxStream, prvBytesInBuffer( pxStream ) ) != pdFALSE )
            {
                prvSEND_COMPLETED( pxStream );
            }
            else
            {
                mtCOVERAGE_TEST_MARKER();
            }
        }
        else
        {
            mtCOVERAGE_TEST_MARKER();
            traceSTREAM_SEND_FAILED( xStream );
        }

        traceRETURN_xStreamSend( xReturn );

        return xReturn;
    }
/*-----------------------------------------------------------*/

    size_t xStreamSendFromISR( StreamHandle_t xStream,
                                     const void * pvTxData,
                                     size_t xDataLengthBytes,
                                     BaseType_t * const pxHigherPriorityTaskWoken )
    {
        Stream_t * const pxStream = xStream;
        size_t xReturn, xSpace;
        size_t xRequiredSpace = xDataLengthBytes;

        traceENTER_xStreamSendFromISR( xStream, pvTxData, xDataLengthBytes, pxHigherPriorityTaskWoken );

        configASSERT( pvTxData );
        configASSERT( pxStream );

        /* This send function is used to write to both message buffers and stream
         * buffers.  If this is a message buffer then the space needed must be
         * increased by the amount of bytes needed to store the length of the
         * message. */
        if( ( pxStream->ucFlags & sbFLAGS_IS_MESSAGE_BUFFER ) != ( uint8_t ) 0 )
        {
            xRequiredSpace += sbBYTES_TO_STORE_MESSAGE_LENGTH;

            /* Overflow? */
            configASSERT( xRequiredSpace > xDataLengthBytes );
        }
        else
        {
            mtCOVERAGE_TEST_MARKER();
        }

        xSpace = xStreamSpacesAvailable( pxStream );
        xReturn = prvWriteMessageToBuffer( pxStream, pvTxData, xDataLengthBytes, xSpace, xRequiredSpace );

        if( xReturn > ( size_t ) 0 )
        {
            /* Was a task waiting for the data? */
            if( prvBytesInBufferMeetTriggerLevel( pxStream, prvBytesInBuffer( pxStream ) ) != pdFALSE )
            {
                /* MISRA Ref 4.7.1 [Return value shall be checked] */
                /* More details at: https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/MISRA.md#dir-47 */
                /* coverity[misra_c_2012_directive_4_7_violation] */
                prvSEND_COMPLETE_FROM_ISR( pxStream, pxHigherPriorityTaskWoken );
            }
            else
            {
                mtCOVERAGE_TEST_MARKER();
            }
        }
        else
        {
            mtCOVERAGE_TEST_MARKER();
        }

        traceSTREAM_SEND_FROM_ISR( xStream, xReturn );
        traceRETURN_xStreamSendFromISR( xReturn );

        return xReturn;
    }
/*-----------------------------------------------------------*/

    static size_t prvWriteMessageToBuffer( Stream_t * const pxStream,
                                           const void * pvTxData,
                                           size_t xDataLengthBytes,
                                           size_t xSpace,
                                           size_t xRequiredSpace )
    {
        size_t xNextHead = pxStream->xHead;
        configMESSAGE_BUFFER_LENGTH_TYPE xMessageLength;

        if( ( pxStream->ucFlags & sbFLAGS_IS_MESSAGE_BUFFER ) != ( uint8_t ) 0 )
        {
            /* This is a message buffer, as opposed to a stream buffer. */

            /* Convert xDataLengthBytes to the message length type. */
            xMessageLength = ( configMESSAGE_BUFFER_LENGTH_TYPE ) xDataLengthBytes;

            /* Ensure the data length given fits within configMESSAGE_BUFFER_LENGTH_TYPE. */
            configASSERT( ( size_t ) xMessageLength == xDataLengthBytes );

            if( xSpace >= xRequiredSpace )
            {
                /* There is enough space to write both the message length and the message
                 * itself into the buffer.  Start by writing the length of the data, the data
                 * itself will be written later in this function. */
                xNextHead = prvWriteBytesToBuffer( pxStream, ( const uint8_t * ) &( xMessageLength ), sbBYTES_TO_STORE_MESSAGE_LENGTH, xNextHead );
            }
            else
            {
                /* Not enough space, so do not write data to the buffer. */
                xDataLengthBytes = 0;
            }
        }
        else
        {
            /* This is a stream buffer, as opposed to a message buffer, so writing a
             * stream of bytes rather than discrete messages.  Plan to write as many
             * bytes as possible. */
            xDataLengthBytes = configMIN( xDataLengthBytes, xSpace );
        }

        if( xDataLengthBytes != ( size_t ) 0 )
        {
            /* Write the data to the buffer. */
            /* MISRA Ref 11.5.5 [Void pointer assignment] */
            /* More details at: https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/MISRA.md#rule-115 */
            /* coverity[misra_c_2012_rule_11_5_violation] */
            pxStream->xHead = prvWriteBytesToBuffer( pxStream, ( const uint8_t * ) pvTxData, xDataLengthBytes, xNextHead );
        }

        return xDataLengthBytes;
    }
/*-----------------------------------------------------------*/

    size_t xStreamReceive( StreamHandle_t xStream,
                                 void * pvRxData,
                                 size_t xBufferLengthBytes,
                                 TickType_t xTicksToWait )
    {
        Stream_t * const pxStream = xStream;
        size_t xReceivedLength = 0, xBytesAvailable, xBytesToStoreMessageLength;

        traceENTER_xStreamReceive( xStream, pvRxData, xBufferLengthBytes, xTicksToWait );

        configASSERT( pvRxData );
        configASSERT( pxStream );

        /* This receive function is used by both message buffers, which store
         * discrete messages, and stream buffers, which store a continuous stream of
         * bytes.  Discrete messages include an additional
         * sbBYTES_TO_STORE_MESSAGE_LENGTH bytes that hold the length of the
         * message. */
        if( ( pxStream->ucFlags & sbFLAGS_IS_MESSAGE_BUFFER ) != ( uint8_t ) 0 )
        {
            xBytesToStoreMessageLength = sbBYTES_TO_STORE_MESSAGE_LENGTH;
        }
        else if( ( pxStream->ucFlags & sbFLAGS_IS_BATCHING_BUFFER ) != ( uint8_t ) 0 )
        {
            /* Force task to block if the batching buffer contains less bytes than
             * the trigger level. */
            xBytesToStoreMessageLength = pxStream->xTriggerLevelBytes;
        }
        else
        {
            xBytesToStoreMessageLength = 0;
        }

        if( xTicksToWait != ( TickType_t ) 0 )
        {
            /* Checking if there is data and clearing the notification state must be
             * performed atomically. */
            taskENTER_CRITICAL();
            {
                xBytesAvailable = prvBytesInBuffer( pxStream );

                /* If this function was invoked by a message buffer read then
                 * xBytesToStoreMessageLength holds the number of bytes used to hold
                 * the length of the next discrete message.  If this function was
                 * invoked by a stream buffer read then xBytesToStoreMessageLength will
                 * be 0. If this function was invoked by a stream batch buffer read
                 * then xBytesToStoreMessageLength will be xTriggerLevelBytes value
                 * for the buffer.*/
                if( xBytesAvailable <= xBytesToStoreMessageLength )
                {
                    /* Clear notification state as going to wait for data. */
                    ( void ) xTaskNotifyStateClearIndexed( NULL, pxStream->uxNotificationIndex );

                    /* Should only be one reader. */
                    configASSERT( pxStream->xTaskWaitingToReceive == NULL );
                    pxStream->xTaskWaitingToReceive = xTaskGetCurrentTaskHandle();
                }
                else
                {
                    mtCOVERAGE_TEST_MARKER();
                }
            }
            taskEXIT_CRITICAL();

            if( xBytesAvailable <= xBytesToStoreMessageLength )
            {
                /* Wait for data to be available. */
                traceBLOCKING_ON_STREAM_RECEIVE( xStream );
                ( void ) xTaskNotifyWaitIndexed( pxStream->uxNotificationIndex, ( uint32_t ) 0, ( uint32_t ) 0, NULL, xTicksToWait );
                pxStream->xTaskWaitingToReceive = NULL;

                /* Recheck the data available after blocking. */
                xBytesAvailable = prvBytesInBuffer( pxStream );
            }
            else
            {
                mtCOVERAGE_TEST_MARKER();
            }
        }
        else
        {
            xBytesAvailable = prvBytesInBuffer( pxStream );
        }

        /* Whether receiving a discrete message (where xBytesToStoreMessageLength
         * holds the number of bytes used to store the message length) or a stream of
         * bytes (where xBytesToStoreMessageLength is zero), the number of bytes
         * available must be greater than xBytesToStoreMessageLength to be able to
         * read bytes from the buffer. */
        if( xBytesAvailable > xBytesToStoreMessageLength )
        {
            xReceivedLength = prvReadMessageFromBuffer( pxStream, pvRxData, xBufferLengthBytes, xBytesAvailable );

            /* Was a task waiting for space in the buffer? */
            if( xReceivedLength != ( size_t ) 0 )
            {
                traceSTREAM_RECEIVE( xStream, xReceivedLength );
                prvRECEIVE_COMPLETED( xStream );
            }
            else
            {
                mtCOVERAGE_TEST_MARKER();
            }
        }
        else
        {
            traceSTREAM_RECEIVE_FAILED( xStream );
            mtCOVERAGE_TEST_MARKER();
        }

        traceRETURN_xStreamReceive( xReceivedLength );

        return xReceivedLength;
    }
/*-----------------------------------------------------------*/

    size_t xStreamNextMessageLengthBytes( StreamHandle_t xStream )
    {
        Stream_t * const pxStream = xStream;
        size_t xReturn, xBytesAvailable;
        configMESSAGE_BUFFER_LENGTH_TYPE xTempReturn;

        traceENTER_xStreamNextMessageLengthBytes( xStream );

        configASSERT( pxStream );

        /* Ensure the stream buffer is being used as a message buffer. */
        if( ( pxStream->ucFlags & sbFLAGS_IS_MESSAGE_BUFFER ) != ( uint8_t ) 0 )
        {
            xBytesAvailable = prvBytesInBuffer( pxStream );

            if( xBytesAvailable > sbBYTES_TO_STORE_MESSAGE_LENGTH )
            {
                /* The number of bytes available is greater than the number of bytes
                 * required to hold the length of the next message, so another message
                 * is available. */
                ( void ) prvReadBytesFromBuffer( pxStream, ( uint8_t * ) &xTempReturn, sbBYTES_TO_STORE_MESSAGE_LENGTH, pxStream->xTail );
                xReturn = ( size_t ) xTempReturn;
            }
            else
            {
                /* The minimum amount of bytes in a message buffer is
                 * ( sbBYTES_TO_STORE_MESSAGE_LENGTH + 1 ), so if xBytesAvailable is
                 * less than sbBYTES_TO_STORE_MESSAGE_LENGTH the only other valid
                 * value is 0. */
                configASSERT( xBytesAvailable == 0 );
                xReturn = 0;
            }
        }
        else
        {
            xReturn = 0;
        }

        traceRETURN_xStreamNextMessageLengthBytes( xReturn );

        return xReturn;
    }
/*-----------------------------------------------------------*/

    size_t xStreamReceiveFromISR( StreamHandle_t xStream,
                                        void * pvRxData,
                                        size_t xBufferLengthBytes,
                                        BaseType_t * const pxHigherPriorityTaskWoken )
    {
        Stream_t * const pxStream = xStream;
        size_t xReceivedLength = 0, xBytesAvailable, xBytesToStoreMessageLength;

        traceENTER_xStreamReceiveFromISR( xStream, pvRxData, xBufferLengthBytes, pxHigherPriorityTaskWoken );

        configASSERT( pvRxData );
        configASSERT( pxStream );

        /* This receive function is used by both message buffers, which store
         * discrete messages, and stream buffers, which store a continuous stream of
         * bytes.  Discrete messages include an additional
         * sbBYTES_TO_STORE_MESSAGE_LENGTH bytes that hold the length of the
         * message. */
        if( ( pxStream->ucFlags & sbFLAGS_IS_MESSAGE_BUFFER ) != ( uint8_t ) 0 )
        {
            xBytesToStoreMessageLength = sbBYTES_TO_STORE_MESSAGE_LENGTH;
        }
        else
        {
            xBytesToStoreMessageLength = 0;
        }

        xBytesAvailable = prvBytesInBuffer( pxStream );

        /* Whether receiving a discrete message (where xBytesToStoreMessageLength
         * holds the number of bytes used to store the message length) or a stream of
         * bytes (where xBytesToStoreMessageLength is zero), the number of bytes
         * available must be greater than xBytesToStoreMessageLength to be able to
         * read bytes from the buffer. */
        if( xBytesAvailable > xBytesToStoreMessageLength )
        {
            xReceivedLength = prvReadMessageFromBuffer( pxStream, pvRxData, xBufferLengthBytes, xBytesAvailable );

            /* Was a task waiting for space in the buffer? */
            if( xReceivedLength != ( size_t ) 0 )
            {
                /* MISRA Ref 4.7.1 [Return value shall be checked] */
                /* More details at: https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/MISRA.md#dir-47 */
                /* coverity[misra_c_2012_directive_4_7_violation] */
                prvRECEIVE_COMPLETED_FROM_ISR( pxStream, pxHigherPriorityTaskWoken );
            }
            else
            {
                mtCOVERAGE_TEST_MARKER();
            }
        }
        else
        {
            mtCOVERAGE_TEST_MARKER();
        }

        traceSTREAM_RECEIVE_FROM_ISR( xStream, xReceivedLength );
        traceRETURN_xStreamReceiveFromISR( xReceivedLength );

        return xReceivedLength;
    }
/*-----------------------------------------------------------*/

    static size_t prvReadMessageFromBuffer( Stream_t * pxStream,
                                            void * pvRxData,
                                            size_t xBufferLengthBytes,
                                            size_t xBytesAvailable )
    {
        size_t xCount, xNextMessageLength;
        configMESSAGE_BUFFER_LENGTH_TYPE xTempNextMessageLength;
        size_t xNextTail = pxStream->xTail;

        if( ( pxStream->ucFlags & sbFLAGS_IS_MESSAGE_BUFFER ) != ( uint8_t ) 0 )
        {
            /* A discrete message is being received.  First receive the length
             * of the message. */
            xNextTail = prvReadBytesFromBuffer( pxStream, ( uint8_t * ) &xTempNextMessageLength, sbBYTES_TO_STORE_MESSAGE_LENGTH, xNextTail );
            xNextMessageLength = ( size_t ) xTempNextMessageLength;

            /* Reduce the number of bytes available by the number of bytes just
             * read out. */
            xBytesAvailable -= sbBYTES_TO_STORE_MESSAGE_LENGTH;

            /* Check there is enough space in the buffer provided by the
             * user. */
            if( xNextMessageLength > xBufferLengthBytes )
            {
                /* The user has provided insufficient space to read the message. */
                xNextMessageLength = 0;
            }
            else
            {
                mtCOVERAGE_TEST_MARKER();
            }
        }
        else
        {
            /* A stream of bytes is being received (as opposed to a discrete
             * message), so read as many bytes as possible. */
            xNextMessageLength = xBufferLengthBytes;
        }

        /* Use the minimum of the wanted bytes and the available bytes. */
        xCount = configMIN( xNextMessageLength, xBytesAvailable );

        if( xCount != ( size_t ) 0 )
        {
            /* Read the actual data and update the tail to mark the data as officially consumed. */
            /* MISRA Ref 11.5.5 [Void pointer assignment] */
            /* More details at: https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/MISRA.md#rule-115 */
            /* coverity[misra_c_2012_rule_11_5_violation] */
            pxStream->xTail = prvReadBytesFromBuffer( pxStream, ( uint8_t * ) pvRxData, xCount, xNextTail );
        }

        return xCount;
    }
/*-----------------------------------------------------------*/

    BaseType_t xStreamIsEmpty( StreamHandle_t xStream )
    {
        const Stream_t * const pxStream = xStream;
        BaseType_t xReturn;
        size_t xTail;

        traceENTER_xStreamIsEmpty( xStream );

        configASSERT( pxStream );

        /* True if no bytes are available. */
        xTail = pxStream->xTail;

        if( pxStream->xHead == xTail )
        {
            xReturn = pdTRUE;
        }
        else
        {
            xReturn = pdFALSE;
        }

        traceRETURN_xStreamIsEmpty( xReturn );

        return xReturn;
    }
/*-----------------------------------------------------------*/

    BaseType_t xStreamIsFull( StreamHandle_t xStream )
    {
        BaseType_t xReturn;
        size_t xBytesToStoreMessageLength;
        const Stream_t * const pxStream = xStream;

        traceENTER_xStreamIsFull( xStream );

        configASSERT( pxStream );

        /* This generic version of the receive function is used by both message
         * buffers, which store discrete messages, and stream buffers, which store a
         * continuous stream of bytes.  Discrete messages include an additional
         * sbBYTES_TO_STORE_MESSAGE_LENGTH bytes that hold the length of the message. */
        if( ( pxStream->ucFlags & sbFLAGS_IS_MESSAGE_BUFFER ) != ( uint8_t ) 0 )
        {
            xBytesToStoreMessageLength = sbBYTES_TO_STORE_MESSAGE_LENGTH;
        }
        else
        {
            xBytesToStoreMessageLength = 0;
        }

        /* True if the available space equals zero. */
        if( xStreamSpacesAvailable( xStream ) <= xBytesToStoreMessageLength )
        {
            xReturn = pdTRUE;
        }
        else
        {
            xReturn = pdFALSE;
        }

        traceRETURN_xStreamIsFull( xReturn );

        return xReturn;
    }
/*-----------------------------------------------------------*/

    BaseType_t xStreamSendCompletedFromISR( StreamHandle_t xStream,
                                                  BaseType_t * pxHigherPriorityTaskWoken )
    {
        Stream_t * const pxStream = xStream;
        BaseType_t xReturn;
        UBaseType_t uxSavedInterruptStatus;

        traceENTER_xStreamSendCompletedFromISR( xStream, pxHigherPriorityTaskWoken );

        configASSERT( pxStream );

        /* MISRA Ref 4.7.1 [Return value shall be checked] */
        /* More details at: https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/MISRA.md#dir-47 */
        /* coverity[misra_c_2012_directive_4_7_violation] */
        uxSavedInterruptStatus = taskENTER_CRITICAL_FROM_ISR();
        {
            if( ( pxStream )->xTaskWaitingToReceive != NULL )
            {
                ( void ) xTaskNotifyIndexedFromISR( ( pxStream )->xTaskWaitingToReceive,
                                                    ( pxStream )->uxNotificationIndex,
                                                    ( uint32_t ) 0,
                                                    eNoAction,
                                                    pxHigherPriorityTaskWoken );
                ( pxStream )->xTaskWaitingToReceive = NULL;
                xReturn = pdTRUE;
            }
            else
            {
                xReturn = pdFALSE;
            }
        }
        taskEXIT_CRITICAL_FROM_ISR( uxSavedInterruptStatus );

        traceRETURN_xStreamSendCompletedFromISR( xReturn );

        return xReturn;
    }
/*-----------------------------------------------------------*/

    BaseType_t xStreamReceiveCompletedFromISR( StreamHandle_t xStream,
                                                     BaseType_t * pxHigherPriorityTaskWoken )
    {
        Stream_t * const pxStream = xStream;
        BaseType_t xReturn;
        UBaseType_t uxSavedInterruptStatus;

        traceENTER_xStreamReceiveCompletedFromISR( xStream, pxHigherPriorityTaskWoken );

        configASSERT( pxStream );

        /* MISRA Ref 4.7.1 [Return value shall be checked] */
        /* More details at: https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/MISRA.md#dir-47 */
        /* coverity[misra_c_2012_directive_4_7_violation] */
        uxSavedInterruptStatus = taskENTER_CRITICAL_FROM_ISR();
        {
            if( ( pxStream )->xTaskWaitingToSend != NULL )
            {
                ( void ) xTaskNotifyIndexedFromISR( ( pxStream )->xTaskWaitingToSend,
                                                    ( pxStream )->uxNotificationIndex,
                                                    ( uint32_t ) 0,
                                                    eNoAction,
                                                    pxHigherPriorityTaskWoken );
                ( pxStream )->xTaskWaitingToSend = NULL;
                xReturn = pdTRUE;
            }
            else
            {
                xReturn = pdFALSE;
            }
        }
        taskEXIT_CRITICAL_FROM_ISR( uxSavedInterruptStatus );

        traceRETURN_xStreamReceiveCompletedFromISR( xReturn );

        return xReturn;
    }
/*-----------------------------------------------------------*/

    static size_t prvWriteBytesToBuffer( Stream_t * const pxStream,
                                         const uint8_t * pucData,
                                         size_t xCount,
                                         size_t xHead )
    {
        size_t xFirstLength;

        configASSERT( xCount > ( size_t ) 0 );

        /* Calculate the number of bytes that can be added in the first write -
         * which may be less than the total number of bytes that need to be added if
         * the buffer will wrap back to the beginning. */
        xFirstLength = configMIN( pxStream->xLength - xHead, xCount );

        /* Write as many bytes as can be written in the first write. */
        configASSERT( ( xHead + xFirstLength ) <= pxStream->xLength );
        ( void ) memcpy( ( void * ) ( &( pxStream->pucBuffer[ xHead ] ) ), ( const void * ) pucData, xFirstLength );

        /* If the number of bytes written was less than the number that could be
         * written in the first write... */
        if( xCount > xFirstLength )
        {
            /* ...then write the remaining bytes to the start of the buffer. */
            configASSERT( ( xCount - xFirstLength ) <= pxStream->xLength );
            ( void ) memcpy( ( void * ) pxStream->pucBuffer, ( const void * ) &( pucData[ xFirstLength ] ), xCount - xFirstLength );
        }
        else
        {
            mtCOVERAGE_TEST_MARKER();
        }

        xHead += xCount;

        if( xHead >= pxStream->xLength )
        {
            xHead -= pxStream->xLength;
        }
        else
        {
            mtCOVERAGE_TEST_MARKER();
        }

        return xHead;
    }
/*-----------------------------------------------------------*/

    static size_t prvReadBytesFromBuffer( Stream_t * pxStream,
                                          uint8_t * pucData,
                                          size_t xCount,
                                          size_t xTail )
    {
        size_t xFirstLength;

        configASSERT( xCount != ( size_t ) 0 );

        /* Calculate the number of bytes that can be read - which may be
         * less than the number wanted if the data wraps around to the start of
         * the buffer. */
        xFirstLength = configMIN( pxStream->xLength - xTail, xCount );

        /* Obtain the number of bytes it is possible to obtain in the first
         * read.  Asserts check bounds of read and write. */
        configASSERT( xFirstLength <= xCount );
        configASSERT( ( xTail + xFirstLength ) <= pxStream->xLength );
        ( void ) memcpy( ( void * ) pucData, ( const void * ) &( pxStream->pucBuffer[ xTail ] ), xFirstLength );

        /* If the total number of wanted bytes is greater than the number
         * that could be read in the first read... */
        if( xCount > xFirstLength )
        {
            /* ...then read the remaining bytes from the start of the buffer. */
            ( void ) memcpy( ( void * ) &( pucData[ xFirstLength ] ), ( void * ) ( pxStream->pucBuffer ), xCount - xFirstLength );
        }
        else
        {
            mtCOVERAGE_TEST_MARKER();
        }

        /* Move the tail pointer to effectively remove the data read from the buffer. */
        xTail += xCount;

        if( xTail >= pxStream->xLength )
        {
            xTail -= pxStream->xLength;
        }

        return xTail;
    }
/*-----------------------------------------------------------*/

    static size_t prvBytesInBuffer( const Stream_t * const pxStream )
    {
        /* Returns the distance between xTail and xHead. */
        size_t xCount;

        xCount = pxStream->xLength + pxStream->xHead;
        xCount -= pxStream->xTail;

        if( xCount >= pxStream->xLength )
        {
            xCount -= pxStream->xLength;
        }
        else
        {
            mtCOVERAGE_TEST_MARKER();
        }

        return xCount;
    }
/*-----------------------------------------------------------*/

    static BaseType_t prvBytesInBufferMeetTriggerLevel( const Stream_t * const pxStream,
                                                        size_t xBytesInBuffer )
    {
        BaseType_t xReturn = pdFALSE;

        if( ( pxStream->ucFlags & sbFLAGS_IS_BATCHING_BUFFER ) != ( uint8_t ) 0 )
        {
            if( xBytesInBuffer > pxStream->xTriggerLevelBytes )
            {
                xReturn = pdTRUE;
            }
            else
            {
                mtCOVERAGE_TEST_MARKER();
            }
        }
        else if( xBytesInBuffer >= pxStream->xTriggerLevelBytes )
        {
            xReturn = pdTRUE;
        }
        else
        {
            mtCOVERAGE_TEST_MARKER();
        }

        return xReturn;
    }
/*-----------------------------------------------------------*/

    static void prvInitialiseNewStream( Stream_t * const pxStream,
                                              uint8_t * const pucBuffer,
                                              size_t xBufferSizeBytes,
                                              size_t xTriggerLevelBytes,
                                              uint8_t ucFlags,
                                              StreamCallbackFunction_t pxSendCompletedCallback,
                                              StreamCallbackFunction_t pxReceiveCompletedCallback )
    {
        /* Assert here is deliberately writing to the entire buffer to ensure it can
         * be written to without generating exceptions, and is setting the buffer to a
         * known value to assist in development/debugging. */
        #if ( configASSERT_DEFINED == 1 )
            {
                /* The value written just has to be identifiable when looking at the
                 * memory.  Don't use 0xA5 as that is the stack fill value and could
                 * result in confusion as to what is actually being observed. */
        #define STREAM_WRITE_VALUE    ( 0x55 )
                configASSERT( memset( pucBuffer, ( int ) STREAM_WRITE_VALUE, xBufferSizeBytes ) == pucBuffer );
            }
        #endif

        ( void ) memset( ( void * ) pxStream, 0x00, sizeof( Stream_t ) );
        pxStream->pucBuffer = pucBuffer;
        pxStream->xLength = xBufferSizeBytes;
        pxStream->xTriggerLevelBytes = xTriggerLevelBytes;
        pxStream->ucFlags = ucFlags;
        pxStream->uxNotificationIndex = tskDEFAULT_INDEX_TO_NOTIFY;
        #if ( configUSE_SB_COMPLETED_CALLBACK == 1 )
            {
                pxStream->pxSendCompletedCallback = pxSendCompletedCallback;
                pxStream->pxReceiveCompletedCallback = pxReceiveCompletedCallback;
            }
        #else
            {
                /* MISRA Ref 11.1.1 [Object type casting] */
                /* More details at: https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/MISRA.md#rule-111 */
                /* coverity[misra_c_2012_rule_11_1_violation] */
                ( void ) pxSendCompletedCallback;

                /* MISRA Ref 11.1.1 [Object type casting] */
                /* More details at: https://github.com/FreeRTOS/FreeRTOS-Kernel/blob/main/MISRA.md#rule-111 */
                /* coverity[misra_c_2012_rule_11_1_violation] */
                ( void ) pxReceiveCompletedCallback;
            }
        #endif /* if ( configUSE_SB_COMPLETED_CALLBACK == 1 ) */
    }
/*-----------------------------------------------------------*/

    UBaseType_t uxStreamGetStreamNotificationIndex( StreamHandle_t xStream )
    {
        Stream_t * const pxStream = xStream;

        traceENTER_uxStreamGetStreamNotificationIndex( xStream );

        configASSERT( pxStream );

        traceRETURN_uxStreamGetStreamNotificationIndex( pxStream->uxNotificationIndex );

        return pxStream->uxNotificationIndex;
    }
/*-----------------------------------------------------------*/

    void vStreamSetStreamNotificationIndex( StreamHandle_t xStream,
                                                        UBaseType_t uxNotificationIndex )
    {
        Stream_t * const pxStream = xStream;

        traceENTER_vStreamSetStreamNotificationIndex( xStream, uxNotificationIndex );

        /* There should be no task waiting otherwise we'd never resume them. */
        configASSERT( ( pxStream != NULL ) && ( pxStream->xTaskWaitingToReceive == NULL ) );
        configASSERT( ( pxStream != NULL ) && ( pxStream->xTaskWaitingToSend == NULL ) );

        /* Check that the task notification index is valid. */
        configASSERT( uxNotificationIndex < configTASK_NOTIFICATION_ARRAY_ENTRIES );

        pxStream->uxNotificationIndex = uxNotificationIndex;

        traceRETURN_vStreamSetStreamNotificationIndex();
    }
/*-----------------------------------------------------------*/

    #if ( configUSE_TRACE_FACILITY == 1 )

        UBaseType_t uxStreamGetStreamNumber( StreamHandle_t xStream )
        {
            traceENTER_uxStreamGetStreamNumber( xStream );

            traceRETURN_uxStreamGetStreamNumber( xStream->uxStreamNumber );

            return xStream->uxStreamNumber;
        }

    #endif /* configUSE_TRACE_FACILITY */
/*-----------------------------------------------------------*/

    #if ( configUSE_TRACE_FACILITY == 1 )

        void vStreamSetStreamNumber( StreamHandle_t xStream,
                                                 UBaseType_t uxStreamNumber )
        {
            traceENTER_vStreamSetStreamNumber( xStream, uxStreamNumber );

            xStream->uxStreamNumber = uxStreamNumber;

            traceRETURN_vStreamSetStreamNumber();
        }

    #endif /* configUSE_TRACE_FACILITY */
/*-----------------------------------------------------------*/

    #if ( configUSE_TRACE_FACILITY == 1 )

        uint8_t ucStreamGetStreamType( StreamHandle_t xStream )
        {
            traceENTER_ucStreamGetStreamType( xStream );

            traceRETURN_ucStreamGetStreamType( ( uint8_t ) ( xStream->ucFlags & sbFLAGS_IS_MESSAGE_BUFFER ) );

            return( ( uint8_t ) ( xStream->ucFlags & sbFLAGS_IS_MESSAGE_BUFFER ) );
        }

    #endif /* configUSE_TRACE_FACILITY */
/*-----------------------------------------------------------*/

/* This entire source file will be skipped if the application is not configured
 * to include stream buffer functionality. This #if is closed at the very bottom
 * of this file. If you want to include stream buffers then ensure
 * configUSE_STREAMS is set to 1 in FreeRTOSConfig.h. */
#endif /* configUSE_STREAMS == 1 */
