# MicroPython on Carbon

**An embedded Python execution environment integrated into the STM32H747 Cortex-M7 firmware.**

Carbon integrates [MicroPython](https://micropython.org/) into its Cortex-M7 firmware, providing a high-level scripting environment alongside the native embedded application.

The interpreter runs in a dedicated FreeRTOS task, with its memory statically allocated in external SDRAM.

This integration combines the flexibility of Python with the resource management, hardware access and real-time scheduling capabilities of the underlying embedded platform.

The implementation also includes custom native modules that expose firmware functionality to Python, allowing scripts to interact with hardware without implementing low-level peripheral operations themselves.

This document describes the architecture, memory organization, hardware integration and available runtime tests.

> **Scope:** This document describes the MicroPython architecture and test coverage present in the Carbon project. Exact initialization details, memory sizes, task priorities, stack sizes and native-module registration procedures should be taken from the corresponding firmware implementation.

## 1. Overview

The MicroPython integration has three fundamental characteristics:

| Feature | Implementation |
| :--- | :--- |
| Execution context | Dedicated FreeRTOS task |
| Processor | ARM Cortex-M7 |
| Interpreter memory | Statically allocated external SDRAM |
| Hardware integration | Custom native C modules |
| Runtime | MicroPython |
| Testing | Python examples and stress tests |

The design separates Python execution from the other firmware activities while keeping the interpreter integrated into the normal FreeRTOS execution model.

This provides a convenient environment for implementing higher-level functionality without requiring every application feature to be written in C or C++.

Potential applications include:

- Application-level scripting.
- Hardware control and monitoring.
- Rapid prototyping.
- Automated test procedures.
- Higher-level application logic.
- Runtime experimentation and diagnostics.

## 2. Architecture

### 2.1 Dedicated FreeRTOS Task

MicroPython executes inside its own dedicated FreeRTOS task on the Cortex-M7.

This provides the interpreter with a separate execution context from other firmware activities.

The architecture offers several advantages:

- Python execution is separated from the main firmware execution flow.
- Interpreter scheduling is managed by FreeRTOS.
- The interpreter can coexist with networking, storage and other firmware tasks.
- Interpreter resources can be provisioned independently.
- Python execution can be integrated into the existing task-based architecture.

The interpreter task remains subject to the scheduling and resource constraints of the embedded system.

Long-running Python operations can occupy the interpreter task for significant periods, so execution time should be considered when designing application scripts.

### 2.2 Memory Allocation

One of the important aspects of the Carbon integration is the allocation of interpreter memory.

The MicroPython memory area is **statically allocated in external SDRAM**.

Instead of treating the interpreter as an unrestricted consumer of the general application heap, Carbon provides a separately provisioned memory region for the Python runtime.

This is particularly useful in embedded systems, where memory is a finite resource and predictable allocation is important.

The memory organization provides:

- A dedicated memory area for MicroPython.
- Separation from general application heap allocation.
- Explicit provisioning of interpreter memory.
- A defined resource boundary for Python object allocation.

Python objects are still dynamically allocated within the memory managed by the interpreter.

Consequently, memory consumption, allocation patterns and fragmentation remain important considerations.

The test suite includes memory diagnostics using the Python `gc` module and MicroPython's `micropython.mem_info()` functionality.

### 2.3 Hardware Access Through Native Modules

MicroPython supports extending the interpreter with native modules implemented in C.

Carbon uses this mechanism to connect Python code with native firmware functionality.

The test script demonstrates this integration by importing a custom module:

```python
import led
```

The module provides access to board LED functionality.

This approach allows Python applications to use hardware interfaces implemented in native firmware without needing to implement low-level peripheral access in Python.

The available hardware API depends on the native modules compiled into and registered with the Carbon firmware.

This provides a natural extension mechanism for exposing additional hardware and application functionality to Python.

## 3. Runtime and Python Capabilities

The Carbon test suite exercises a broad selection of MicroPython features.

The main collection of examples and tests is located at:

`CM7/test/src/main.py`

The script serves two purposes:

1. Demonstrating the Python functionality available in the embedded environment.
2. Providing runtime workloads for evaluating interpreter behavior on the target hardware.

### 3.1 Language Features

The test suite covers common Python language features, including:

| Category | Examples |
| :--- | :--- |
| Strings | String operations and formatting |
| Numbers | Arithmetic and mathematical operations |
| Conditions | Boolean expressions and conditional statements |
| Control flow | Loops and functions |
| Lists | Creation, manipulation and slicing |
| Tuples | Tuple operations |
| Dictionaries | Key-value operations |
| Sets | Set operations |
| Arrays | Array handling |
| Comprehensions | List comprehensions |
| Exceptions | Exception handling |
| Classes | Classes and methods |
| Regular expressions | Pattern matching |
| Functional operations | `map()` and `filter()` |

These tests help validate the availability and behavior of common language constructs in the embedded interpreter.

### 3.2 Runtime Modules and Garbage Collection

The test suite also exercises runtime functionality and built-in modules.

Particular attention is given to memory management.

The following facilities are used:

**Garbage collection (`gc`)**

MicroPython provides garbage collection for reclaiming memory occupied by objects that are no longer referenced.

The tests exercise garbage-collection operations and inspect their effects on available interpreter memory.

**Memory diagnostics (`micropython.mem_info()`)**

MicroPython provides additional diagnostic functionality through the `micropython` module.

Where available, `micropython.mem_info()` can be used to inspect interpreter memory information.

These facilities are particularly useful when developing long-running embedded Python applications.

### 3.3 Multithreading

The test suite exercises MicroPython's `_thread` module.

It creates a secondary Python thread and checks its execution alongside the main interpreter thread.

This demonstrates the availability of Python-level multithreading within the embedded runtime.

It is important to distinguish between two different concurrency mechanisms:

- **FreeRTOS tasks:** The underlying firmware scheduling mechanism. MicroPython itself executes inside a dedicated FreeRTOS task.
- **MicroPython threads:** Additional execution threads managed through the interpreter's `_thread` module.

Python threads do not replace the firmware's FreeRTOS task architecture.

When using Python threads, particular attention should be given to:

- Synchronization between threads.
- Shared Python data.
- Stack consumption.
- Access to native firmware resources.
- Interaction with other firmware tasks.

### 3.4 Hardware Integration

The test script imports the custom `led` module and exercises the board LEDs.

This demonstrates the connection between Python-level code and hardware functionality implemented by the native firmware.

The general integration model is:

```text
        Python Application
                |
                v
        MicroPython Runtime
                |
                v
        Native Python Module
                |
                v
        Carbon Firmware
                |
                v
        STM32 Hardware
```

This approach provides a clean separation between high-level application logic and low-level hardware implementation.

Additional hardware interfaces can be exposed through further native modules as the platform evolves.

### 3.5 Computational Stress Tests

The test suite includes computational workloads intended to exercise the interpreter beyond simple language-feature checks.

These include:

- Repeated arithmetic operations.
- Prime-number calculations.
- Fibonacci calculations.
- Repeated workload execution.
- Validation against expected reference results.

The computational stress loop repeatedly executes several workloads and compares their results against reference values calculated by the script.

This helps detect unexpected behavior during repeated execution rather than simply checking whether a script completes successfully.

### 3.6 Data-Structure Stress Tests

The test suite also includes data-structure workloads.

These exercises involve:

- List manipulation.
- Repeated allocation and modification.
- Data processing.
- Checksum calculation and validation.

Checksum validation provides a simple mechanism for detecting unexpected changes in the results of repeated operations.

These tests are useful for exercising interpreter execution and object allocation under sustained workloads.

### 3.7 Memory and Stack Tests

Memory management is particularly important in embedded Python environments.

Carbon includes several experiments designed to explore the interpreter's memory and stack behavior.

| Test | Purpose |
| :--- | :--- |
| Garbage collection | Exercise interpreter memory reclamation |
| Memory inspection | Inspect memory using `gc` and `micropython.mem_info()` |
| Heap exhaustion | Explore interpreter allocation limits |
| Heap fragmentation | Examine allocation behavior under different object lifetimes |
| Recursion testing | Explore stack consumption |

These tests deliberately push the interpreter beyond normal application workloads.

Their outcomes depend on the configured interpreter heap, task stack, MicroPython build and target hardware.

They should therefore be considered diagnostic experiments rather than guarantees of safe application limits.

## 4. Running the Examples

The MicroPython examples and runtime tests are collected in:

```text
CM7/test/src/main.py
```

They are intended to execute within Carbon's MicroPython environment on the STM32H747I-DISCO.

The general procedure is:

1. Configure and build the Carbon firmware.
2. Flash the firmware onto the STM32H747I-DISCO.
3. Start the firmware and its MicroPython task.
4. Load and execute the desired Python example through the available MicroPython execution interface.

The exact script-loading and invocation mechanism depends on how the firmware exposes the interpreter, its console and its script-loading facilities.

Consult the current firmware implementation for those details.

**Important:** Not all tests are suitable for normal application startup.

In particular, heap exhaustion, fragmentation and recursion-depth experiments deliberately stress finite resources. They should be executed selectively in a controlled development environment.

## 5. Writing Python Applications for Carbon

Python running on Carbon shares the constraints of any embedded execution environment.

Although MicroPython provides a convenient high-level programming interface, it does not eliminate the underlying hardware and resource limitations.

### 5.1 Memory Management

Interpreter memory is finite.

Avoid uncontrolled growth of lists, dictionaries and other dynamically allocated objects.

For long-running applications:

- Reuse objects where practical.
- Avoid unnecessary temporary allocations.
- Release references when objects are no longer needed.
- Monitor memory consumption.
- Consider garbage-collection behavior.

Allocation patterns can also influence heap fragmentation and the ability to satisfy future allocations.

### 5.2 Execution Time

Python code executes within the dedicated interpreter task.

Computationally intensive operations can occupy this task for significant periods.

Applications should avoid unnecessarily long-running operations, particularly when the interpreter is expected to remain responsive to other activities.

### 5.3 Stack Usage

Stack consumption must be considered when developing Python applications.

Deep recursion can exhaust available stack resources.

Additional Python threads also introduce concurrency and stack-related considerations.

The available resources depend on the firmware configuration and the MicroPython build.

### 5.4 Hardware Access

Python applications should use the native modules provided by Carbon to access hardware functionality.

This keeps hardware-specific implementation details within the native firmware and provides a higher-level interface to Python applications.

The available interfaces depend on the modules included in the firmware.

### 5.5 Concurrency

Python threads and native firmware tasks may interact with shared resources.

Care must be taken when accessing shared data or hardware interfaces.

Appropriate synchronization should be used whenever multiple execution contexts can access the same resources.

## 6. Advantages of the Integration

Integrating MicroPython into Carbon provides several benefits.

**Higher-level application development**

Python allows application functionality to be developed without implementing every feature directly in C or C++.

**Native hardware integration**

Custom native modules provide access to firmware functionality while keeping hardware-specific operations in native code.

**Isolation of interpreter resources**

A dedicated FreeRTOS task and statically allocated SDRAM memory provide a clear separation of interpreter execution and memory resources.

**Rapid prototyping**

Python provides a convenient environment for experimenting with application logic and developing higher-level functionality.

**Integration with the existing firmware**

MicroPython operates alongside the existing FreeRTOS-based application rather than replacing the underlying embedded architecture.

## 7. Further Development

The MicroPython integration is part of Carbon's broader goal of providing a flexible embedded software platform.

Potential areas for further development and documentation include:

- Detailed interpreter initialization and task configuration.
- External SDRAM layout and interpreter heap sizing.
- Native-module development and registration.
- Additional Python-facing hardware APIs.
- Script loading and execution interfaces.
- Python exception and error reporting.
- Runtime diagnostics and performance monitoring.
- Resource limits and recommendations for long-running applications.
- Integration with additional firmware services.

These details should evolve together with the actual firmware implementation.

## 8. Summary

Carbon provides an embedded MicroPython environment integrated into the STM32H747 Cortex-M7 firmware.

The interpreter runs in a dedicated FreeRTOS task and uses statically allocated external SDRAM memory.

Through custom native modules, Python applications can access functionality implemented by the underlying firmware, demonstrated by the current LED-control integration.

The accompanying test suite covers language features, runtime functionality, multithreading, hardware integration, computational workloads, memory management and stack behavior.

Together, these components provide a foundation for combining native embedded software with higher-level Python application development on the STM32H747 platform.
