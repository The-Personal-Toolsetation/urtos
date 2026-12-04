# urtos — Hướng dẫn sử dụng

> Written for: kỹ sư tích hợp `urtos` vào project (ví dụ uEDP) và cần biên dịch, cấu hình và liên kết kernel.

## 1. Tổng quan

`urtos` là bản rút gọn của FreeRTOS Kernel, dùng làm backend preemptive cho uEDP. Repo chỉ chứa phần kernel (scheduler, queue, timer, event group, stream buffer, heap) và header API. Phần port theo chip/compiler **không** nằm trong repo này; project tiêu thụ phải cung cấp thông qua repository chính của FreeRTOS.

## 2. Cấu trúc thư mục

```text
CMakeLists.txt            # Entry point: đọc FREERTOS_PORT, FREERTOS_HEAP, tạo target freertos_kernel
kernel/
  CMakeLists.txt          # Liệt kê nguồn kernel
  include/
    CMakeLists.txt        # Target freertos_kernel_include (public include dirs)
    api/                  # Header public: FreeRTOS.h, atomic.h, projdefs.h
    port/                 # Header liên quan port: portable.h, stack_macros.h, mpu_*.h
  list/                   # list.c, list.h        — danh sách dùng chung cho mọi module
  tasks/                  # tasks.c, task.h
  queue/                  # queue.c, queue.h, semphr.h
  timers/                 # timers.c, timers.h
  event_groups/           # event_groups.c, event_groups.h
  stream_buffer/          # stream_buffer.c, stream_buffer.h, message_buffer.h
  heap/                   # singularity.c, divergence.c, CMakeLists.txt
```

Quy tắc đặt tên: mỗi module là một thư mục chứa `.c` và `.h` đi kèm. `list` là module riêng vì `tasks`, `queue`, `timers`, `event_groups`, `stream_buffer` đều dùng nó.

## 3. Yêu cầu đầu vào

Project tiêu thụ phải khai báo ba thứ trước khi `add_subdirectory` vào urtos:

1. **Target `freertos_config`** (INTERFACE) trỏ tới thư mục chứa `FreeRTOSConfig.h` của project.
2. **Target port** do project cung cấp:
   - `freertos_kernel_port` (OBJECT hoặc INTERFACE) — mã port (`port.c`, asm nếu có).
   - `freertos_kernel_port_headers` (INTERFACE) — include directory chứa `portmacro.h` của port.
3. Biến `FREERTOS_PORT` (chỉ để `CMakeLists.txt` gốc kiểm tra; với `A_CUSTOM_PORT` thì bắt buộc có hai target trên).

Tối thiểu một file `FreeRTOSConfig.h` phải có các macro bắt buộc của FreeRTOS (`configCPU_CLOCK_HZ`, `configTICK_RATE_HZ`, `configMAX_PRIORITIES`, `configMINIMAL_STACK_SIZE`, `configTOTAL_HEAP_SIZE`, v.v.).

## 4. Cấu hình heap

Chọn qua biến CMake `FREERTOS_HEAP`:

| Giá trị | Ý nghĩa |
| --- | --- |
| `singularity` | Tương đương heap_4 của FreeRTOS gốc: gộp các khối trống liền kề khi giải phóng |
| `divergence` | Tương đương heap_5: nhiều vùng nhớ không liên tục, cần gọi `vPortDefineHeapRegions` trước khi cấp phát |
| `<đường dẫn .c>` | File heap tùy chỉnh do project cung cấp |
| (không đặt) | Không có heap; chỉ dùng cấp phát tĩnh |

Không còn hỗ trợ số `1`–`5`. `heap_1`, `heap_2`, `heap_3` đã bị loại bỏ.

## 5. Ví dụ tích hợp

```cmake
cmake_minimum_required(VERSION 3.15)
project(app C)

add_library(freertos_config INTERFACE)
target_include_directories(freertos_config SYSTEM INTERFACE ${CMAKE_SOURCE_DIR}/config)

# Port do project cung cấp
add_library(freertos_kernel_port INTERFACE)
add_library(freertos_kernel_port_headers INTERFACE)
target_include_directories(freertos_kernel_port_headers INTERFACE ${CMAKE_SOURCE_DIR}/port)

set(FREERTOS_PORT A_CUSTOM_PORT)
set(FREERTOS_HEAP singularity)

add_subdirectory(third_party/urtos urtos)

add_executable(app main.c)
target_link_libraries(app PRIVATE freertos_kernel)
```

Ứng dụng include header như bình thường:

```c
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
```

Các thư mục module (`tasks/`, `queue/`, ...) đã được public qua `freertos_kernel_include`, nên không cần thêm include path.

## 5a. Lệnh build nhanh

Chạy từ thư mục chứa `CMakeLists.txt` của project tiêu thụ (không phải thư mục `urtos`).

**Windows (MinGW Makefiles, dùng `gcc`):**

```bat
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_C_COMPILER=gcc -DFREERTOS_PORT=A_CUSTOM_PORT -DFREERTOS_HEAP=singularity
cmake --build build
```

**Linux / macOS (Unix Makefiles hoặc Ninja):**

```sh
cmake -S . -B build -DFREERTOS_PORT=A_CUSTOM_PORT -DFREERTOS_HEAP=singularity
cmake --build build -j
```

**Chọn lại heap hoặc port mà không cấu hình lại từ đầu:**

```sh
cmake -S . -B build -DFREERTOS_HEAP=divergence
cmake --build build
```

**Xóa thư mục build khi đổi toolchain hoặc port** (CMake giữ cache giữa các lần cấu hình):

```sh
rm -rf build
```

Các biến quan trọng:

| Biến | Bắt buộc | Giá trị |
| --- | --- | --- |
| `FREERTOS_PORT` | Có | Tên port. `A_CUSTOM_PORT` khi project tự cung cấp target port. Nếu không đặt, CMake chỉ cảnh báo và không có port. |
| `FREERTOS_HEAP` | Không (nhưng nên đặt) | `singularity`, `divergence` hoặc đường dẫn `.c` của heap riêng. Không đặt thì không có heap. |

Nếu thiếu target `freertos_config` hoặc `freertos_kernel_port`, CMake sẽ dừng với thông báo hướng dẫn cách khai báo, không phải lỗi khó hiểu.

## 6. Kiểm tra nhanh sau khi tích hợp

1. Cấu hình CMake không báo lỗi `A_CUSTOM_PORT` và không báo thiếu `freertos_config`.
2. Build `freertos_kernel` thành công với `FREERTOS_HEAP` đã chọn.
3. Ứng dụng include được `task.h`, `queue.h` và link được.
4. Tạo một task và chạy scheduler trên target thật (không chỉ host).

## 7. Những thứ KHÔNG có trong repo này

- Mã port theo chip (`platform/`) — project tự cung cấp.
- Newlib / picolibc TLS và `_reent` — đã gỡ, xem `docs/changes.md`.
- Co-routine (`croutine.c`) — đã gỡ.
- Hook test (`FREERTOS_MODULE_TEST`) và `freertos_tasks_c_additions` — đã gỡ.
- Tài liệu và CI của FreeRTOS gốc (`.github/`, `examples/`, `MISRA.md`) — chưa được khôi phục trong repo này; xem `docs/impact.md` trước khi phân phối. `LICENSE.md` đã có trong repo.
