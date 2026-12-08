# Carbon

**A dual-core embedded software platform for the STM32H747I-DISCO.**

Carbon is an embedded software platform built around the **STM32H747I-DISCO** development board. It provides the software foundation for a larger embedded application, combining real-time processing, inter-processor communication, networking, storage and hardware abstraction.

The firmware is organized into two cooperating projects targeting the STM32H747's ARM Cortex-M7 and Cortex-M4 cores. Both processors run their own firmware image and can coordinate through a shared-memory inter-processor communication (IPC) infrastructure.

Built on FreeRTOS, Carbon integrates a collection of embedded middleware and libraries, including LwIP, FatFs and MicroPython. It also provides reusable infrastructure for diagnostics, hardware access and application development.

Carbon is an evolving platform: some components are already implemented and operational, while others provide extension points for future application functionality.

Porting to the **Arduino Portenta H7** is currently ongoing. The goal is to extend Carbon's hardware support while preserving its dual-core architecture and core software components.

## Features

- **Dual-core architecture:** Separate firmware projects for the Cortex-M7 and Cortex-M4 processors.
- **Inter-processor communication:** Custom shared-memory FIFO infrastructure protected by hardware-semaphore spinlocks.
- **Diagnostic communication:** Shared-memory IPC channel for exchanging diagnostic messages between the two cores.
- **MicroPython integration:** Embedded Python interpreter running in a dedicated FreeRTOS task, with statically allocated memory in external SDRAM.
- **Real-time operating system:** FreeRTOS task scheduling and resource management.
- **Networking:** LwIP TCP/IP stack, Ethernet support and FTP server.
- **Storage:** FatFs filesystem and SD-card support.
- **Industrial communication:** Modbus master implementation.
- **Diagnostics and tracing:** Infrastructure for firmware diagnostics and runtime inspection.
- **Hardware support:** STM32 HAL, CMSIS and board-specific peripheral support.
- **Build system:** CMake-based configuration and compilation.

## Hardware Platform

Carbon primarily targets the **STM32H747I-DISCO** development board, based on the STM32H747 dual-core microcontroller.

The microcontroller integrates two independent ARM Cortex processors:

| Core | Processor | Firmware project |
| :--- | :--- | :--- |
| CM7 | ARM Cortex-M7 | `CM7/` |
| CM4 | ARM Cortex-M4 | `CM4/` |

Each processor has its own execution environment and firmware image. The two cores can cooperate through shared hardware resources, including the shared-memory IPC infrastructure.

The architecture allows computational and application responsibilities to be distributed between the processors while maintaining a common codebase for shared definitions and infrastructure.

## Architecture

### Dual-Core Organization

Carbon separates the Cortex-M7 and Cortex-M4 firmware into independent projects.

This organization allows each processor to execute its own tasks and manage its assigned hardware resources. Shared definitions and common infrastructure are maintained in the `common/` directory.

The exact distribution of application responsibilities can evolve as the platform grows.

### Shared-Memory Inter-Processor Communication (IPC)

Carbon provides a custom shared-memory communication mechanism for exchanging information between the Cortex-M7 and Cortex-M4.

The implementation is primarily located in:

- `common/include/carbon/shared_memory.hpp`
- `common/src/shared_memory.cpp`

The infrastructure is based on FIFO channels residing in shared memory.

The implementation provides declaration and definition macros that associate each FIFO with:

- An element type and alignment.
- A configurable number of elements.
- A shared buffer and buffer pointer.
- An `HSEMSpinLock` instance.
- A hardware semaphore assigned to the channel.
- Dedicated linker sections for shared-memory objects.

Hardware-sem​​aphore-backed spinlocks protect FIFO operations when both processors access the same data.

The implementation also provides synchronization flags and helper functions for waiting on, setting and resetting synchronization bits. Data synchronization barriers are used where appropriate, and synchronization waits have a timeout that invokes `Error_Handler()`.

#### Current implementation: DIAG channel

The currently implemented IPC use case is the **DIAG FIFO**.

It is configured as follows:

| Property | Configuration |
| :--- | :--- |
| Element type | `uint8_t` |
| FIFO capacity | 4096 elements |
| Storage | Shared memory |
| Synchronization | Hardware semaphore |
| Purpose | Diagnostic message exchange |

The shared buffer reserves an additional slot for the FIFO implementation.

The DIAG channel is used to transfer diagnostic messages between CM7 and CM4. It provides a practical first application of the IPC infrastructure.

#### Extending IPC

The shared-memory infrastructure is designed to support additional FIFO channels.

Potential future applications include:

- Application commands and responses.
- Measurement and sensor data.
- Runtime status information.
- Control and configuration messages.
- Communication between application subsystems.

These are extension possibilities rather than currently implemented application-data channels.

Each additional channel requires an agreed data format, ownership model, synchronization rules and assigned hardware semaphore.

Shared-memory linker placement and memory attributes must also be configured consistently for both processors. In particular, Cortex-M7 cache coherency and the necessary cache maintenance must be considered when extending shared-memory access.

### MicroPython Integration

