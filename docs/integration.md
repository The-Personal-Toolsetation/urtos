# urtos trong kiến trúc AFP của uEDP

> Written for: kỹ sư tích hợp uEDP trên một nền tảng mới, và người thiết kế lớp Platform (P) cần biết urtos nằm ở đâu, nói chuyện với ai, và đường dữ liệu đi qua những tầng nào.

Tài liệu này mô tả cách `urtos` (FreeRTOS đã rút gọn) đứng trong kiến trúc Application – Foundation – Platform (AFP) của `uEDP`. Mô tả dựa trên mã nguồn uEDP hiện tại (`sources/`) và urtos ở trạng thái đã tái cấu trúc (xem `docs/changes.md`).

> **Trạng thái:** đây là thiết kế tích hợp. Hiện tại uEDP **chưa** gọi API urtos. Các điểm tích hợp dưới đây là việc cần làm, không phải chức năng đã có. Mục 6 liệt kê những gì chưa xác định.

## 1. Sơ đồ AFP

```ascii
┌─────────────────────────────────────────────────────────────────────────┐
│ ┌───────────────────────────────────────────────────┐│                  │
│ │                                                   ││                  │
│ │                    Application                    ││ Business Logic   │
│ │                                                   ││                  │
│ └───────────────────────────────────────────────────┘│                  │
│──────────────────────────────────────────────────────┼──────────────────│
│ ┌───────────────────────────────────────────────────┐│                  │
│ │                                                   ││                  │
│ │                     Foundation                    ││ Framework Tools  │
│ │                                                   ││                  │
│ └───────────────────────────────────────────────────┘│                  │
│──────────────────────────────────────────────────────┼──────────────────│
│ ┌─────────────────────────┐┌────────────────────────┐│                  │
│ │                         ││                        ││                  │
│ │       Hardware API      ││       urtos API        ││ Platform support │
│ │                         ││                        ││                  │
│ └─────────────────────────┘└────────────────────────┘│                  │
└─────────────────────────────────────────────────────────────────────────┘
```

Cột bên phải là trách nhiệm của từng tầng; cột trái là các khối trong từng tầng.

- **Application (A)**: logic nghiệp vụ, khai báo task/TSM/FSM. Trong uEDP là `sources/app/`.
- **Foundation (F)**: lõi uEDP (Active Object, message pool, timer, TSM/FSM, itnlog) và thư viện dùng chung. Trong uEDP là `sources/core/` và `sources/common/`.
- **Platform (P)**: phần phụ thuộc phần cứng và hệ điều hành:
  - **Hardware API**: driver và HAL của chip (ví dụ `Drivers/STM32F1xx_HAL_Driver`). Chỉ PAL được gọi.
  - **urtos API**: scheduler, queue, critical section, tick của RTOS. Chỉ PAL được gọi, khi urtos được chọn.
  - **Platform support**: `sources/pal/` (arch và service) và các hàm hỗ trợ build.

## 2. Nguyên tắc ranh giới

1. **Application và Foundation không gọi trực tiếp API RTOS hay HAL.** Hiện tại điều này đúng: không có file nào trong `sources/app/` và `sources/core/` chứa `xTask`, `xQueue`, `pdMS_TO_TICKS` hay `portENTER_CRITICAL`.
2. **Mọi nhu cầu từ Foundation xuống Platform đi qua các hàm `pal_*` khai báo `WEAK`** trong `sources/pal/pal_core.h`. Core hiện gọi các hàm sau (số lần đếm trong `sources/core/src/`):

   | Hàm PAL | Số lần core gọi | Ý nghĩa |
   | --- | --- | --- |
   | `pal_enter_critical` / `pal_exit_critical` | 18 / 28 | Khóa vùng dữ liệu chung (message pool, ISR queue, FSM, timer) |
   | `pal_sys_get_tick` | 2 | Tick hệ thống (ms) |
   | `pal_math_get_highest_bit32` | 1 | Tìm mức ưu tiên cao nhất (bitmask) |
   | `pal_sys_reset` | 1 | Reset hệ thống |
   | `pal_sys_fatal` | 1 | Panic khi lỗi nghiêm trọng (qua macro `UEDP_PANIC`) |

