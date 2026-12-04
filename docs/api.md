# Quy ước đặt tên API của urtos

> Written for: lập trình viên ứng dụng và kỹ sư tích hợp muốn đọc hiểu API mà không cần tra định nghĩa.

Trong quy ước của FreeRTOS, tên hàm, biến và kiểu dữ liệu thường bắt đầu bằng một hoặc hai chữ cái mô tả kiểu trả về (Hungarian notation rút gọn). Đọc tên là biết ngay kiểu giá trị trả về, không cần mở header.

Ngoài ra còn có tiền tố phạm vi (`prv`, `e`) cho biết hàm là private hoặc giá trị thuộc enum.

## 1. Tiền tố kiểu trả về phổ biến

| Tiền tố | Kiểu | Ví dụ thật trong urtos |
| --- | --- | --- |
| `x` | `BaseType_t` (thường là `pdPASS` / `pdFAIL`, hoặc `pdTRUE` / `pdFALSE`) | `xTaskCreate`, `xQueueSend`, `xPortStartScheduler` |
| `u` | `UBaseType_t` (số nguyên không dấu, kích thước theo kiến trúc) | `uxQueueMessagesWaiting`, `uxTaskPriorityGet` |
| `pv` | `void *` | `pvPortMalloc` |
| `pc` | `char *` | `pcTaskGetName` |
| `px` | Con trỏ tới cấu trúc | `pxPortInitialiseStack` |
| `v` | `void` (không trả về) | `vTaskDelay`, `vPortFree` |
| `e` | Giá trị enum | `eTaskGetState` trả về `eReady`, `eBlocked`, `eRunning`, ... |
| `ul` | `uint32_t` (hoặc `unsigned long`) | `ulTaskNotifyValueClear` |

Một số tên gắn với kiểu tham số hoặc biến nội bộ, không phải kiểu trả về. Ví dụ trong `vTaskDelay( const TickType_t xTicksToDelay )`, `x` ở tham số là tiền tố của `TickType_t`.

Một số API là macro bao quanh hàm thật (ví dụ `xQueueSend` gọi `xQueueGenericSend`, `ulTaskNotifyValueClear` gọi `ulTaskGenericNotifyValueClear`). Tên ngoài vẫn theo quy ước trên.

## 2. Tiền tố phạm vi

| Tiền tố | Ý nghĩa | Ví dụ thật |
| --- | --- | --- |
| `prv` | Hàm nội bộ của file (không công khai). Khai báo qua macro `STATIC` (thường là `static`) | `prvAddNewTaskToReadyList`, `prvAddCurrentTaskToDelayedList` trong `tasks.c` |
| `e` (kiểu enum) | Kiểu enum | `eTaskState` (định nghĩa trong `tasks/task.h`) |
| `port` / `Port` | Hàm do port cung cấp, kernel gọi vào | `xPortStartScheduler`, `vPortEndScheduler`, `pvPortMalloc` |
| `config` | Macro cấu hình trong `FreeRTOSConfig.h` | `configTICK_RATE_HZ`, `configMAX_PRIORITIES` |
| `INCLUDE_` | Macro bật/tắt một API trong `FreeRTOSConfig.h` | `INCLUDE_xTaskDelayUntil` |

## 3. Cách đọc nhanh

Ví dụ đọc một chữ ký hàm:

```c
BaseType_t xQueueSend( QueueHandle_t xQueue, const void * pvItemToQueue, TickType_t xTicksToWait );
```

- `x` đầu tên → trả về `BaseType_t` (`pdPASS` nếu thành công).
- `pv` ở tham số → con trỏ `void`, dữ liệu sẽ được sao chép vào hàng đợi.
- `xTicksToWait` → kiểu `TickType_t`.

```c
UBaseType_t uxQueueMessagesWaiting( const QueueHandle_t xQueue );
```

- `u` → trả về `UBaseType_t`, số lượng phần tử đang chờ.

```c
void vTaskDelay( const TickType_t xTicksToDelay );
```

- `v` → không trả về giá trị.

```c
eTaskState eTaskGetState( TaskHandle_t xTask );
```

- `e` → trả về một giá trị enum (ví dụ `eReady`, `eBlocked`).

## 4. Lưu ý khi tự viết hàm trong ứng dụng

- Hàm của ứng dụng không cần tuân theo tiền tố trả về, nhưng nên dùng cùng quy ước để nhất quán với API urtos.
- Không đặt tiền tố `prv` hoặc `port` cho hàm của ứng dụng. Hai tiền tố này dành cho kernel và port.
- Macro cấu hình của ứng dụng (trong `FreeRTOSConfig.h`) dùng tiền tố `config`.
