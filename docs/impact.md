# urtos — Ảnh hưởng khi đưa sang project khác

> Written for: người quyết định tái sử dụng urtos ngoài uEDP, và kỹ sư tích hợp cần biết rủi ro trước khi làm.

urtos được định nghĩa là backend preemptive cho uEDP (Platform layer trong kiến trúc A-F-P). Tài liệu này liệt kê những gì thay đổi đã làm cho uEDP, và những điểm cần cân nhắc khi dùng cho project khác.

## 1. Ràng buộc hiện tại (dành cho uEDP)

- **Không có port trong repo.** uEDP sẽ cung cấp `freertos_kernel_port` và `freertos_kernel_port_headers` cho chip cụ thể.
- **Heap:** uEDP phải chọn `singularity` hoặc `divergence` (hoặc heap riêng). Không còn heap 1–3. Tính năng heap của uEDP (SHA) sẽ không cần implementation lại do urtos đã cung cấp heap 4/5 tương ứng.
- **Không co-routine, không newlib/picolibc TLS, không test hook.** Nếu uEDP từng dựa vào các tính năng này, cần kiểm tra lại (xem mục 3).

## 2. Thay đổi có thể ảnh hưởng tới ứng dụng

### 2.1 Mã nguồn ứng dụng phải sửa khi chuyển sang urtos

| Nếu ứng dụng dùng | Phải làm |
| --- | --- |
| `#include "croutine.h"`, `xCoRoutineCreate`, `crSTART`, ... | Chuyển sang task. Co-routine không còn. |
| `xQueueCRSend`, `xQueueCRReceive`, `xQueueCRSendFromISR`, `xQueueCRReceiveFromISR` | Chuyển sang `xQueueSend*` / `xQueueReceive*` |
| `#include "StackMacros.h"` | Đổi thành `stack_macros.h` |
| `#include "deprecated_definitions.h"` | Bỏ. Đặt include path tới `portmacro.h` của port. |
| `#include "newlib-freertos.h"`, `picolibc-freertos.h` | Bỏ. Tự xử lý `_reent`/TLS nếu cần. |
| `configUSE_CO_ROUTINES`, `configUSE_C_RUNTIME_TLS_SUPPORT`, `configUSE_NEWLIB_REENTRANT`, `configUSE_PICOLIBC_TLS` trong `FreeRTOSConfig.h` | Xóa khỏi config. Không còn tác dụng, và có thể gây cảnh báo nếu đặt sai. |
| `FREERTOS_HEAP=1`, `2`, `3` trong CMake | Đổi sang `singularity` (cho heap_4) hoặc `divergence` (cho heap_5). |

### 2.2 Hành vi có thể khác

- **Đường dẫn header:** các header đã chuyển sang thư mục module. Mã dùng đường dẫn tương đối như `"../include/task.h"` sẽ không còn đúng.
- **Symbol `static` trong `tasks.c`:** giữ nguyên. Chỉ bỏ `STATIC` nếu debugger cần; macro `portREMOVE_STATIC_QUALIFIER` vẫn được hỗ trợ như trước.
- **Không còn `FREERTOS_MODULE_TEST`:** nếu bộ test nội bộ của uEDP đã dựa vào hook này để truy cập symbol file-scope, cần viết lại test (ví dụ qua API công khai hoặc thêm hook riêng ở project tiêu thụ).

### 2.3 Không thay đổi

- Ngữ nghĩa API task, queue, semaphore, timer, event group, stream buffer.
- Thuật toán scheduler, tick, priority inheritance: mã nguồn không đổi về logic, nhưng chưa được kiểm chứng chạy đúng (xem mục 3.1).
- Các macro port như `portYIELD`, `portENTER_CRITICAL`, `portBYTE_ALIGNMENT` (do port định nghĩa, urtos chỉ dùng).

## 3. Rủi ro cần cân nhắc

### 3.1 Chưa được kiểm chứng trên phần cứng thật

Mọi build trong quá trình tái cấu trúc đều dùng **stub `portmacro.h`** trên host (`TEMPLATE` port). Điều này chứng minh:

- Cấu trúc CMake và include path đúng.
- Mã kernel biên dịch không lỗi với hai heap.

Điều này **không** chứng minh:

- Context switch, interrupt, critical section hoạt động đúng trên chip.
- Scheduler chạy đúng về thời gian thực.
- Stack overflow check và MPU wrapper hoạt động.

**Trước khi dùng cho production, phải chạy trên board thật với port thật.**

### 3.2 Mất các file tham chiếu của FreeRTOS gốc

Các file sau chưa có trong repo và chưa được khôi phục:

- `MISRA.md`, `.github/` (CI, template, cspell, uncrustify).
- `examples/` (cấu hình mẫu `FreeRTOSConfig.h`).
- `manifest.yml`, `History.txt`, `cspell.config.yaml`.

Hệ quả:

- **Giấy phép:** `LICENSE.md` (MIT) đã được khôi phục trong repo. Header từng file vẫn ghi `SPDX-License-Identifier: MIT`. Khi phân phối, cần giữ nguyên `LICENSE.md` cùng với code.
- **Tuân thủ MISRA:** không còn tài liệu `MISRA.md`. Cần xác định lại quy tắc nếu uEDP yêu cầu tuân thủ.
- **CI:** không còn workflow unit test. Thay đổi không được kiểm tra tự động.

### 3.3 `platform/` và `portable/` không có trong repo

- Port của bất kỳ chip nào đều phải được cung cấp riêng. Nếu project tiêu thụ không có port, cấu hình sẽ không báo lỗi ngay, nhưng bước build sẽ thất bại do thiếu symbol như `pxPortInitialiseStack`, `xPortStartScheduler`.
- Các submodule `ThirdParty/Partner-Supported-Ports` và `Community-Supported-Ports` của FreeRTOS gốc không còn trong repo (file `.gitmodules` đã mất).

### 3.4 Giảm khả năng tương thích với FreeRTOS gốc

- Không thể dùng urtos như drop-in cho một project FreeRTOS gốc đang dùng co-routine, newlib TLS, heap 1–3, hoặc các macro port cũ.
- Mọi bản cập nhật từ FreeRTOS upstream sẽ không áp dụng trực tiếp; cần merge thủ công do cấu trúc thư mục khác.

### 3.5 Phạm vi hoạt động cần cân nhắc khi dùng cho project khác

- **README chưa đồng bộ:** `README.md` vẫn mô tả cấu trúc cũ (`include/`, `portable/`, các bước build cũ). Cần cập nhật trước khi phân phối. README cũng mô tả urtos như backend của uEDP; nếu dùng ở project khác nên sửa phần này.
- **Cấu hình mặc định:** không có `FreeRTOSConfig.h` mẫu trong repo. Project phải tự viết; có thể tham khảo bản gốc trong lịch sử git (`examples/template_configuration/FreeRTOSConfig.h` tại HEAD).

## 4. Khuyến nghị trước khi chuyển giao

1. Giữ `LICENSE.md` đi kèm mọi bản phân phối.
2. Chạy kiểm tra tích hợp trên board thật với port thật cho mỗi chip mục tiêu.
3. Quyết định có khôi phục `MISRA.md`, `.github/` và `examples/` hay không.
4. Ghi rõ điểm bắt đầu của fork (commit `c47de1b5f` trên `main`). Chưa xác định được tag phát hành upstream tương ứng.
5. Xác nhận lại các file đã mất trước khi tái cấu trúc (`.github/`, `MISRA.md`, ...) có phải do thao tác ngoài ý muốn không, vì nguyên nhân chưa được xác định.