3. **Chỉ PAL được biết đến RTOS.** Khi dùng urtos, phụ thuộc vào `urtos` nằm trong `sources/pal/arch/<platform>/` và không lan lên core.
4. **Foundation là vòng lặp, PAL cung cấp nhịp.** Core không tự tạo thread hay task. Vòng lặp nằm trong `core/src/uedp_ctrl.c`, gọi `uedp_timer_tick()` và `uedp_task_scheduler()`.

## 3. Đường đi của dữ liệu

### 3.1 Luồng xử lý bình thường (không ngắt)

```text
[nhịp tick: SysTick / pthread / task RTOS]
        │  gọi
        ▼
PAL arch:  <platform>_tick()        ── pal/arch/<platform>/
        │  gọi
        ▼
Core:      uedp_timer_tick()        ── core/src/uedp_timer.c
        │  (đẩy timer hết hạn vào hàng đợi)
        ▼
Core:      uedp_task_scheduler()    ── core/src/uedp_task.c
        │  (chọn task có ưu tiên cao nhất, lấy tin nhắn, gọi dispatch)
        ▼
Application: hàm xử lý của task    ── sources/app/app.c
```

Vòng lặp chính gọi scheduler liên tục cho đến khi không còn task sẵn sàng (`uedp_ctrl_run_scheduler`).

### 3.2 Luồng từ ngắt (ISR)

```text
[ngắt phần cứng / callback RTOS]
        │
        ▼
PAL arch:   gọi uedp_task_norm_post_isr(dest, sig)   ── core/src/uedp_task.c
        │  (đưa vào ISR pool)
        ▼
Core:       uedp_msg_drain_isr_pool()  (trong pal_enter/exit_critical)
        │  (chuyển tin nhắn từ ISR pool sang hàng đợi của task)
        ▼
Scheduler:  lần chạy kế tiếp sẽ xử lý tin nhắn
```

Ngắt không gọi trực tiếp vào logic ứng dụng. Ứng dụng chỉ nhận tin nhắn qua hàng đợi, đúng với mô hình event-driven, run-to-completion của uEDP.

### 3.3 Điểm nối với urtos

Khi dùng urtos, các điểm nối cần thiết là:

| Nhu cầu của PAL | Hàm urtos tương ứng | Có trong urtos |
| --- | --- | --- |
| Khóa critical section | `portENTER_CRITICAL` / `portEXIT_CRITICAL` | Có (port cung cấp phần triển khai) |
| Khóa ngắt trong ISR | `portDISABLE_INTERRUPTS` / `portENABLE_INTERRUPTS` | Có (port cung cấp phần triển khai) |
| Tick hệ thống (ms) | `xTaskGetTickCount` kết hợp `pdTICKS_TO_MS` | Có |
| Chuyển đổi ms sang tick | `pdMS_TO_TICKS` | Có |
| Task nhịp tick | `xTaskCreate` / `xTaskCreateStatic` | Có |
| Hàng đợi cho `post_msg` | `xQueueSend` / `xQueueReceive` | Có |
| Đẩy từ ISR | `xQueueSendFromISR`, `portYIELD_FROM_ISR` | Có |
| Mutex | `xSemaphoreCreateMutex` | Có (`queue/semphr.h`) |

Các API nằm trong `kernel/`, nhưng phần triển khai `portENTER_CRITICAL`, `portYIELD_FROM_ISR`, ... do port cung cấp.

## 4. Ánh xạ theo nền tảng hiện tại

| Nền tảng uEDP | Nguồn nhịp tick | Critical section (hiện tại) | RTOS dùng | Trạng thái tích hợp urtos |
| --- | --- | --- | --- | --- |
| Linux (`pal/arch/linux`) | Thread pthread gọi `uedp_timer_tick()` | `pthread_mutex` đệ quy | Không | Không cần; dùng cho kiểm thử logic |
| STM32F103 (`pal/arch/stm32f103`) | `SysTick_Handler` | `__disable_irq`, lưu PRIMASK, đếm độ sâu lồng | Không | Mục tiêu tương lai |
| STM32H723 (`pal/arch/stm32h723`) | `SysTick_Handler` | Tương tự STM32F103 (cần đối chiếu lại) | Không | Mục tiêu tương lai |
| ESP32-S3 (`pal/arch/esp32s3`) | `esp_timer` | Chưa đối chiếu trong tài liệu này | ESP-IDF FreeRTOS (`REQUIRES freertos` trong CMake) | Thay bằng urtos là một lựa chọn cần đánh giá |

