# urtos — Thay đổi so với FreeRTOS Kernel gốc

> Written for: kỹ sư bảo trì urtos và người cần biết vì sao một API hoặc macro không còn tồn tại khi so sánh với FreeRTOS gốc.

Mốc so sánh là commit upstream `c47de1b5f` (nhánh `main` của FreeRTOS-Kernel, `Fix function names in task.h doc comment (#1555)`). Commit `2309a146d init(urtos)` trên repo này là điểm bắt đầu của urtos và đã chứa trạng thái tái cấu trúc.

## 1. Thay đổi cấu trúc thư mục

| Gốc FreeRTOS | urtos | Ghi chú |
| --- | --- | --- |
| `tasks.c`, `list.c`, `queue.c`, `timers.c`, `event_groups.c`, `stream_buffer.c` (root) | `kernel/<module>/` (`tasks/`, `list/`, `queue/`, `timers/`, `event/`, `stream/`) | Mỗi module một thư mục. `event_groups` đổi tên thành `event`, `stream_buffer` đổi tên thành `stream` (xem mục 6) |
| `include/` | `kernel/include/api/`, `kernel/include/port/` | Tách public API và header liên quan port |
| `portable/` | Không có trong repo | Port do project cung cấp |
| `portable/MemMang/heap_4.c` | `kernel/heap/singularity.c` | Đổi tên |
| `portable/MemMang/heap_5.c` | `kernel/heap/divergence.c` | Đổi tên |
| `portable/MemMang/heap_1.c`, `heap_2.c`, `heap_3.c` | Đã xóa | Xem mục 3 |
| `croutine.c`, `include/croutine.h` | Đã xóa | Xem mục 3 |
| `include/StackMacros.h`, `include/stdint.readme` | Đã xóa | Shim tên cũ và tài liệu |
| `include/newlib-freertos.h`, `include/picolibc-freertos.h` | Đã xóa | Xem mục 3 |
| `include/deprecated_definitions.h` | Đã xóa | Xem mục 3 |
| `.github/`, `examples/`, `MISRA.md`, `manifest.yml` | Chưa có trong repo | Đã mất trước khi tái cấu trúc, chưa khôi phục |
| `LICENSE.md` | Có trong repo | Đã khôi phục |

## 2. Thay đổi về nội dung file

So sánh với upstream `c47de1b5f` (bỏ qua CRLF), đo bằng `diff` từng file:

| File | Số dòng thay đổi | Lý do |
| --- | --- | --- |
| `tasks/tasks.c` | 81 | Gỡ hook TLS (`configUSE_C_RUNTIME_TLS_SUPPORT`, `xTLSBlock`, `configINIT/SET/DEINIT_TLS_BLOCK`) và hook test/additions (`FREERTOS_MODULE_TEST`, `freertos_tasks_c_additions`, `FREERTOS_TASKS_C_ADDITIONS_INIT`) |
| `queue/queue.c` | 307 | Gỡ toàn bộ API co-routine (`xQueueCRSend`, `xQueueCRReceive`, `xQueueCRSendFromISR`, `xQueueCRReceiveFromISR`) và các `#if configUSE_CO_ROUTINES` |
| `queue/queue.h` | 26 | Gỡ khai báo API co-routine |
| `include/api/atomic.h` | 296 | Thay đổi thụt đầu dòng có sẵn trong working tree từ trước khi tái cấu trúc; không phải thay đổi logic |
| `include/port/portable.h` | 25 | Bỏ `#include "deprecated_definitions.h"`; giờ `#include "portmacro.h"` trực tiếp |
| `event/event.c` | 206 | Đổi tên từ `event_groups.c`; đổi identifier `xEventGroup*` → `xEvent*`, `configUSE_EVENT_GROUPS` → `configUSE_EVENTS`, macro trace |
| `event/event.h` | 340 | Đổi tên từ `include/event_groups.h`; đổi kiểu `EventGroupHandle_t` → `EventHandle_t`, `EventGroup_t` → `Event_t`, các API |
| `stream/stream.c` | 728 | Đổi tên từ `stream_buffer.c`; đổi `xStreamBuffer*` → `xStream*`, `configUSE_STREAM_BUFFERS` → `configUSE_STREAMS`, macro trace |
| `stream/stream.h` | 584 | Đổi tên từ `include/stream_buffer.h`; đổi kiểu `StreamBufferHandle_t` → `StreamHandle_t`, `StreamBuffer_t` → `Stream_t`, các API |
| `stream/message_buffer.h` | 98 | Đổi tên từ `include/message_buffer.h` theo tên module; include `stream.h` thay cho `stream_buffer.h` |
| `include/api/FreeRTOS.h` | 554 | Gỡ co-routine, TLS, newlib/picolibc; đổi `configUSE_EVENT_GROUPS`/`configUSE_STREAM_BUFFERS` và macro trace tương ứng |
| `heap/singularity.c` | 4 | Chỉ sửa comment tham chiếu tới file heap mới |
| `heap/divergence.c` | 7 | Chỉ sửa comment tham chiếu tới file heap mới |
| `list/`, `timers/`, `task.h`, `queue/semphr.h`, `api/projdefs.h`, `port/mpu_*.h`, `port/stack_macros.h` | 0 | Giữ nguyên nội dung |

