# urtos — Thay đổi so với FreeRTOS Kernel gốc

> Written for: kỹ sư bảo trì urtos và người cần biết vì sao một API hoặc macro không còn tồn tại khi so sánh với FreeRTOS gốc.

Mốc so sánh là `HEAD` của repo (`c47de1b5f`, nhánh `main`), tương ứng FreeRTOS Kernel `<DEVELOPMENT BRANCH>`.

## 1. Thay đổi cấu trúc thư mục

| Gốc FreeRTOS | urtos | Ghi chú |
| --- | --- | --- |
| `tasks.c`, `list.c`, `queue.c`, `timers.c`, `event_groups.c`, `stream_buffer.c` (root) | `kernel/<module>/` | Mỗi module một thư mục |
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

So sánh với bản HEAD (bỏ qua CRLF):

| File | Số dòng thay đổi | Lý do |
| --- | --- | --- |
| `tasks/tasks.c` | 81 | Gỡ hook TLS (`configUSE_C_RUNTIME_TLS_SUPPORT`, `xTLSBlock`, `configINIT/SET/DEINIT_TLS_BLOCK`) và hook test/additions (`FREERTOS_MODULE_TEST`, `freertos_tasks_c_additions`, `FREERTOS_TASKS_C_ADDITIONS_INIT`) |
| `queue/queue.c` | 307 | Gỡ toàn bộ API co-routine (`xQueueCRSend`, `xQueueCRReceive`, `xQueueCRSendFromISR`, `xQueueCRReceiveFromISR`) và các `#if configUSE_CO_ROUTINES` |
| `queue/queue.h` | 26 | Gỡ khai báo API co-routine |
| `include/api/FreeRTOS.h` | 128 | Gỡ `configUSE_CO_ROUTINES`, `configMAX_CO_ROUTINE_PRIORITIES`, `configUSE_NEWLIB_REENTRANT`, `configUSE_PICOLIBC_TLS`, `configUSE_C_RUNTIME_TLS_SUPPORT`, `configINCLUDE_FREERTOS_TASK_C_ADDITIONS_H`, các macro `trace*` của co-routine |
| `include/api/atomic.h` | 296 | Thay đổi thụt đầu dòng có sẵn trong working tree từ trước khi tái cấu trúc; không phải thay đổi logic |
| `include/port/portable.h` | 25 | Bỏ `#include "deprecated_definitions.h"`; giờ `#include "portmacro.h"` trực tiếp |
| `heap/singularity.c` | 4 | Chỉ sửa comment tham chiếu tới file heap mới |
| `heap/divergence.c` | 7 | Chỉ sửa comment tham chiếu tới file heap mới |
| `list/`, `timers/`, `event_groups/`, `stream_buffer/`, `task.h`, `queue/semphr.h`, `api/projdefs.h`, `port/mpu_*.h`, `port/stack_macros.h` | 0 | Giữ nguyên nội dung |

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
- `freertos_kernel_include` public các thư mục `api/`, `port/` và các module (`list/`, `tasks/`, `queue/`, `timers/`, `event_groups/`, `stream_buffer/`).
- Target `freertos_kernel` link `freertos_kernel_port_headers` và `freertos_kernel_port` qua `$<TARGET_EXISTS:...>`, nên cấu hình không lỗi khi chưa có port; lỗi chỉ xuất hiện ở bước build nếu thiếu symbol port.