Lưu ý với ESP32-S3: uEDP hiện dùng FreeRTOS của ESP-IDF. Muốn chuyển sang urtos trên nền tảng này cần đánh giá lại các khác biệt của bản FreeRTOS do ESP-IDF cung cấp.

## 5. Các bước tích hợp urtos vào uEDP

1. **Chọn nền tảng mục tiêu** (ví dụ STM32F103). Xác nhận đã có port urtos cho chip đó, vì urtos không chứa port (xem `docs/impact.md`).
2. **Tạo `FreeRTOSConfig.h`** từ mẫu `contract/FreeRTOSConfig.h`, điều chỉnh các macro `PROJECT` và `PORT`. Đặt file trong `sources/app/config/`, cạnh `app_cfg.h`, `core_cfg.h`, `pal_cfg.h`, để giữ nguyên quy ước của uEDP.
3. **Khai báo target trong CMake của uEDP** theo mục 5 của `docs/usage.md`: `freertos_config`, `freertos_kernel_port`, `freertos_kernel_port_headers`, rồi `add_subdirectory(urtos)`. Đặt trong nhánh `PLAT STREQUAL "STM32F103"` của `CMakeLists.txt`.
4. **Viết phần PAL cho RTOS** trong `sources/pal/arch/<platform>/`:
   - `pal_enter_critical` / `pal_exit_critical` → `portENTER_CRITICAL` / `portEXIT_CRITICAL`. Giữ cơ chế đếm độ sâu như hiện tại, vì core có thể lồng nhau.
   - `pal_sys_get_tick` → `xTaskGetTickCount()` đổi sang ms bằng `pdTICKS_TO_MS`.
   - Nhịp tick: tạo task gọi `uedp_timer_tick()` theo chu kỳ, hoặc giữ `SysTick_Handler` nếu không cần RTOS làm nhịp (xem mục 6.1).
   - ISR gọi `uedp_task_norm_post_isr` không đổi.
5. **Tạo task chạy vòng lặp uEDP** (`uedp_ctrl_run_scheduler`), đặt mức ưu tiên thấp hơn các tác vụ ngắt.
6. **Kiểm tra**: build theo `docs/usage.md` mục 6, sau đó trên phần cứng thật:
   - Tick đúng tần số, đo bằng `pal_sys_get_tick`.
   - Tin nhắn từ ISR được xử lý đúng thứ tự ưu tiên.
   - Critical section không gây deadlock khi nhiều task cùng gọi core.

## 6. Những điểm chưa xác định (cần quyết định trước khi tích hợp)

1. **Ai tạo nhịp tick?** Trên STM32, `SysTick_Handler` đủ dùng và không cần RTOS. Nếu urtos là lớp thực thi chính, cần quyết định nhịp tick đi qua task hay ngắt.
2. **Ánh xạ mức ưu tiên.** uEDP có 24 mức (`UEDP_TASK_PRI_LEVEL_0` đến `_23`) và dùng bitmask để chọn task. Cần ánh xạ các mức này sang mức ưu tiên của urtos để không đảo ngược thứ tự xử lý.
3. **Kích thước stack.** Chưa đo. Cần biết stack cần cho `uedp_task_scheduler` và cho hàm xử lý của ứng dụng.
4. **Heap và memory pool.** uEDP có pool riêng (`memrp`, cơ chế DMP). Cần quyết định dùng `singularity`/`divergence` của urtos cho việc gì, hay giữ pool của uEDP và chỉ dùng heap để tạo task.
5. **Tài liệu so sánh với FreeRTOS.** README của uEDP trỏ tới `docs/uedp-vs-freertos.md`. File này không có trong thư mục đã đọc nên chưa đối chiếu.
6. **Kiểm thử trên host.** Port stub của urtos không tạo context switch thật, nên không dùng để kiểm thử hành vi thời gian thực. Kiểm thử logic uEDP vẫn dùng `PLAT=LINUX` như hiện tại.