Hành vi kernel không đổi khi cấu hình không bật các tính năng đã gỡ. Mọi hook đã gỡ đều mặc định tắt trong FreeRTOS gốc.

## 3. Tính năng và API đã bị loại bỏ

| Tính năng | Macro / symbol | Thay thế |
| --- | --- | --- |
| Co-routine | `configUSE_CO_ROUTINES`, `croutine.h`, `xCoRoutineCreate`, `vCoRoutineSchedule`, `xQueueCRSend*`, `xQueueCRReceive*`, `crSTART`, `crEND`, ... | Task thông thường (`xTaskCreate`) |
| Heap 1, 2, 3 | Giá trị `FREERTOS_HEAP` là số 1, 2 hoặc 3 | `singularity` (thay heap_4) hoặc `divergence` (thay heap_5) |
| Newlib reentrancy | `configUSE_NEWLIB_REENTRANT`, `newlib-freertos.h` | Không có; project tự xử lý `_reent` nếu cần |
| Picolibc TLS | `configUSE_PICOLIBC_TLS`, `picolibc-freertos.h` | Không có |
| C-runtime TLS hook | `configUSE_C_RUNTIME_TLS_SUPPORT`, `configTLS_BLOCK_TYPE`, `configINIT_TLS_BLOCK`, `configSET_TLS_BLOCK`, `configDEINIT_TLS_BLOCK` | Không có |
| Test hook | `FREERTOS_MODULE_TEST`, `tasks_test_access_functions.h` | Không có |
| Task additions hook | `configINCLUDE_FREERTOS_TASK_C_ADDITIONS_H`, `freertos_tasks_c_additions.h`, `FREERTOS_TASKS_C_ADDITIONS_INIT` | Không có |
| Deprecated port macros | `GCC_MEGA_AVR`, `IAR_MEGA_AVR`, `MPLAB_*`, `GCC_ARM7`, ... (khoảng 57 include) | Đặt include path tới `portmacro.h` của port |
| Shim tên cũ | `StackMacros.h` | `stack_macros.h` |

## 4. Những gì được giữ lại

- API task, queue (không co-routine), semaphore (`semphr.h`), timer, event group, stream buffer, message buffer.
- Hai heap `singularity` và `divergence`, cùng hỗ trợ heap tùy chỉnh.
- Hỗ trợ MPU wrapper (`mpu_*.h`) và stack overflow check qua port.
- Macro trace (`traceENTER_*`, `traceRETURN_*`) của các API còn lại.

## 5. Ghi chú về build

- `CMakeLists.txt` gốc không còn `add_subdirectory(platform)` và không còn `add_subdirectory(portable)`. Project tiêu thụ phải thêm port riêng.
- `freertos_kernel_include` public các thư mục `api/`, `port/` và các module (`list/`, `tasks/`, `queue/`, `timers/`, `event/`, `stream/`).
- Target `freertos_kernel` link `freertos_kernel_port_headers` và `freertos_kernel_port` qua `$<TARGET_EXISTS:...>`, nên cấu hình không lỗi khi chưa có port; lỗi chỉ xuất hiện ở bước build nếu thiếu symbol port.

## 6. Đổi tên module và identifier

Hai module được đổi tên để đồng nhất với các module còn lại (`tasks`, `queue`, `timers`, `list`). Tất cả identifier, macro và đường dẫn liên quan được đổi theo cùng một ánh xạ.