Carbon integrates [MicroPython](https://micropython.org/) into the Cortex-M7 firmware, providing a high-level Python execution environment alongside the native embedded application.

The interpreter runs in its **own dedicated FreeRTOS task**, with its memory statically allocated in external SDRAM.

This architecture provides a separately provisioned memory area for the Python runtime while keeping interpreter execution integrated into the firmware's normal task scheduling model.

MicroPython can access native firmware functionality through custom modules. The current test implementation demonstrates this integration through a custom `led` module.

The integration also includes a collection of examples and runtime tests covering Python language features, multithreading, hardware access, computational workloads and memory diagnostics.

For further information, see:

**[MicroPython Integration Documentation](docs/micropython.md)**

### Networking and Storage

Carbon integrates networking and storage components commonly used in embedded applications.

| Component | Purpose |
| :--- | :--- |
| LwIP | TCP/IP networking |
| Ethernet | Network connectivity |
| FTP Server | File transfer |
| FatFs | FAT filesystem support |
| SD Card | Removable storage |

These components provide the foundation for network communication and persistent data storage.

### Diagnostics and Industrial Communication

Additional firmware components include:

- Diagnostic and tracing infrastructure.
- Modbus master implementation.
- Hardware abstraction and peripheral support.
- FIFO and hardware semaphore test configurations.

These components provide reusable functionality for application development and system integration.

## Technology Stack

| Component | Purpose |
| :--- | :--- |
| FreeRTOS | Real-time operating system and task scheduling |
| LwIP | Lightweight TCP/IP networking stack |
| FatFs | Embedded FAT filesystem |
| MicroPython | Embedded Python interpreter |
| STM32 HAL | STM32 hardware abstraction layer |
| CMSIS | ARM Cortex microcontroller software interface |
| GNU Arm Embedded Toolchain | Firmware compilation |
| CMake | Build configuration and project management |
| OpenOCD | Debugging and flashing |

<!-- ## Repository Structure

```text
Carbon/
├── CM7/                         # Cortex-M7 firmware
│   └── test/
│       └── src/
│           └── main.py          # MicroPython examples and tests
│
├── CM4/                         # Cortex-M4 firmware
│
├── common/
│   ├── include/
│   │   └── carbon/              # Shared headers
│   │       └── shared_memory.hpp
│   └── src/                     # Shared implementations
│       └── shared_memory.cpp
│
├── lib/                         # External libraries and middleware
├── misc/                        # Miscellaneous project resources
│
├── docs/
│   └── micropython.md           # MicroPython documentation
│
├── .vscode/                     # Visual Studio Code configuration
├── CMakeLists.txt               # Top-level CMake configuration
└── README.md
``` -->

## Building

Carbon uses **CMake** and the **GNU Arm Embedded Toolchain** to configure and build the firmware.
The top-level CMake configuration coordinates the Cortex-M7 and Cortex-M4 firmware builds:

- Defines a separate build directory for CM7.
- Defines a separate build directory for CM4.
- Creates Build_CM7 and Build_CM4 custom targets.
- Builds both projects through their respective CMake configurations.

### Prerequisites

The following tools are required:

- CMake 3.15 or newer.
- GNU Arm Embedded Toolchain.
- GNU Make or Ninja.
- OpenOCD (for debugging and flashing).
- STM32H747I-DISCO development board.

### Clone the Repository

```bash
git clone https://github.com/micheleviti78/Carbon.git
cd Carbon
```

### Tools path

```bash
cp common/cmake/toolchain.cmake.sample common/cmake/toolchain.cmake
```

Edit ```common/cmake/toolchain.cmake``` and configure the paths to:

- GNU Arm Embedded Toolchain binaries.
- OpenOCD executable and related configuration files.

The toolchain configuration is intended for the local development environment.

### Configure

```bash
mkdir build && cd build
cmake .. -DSTM32H747_DISCO=ON
```

### Build

```bash
make
```

### Firmware flashing

```bash
cd CM7
make flash_ocd
cd ../CM4
make flash_ocd
```

For additional build options and generated artifact locations, consult the corresponding CMake configuration files.

## Testing and Development

Carbon includes test configurations for selected hardware and software components.

| Configuration | Description |
| :--- | :--- |
| `FIFO_TEST` | FIFO interface testing |
| `HSEM_TEST` | Hardware semaphore testing |
| `SD_TEST` | SD-card interface testing |
| `SDRAM_TEST` | External SDRAM testing |

MicroPython examples and runtime tests are collected in:

`CM7/test/src/main.py`

These tests cover language functionality, hardware integration, computational workloads, memory management and stack usage.

Some tests deliberately stress memory and stack resources. They should be executed in a controlled development environment rather than during normal application operation.

See the [MicroPython documentation](docs/micropython.md) for further details.

## Project Goals

Carbon aims to provide a flexible and extensible foundation for a larger embedded application.

Its main architectural goals are:

- **Modularity:** Separate hardware support, middleware and application functionality.
- **Concurrency:** Take advantage of the dual-core architecture and real-time task scheduling.
- **Inter-processor communication:** Provide reusable shared-memory mechanisms for communication between CM7 and CM4.
- **Extensibility:** Support additional IPC channels, hardware interfaces and application services.
- **Scripting:** Integrate MicroPython as a high-level execution environment alongside native firmware.
- **Resource awareness:** Make memory allocation, task resources and synchronization explicit.
- **Maintainability:** Keep shared infrastructure and processor-specific functionality clearly organized.

Carbon is an actively evolving platform. The distinction between implemented functionality and planned extensions is important, particularly for the IPC infrastructure: the DIAG channel is the current implementation, while additional application-data channels remain possible extensions.

## License

Carbon is released under the [MIT License](LICENSE).
