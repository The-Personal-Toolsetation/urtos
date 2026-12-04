# urtos

**urtos** is a streamlined fork of **FreeRTOS** tailored as the preemptive execution backend for **uEDP** (*micro Event-Driven Platform*).

Positioned inside the **Platform (`P`)** layer of the **A-F-P (Application – Foundation – Platform)** architecture, `urtos` isolates hardware-specific context switching and scheduling details behind clean build-system profiles and a lightweight event-bridging shim. This allows `uEDP` to remain completely hardware-agnostic while delegating multi-stack preemption and heavy computation to a proven real-time kernel.

---

## Key Features

- **A-F-P Architectural Alignment:** Keeps `uEDP` (`Foundation`) decoupled from CPU-specific register/stack details (`ARM Cortex-M`, `Xtensa`, `RISC-V`).
- **Build-Time Port Selection:** The consuming project selects the compiler/architecture port and `FreeRTOSConfig.h` through CMake targets, keeping kernel sources free of port-specific `#ifdef` clutter.
- **Deterministic Execution Bridging:** Runs the `uEDP` event executive inside a dedicated thread while offloading compute-heavy tasks (e.g., DSP, FFT, Edge AI inference) to separate preemptive tasks that communicate strictly through thread-safe event queues.
- **Single- & Multi-Core Ready:** Supports both single-core MCUs and dual-core SoCs (such as `ESP32-S3`) with explicit task/core affinity and synchronized cross-task event dispatch.

---

## Role in the A-F-P Stack

```text
+-----------------------------------------------------------------------+
|  Application (A)  : Business Logic, State Machines (FSM), Subframes   |
+-----------------------------------------------------------------------+
|  Foundation  (F)  : uEDP Core, Event Pools, GDP, FCR, Open Port API   |
+-----------------------------------------------------------------------+
|  Platform    (P)  : urtos (FreeRTOS Kernel + Arch Port) + Shim + HAL  |
+-----------------------------------------------------------------------+

```

1. **Preemption & Heavy Compute:** `urtos` manages per-task stacks, hardware interrupts, and priority-based preemption so long-running signal processing or inference tasks do not stall system responsiveness.
2. **Orderly Event Processing:** External tasks and ISRs push events into `uEDP` via the platform shim rather than mutating `uEDP` states directly, preserving sequential run-to-completion semantics inside the `uEDP` executive task.

---

## Repository Layout

```text
urtos/
├── CMakeLists.txt          # Entry point: freertos_kernel target, FREERTOS_PORT / FREERTOS_HEAP options
├── README.md
├── docs/                   # usage.md, changes.md, impact.md
└── kernel/
    ├── CMakeLists.txt      # Kernel source list
    ├── include/            # freertos_kernel_include: api/ (public headers), port/ (portable.h, stack_macros.h, mpu_*.h)
    ├── list/               # list.c, list.h — shared by all modules
    ├── tasks/              # tasks.c, task.h — scheduler & TCB management
    ├── queue/              # queue.c, queue.h, semphr.h — queues & semaphores
    ├── timers/             # timers.c, timers.h — software timer service
    ├── event_groups/       # event_groups.c, event_groups.h — event flags
    ├── stream_buffer/      # stream_buffer.c, stream_buffer.h, message_buffer.h
    └── heap/               # singularity.c, divergence.c — selectable heap implementations

```

Compiler/CPU ports are **not** part of this repository. The consuming project supplies them (see `docs/usage.md`).

---

## Integration Overview

1. **Provide the Port and Config:** In your CMake project, define the `freertos_config` target (pointing at your `FreeRTOSConfig.h`) and the `freertos_kernel_port` / `freertos_kernel_port_headers` targets for your compiler and CPU, then `add_subdirectory` this repository. Set `FREERTOS_PORT` and `FREERTOS_HEAP` (`singularity`, `divergence`, or a custom heap file). See `docs/usage.md` for a complete example and the build commands.
2. **Bind the Platform Shim:** Map `uEDP`'s open port interface (`wait_event`, `post_event`, `post_event_from_isr`, `lock`/`unlock`, `get_tick_ms`) to `urtos` queue, critical-section, and tick primitives.
3. **Isolate Task Boundaries:**

   - Run the `uEDP` dispatcher in a dedicated executive task.
   - Place blocking drivers or heavy compute workloads in separate `urtos` tasks and forward results back to `uEDP` exclusively as events.

---

## License & Upstream Attribution

`urtos` is derived from **FreeRTOS** (Amazon Web Services / Richard Barry) and is distributed under the **MIT License**. See `LICENSE.md` for the full license text and upstream copyright notices. Source files keep their upstream SPDX headers. See `docs/changes.md` for what was modified from upstream.