| Trước | Sau | Ghi chú |
| --- | --- | --- |
| `kernel/event_groups/` | `kernel/event/` | Thư mục module |
| `event_groups.c`, `event_groups.h` | `event.c`, `event.h` | File |
| `EventGroupHandle_t`, `EventGroup_t`, `EventGroupDef_t` | `EventHandle_t`, `Event_t`, `EventDef_t` | Kiểu (`Event_t` là kiểu nội bộ) |
| `xEventGroupCreate`, `xEventGroupSetBits`, `xEventGroupWaitBits`, `xEventGroupSync`, `xEventGroupClearBits`, `xEventGroupGetBits`, `xEventGroupDelete`, các biến thể `*FromISR`, `*Static`, ... | `xEventCreate`, `xEventSetBits`, `xEventWaitBits`, `xEventSync`, `xEventClearBits`, `xEventGetBits`, `xEventDelete`, ... | API. Ứng dụng phải đổi tên khi gọi |
| `configUSE_EVENT_GROUPS` | `configUSE_EVENTS` | Macro trong `FreeRTOSConfig.h`. **Bắt buộc đổi** nếu cấu hình đang đặt macro cũ |
| `traceEVENT_GROUP_*`, `traceENTER/RETURN_xEventGroup*` | `traceEVENT_*`, `traceENTER/RETURN_xEvent*` | Macro trace |
| `kernel/stream_buffer/` | `kernel/stream/` | Thư mục module |
| `stream_buffer.c`, `stream_buffer.h`, `message_buffer.h` | `stream.c`, `stream.h`, `message_buffer.h` | File (`message_buffer.h` giữ tên vì là API riêng) |
| `StreamBufferHandle_t`, `StreamBufferDef_t`, `StaticStreamBuffer_t`, `StreamBufferCallbackFunction_t` | `StreamHandle_t`, `StreamDef_t`, `StaticStream_t`, `StreamCallbackFunction_t` | Kiểu |
| `xStreamBufferSend`, `xStreamBufferReceive`, `xStreamBufferCreate`, `xStreamBufferSendFromISR`, `xStreamBufferReceiveFromISR`, `xStreamBufferIsEmpty`, `xStreamBufferIsFull`, `xStreamBufferReset`, ... | `xStreamSend`, `xStreamReceive`, `xStreamCreate`, `xStreamSendFromISR`, `xStreamReceiveFromISR`, `xStreamIsEmpty`, `xStreamIsFull`, `xStreamReset`, ... | API. Ứng dụng phải đổi tên khi gọi |
| `configUSE_STREAM_BUFFERS` | `configUSE_STREAMS` | Macro trong `FreeRTOSConfig.h`. **Bắt buộc đổi** nếu cấu hình đang đặt macro cũ |
| `STREAM_BUFFER_WRITE_VALUE` | `STREAM_WRITE_VALUE` | Macro nội bộ, chỉ dùng khi debug |
| `traceSTREAM_BUFFER_*`, `traceENTER/RETURN_xStreamBuffer*` | `traceSTREAM_*`, `traceENTER/RETURN_xStream*` | Macro trace |

Giữ nguyên, không đổi:

- `sbTYPE_STREAM_BATCHING_BUFFER` và nhóm Doxygen `StreamBatchingBufferManagement`. Đây là tên có chủ đích cho chế độ batching.
- Tên `message_buffer.h` và kiểu `MessageBufferHandle_t`.

Đã kiểm tra: không có identifier nào trong code bị trùng với tên mới; build thành công với `singularity` và `divergence` bằng config thử.

**Việc ứng dụng cần làm khi chuyển sang phiên bản này:**

1. Trong `FreeRTOSConfig.h`: đổi `configUSE_EVENT_GROUPS` → `configUSE_EVENTS`, `configUSE_STREAM_BUFFERS` → `configUSE_STREAMS`.
2. Trong mã ứng dụng: đổi `#include "event_groups.h"` → `"event.h"`, `"stream_buffer.h"` → `"stream.h"`, và đổi toàn bộ lời gọi API theo bảng trên.
3. Đổi kiểu `EventGroupHandle_t` → `EventHandle_t`, `StreamBufferHandle_t` → `StreamHandle_t`.
