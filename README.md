<p align="center">
    <img src="./logo.png" width="20%" alt="Mello Programming Language Logo"/>
</p>

<h1 align="center">Mello Programming Language</h1>

<p align="center">An OOP, high-performance, and indentation-based programming language and transpiler for streamlining embedded systems and IoT development.</p>

<p align="center">Mello compiles directly to native C++ — no runtime interpreter, no virtual machine. Write readable, Python-like code and get the exact binary footprint of hand-written Arduino C++.</p>

<p align="center">
    <img src="https://img.shields.io/badge/C%2B%2B-23-blue.svg" alt="C++23"/>
    <img src="https://img.shields.io/badge/CMake-3.25%2B-informational.svg" alt="CMake v3.25+"/>
    <img src="https://img.shields.io/badge/Python-3-informational.svg" alt="Python v3"/>
</p>

---

## Table of Contents

1.  [Quick Start](#1-quick-start)
2.  [The Vision & Problem Statement](#2-the-vision--problem-statement)
3.  [Core Engineering Features](#3-core-engineering-features)
4.  [Under the Hood: Compiler Architecture](#4-under-the-hood-compiler-architecture)
5.  [Language Syntax & Reference](#5-language-syntax--reference)
6.  [Code Example](#6-code-example)
7.  [Getting Started](#7-getting-started)
8.  [Performance Benchmarks](#8-performance-benchmarks)
9.  [The Mello IDE](#9-the-mello-ide)
10. [Engineering Goals](#10-engineering-goals)
11. [Intellectual Property & Usage Policy](#11-intellectual-property--usage-policy)

---

## 1. Quick Start

Get started with Mello in less than a minute!

> **Platform Support:** The prebuilt compiler is currently available for Windows. Linux and macOS users can build Mello from source using CMake and a C++23 toolchain. Contributions are welcome!

### 1. Download Mello

```bash
git clone https://github.com/v3lk777-collab/Mello-Programming-Language.git
cd Mello-Programming-Language/cmake
```

### 2. Write Your First Mello Program

Create `blink.mello` inside the current `cmake` directory:

```python
LED_PIN = 13

fn loop():
    toggle(LED_PIN)
    wait(1s)
```

### 3. Compile and Upload

Connect your Arduino Uno and run:

```powershell
.\mello.exe blink.mello --uno --upload
```

**Expected Result:** The built-in LED on your Arduino Uno starts blinking every second!

> **Note:** This quick start uses the prebuilt Windows compiler. Arduino CLI and the required board support must be available for uploading. For other platforms, see [Getting Started](#7-getting-started).

---

## 2. The Vision & Problem Statement

Programming microcontrollers typically forces a choice between two extremes:

- **C/C++ (Arduino IDE):** Extremely fast and memory-efficient, but suffers from a steep learning curve, verbose syntax (semicolons, brackets), and manual hardware timer/debounce management.
- **MicroPython (v1.29.0) / CircuitPython (10.x / 11.x alpha):** Beautiful, readable syntax, but requires a resident runtime VM — 250,000+ bytes of Flash and 16,000+ bytes of RAM just to boot — which is simply incompatible with lower-end microcontrollers like the ATmega328P.

**The Mello Hypothesis:** By parsing an indentation-based, highly readable language into an Abstract Syntax Tree (AST) and transpiling it directly into strictly optimized, static C++ code *before* compilation, it's possible to achieve **100% of the native C++ performance footprint** while cutting code verbosity by **up to 46%**.

---

## 3. Core Engineering Features

- **Zero-Overhead Transpilation:** Mello code is converted into pure C++ at compile time. There is no runtime interpreter eating up RAM or CPU cycles.
- **Smart Micro-Threading (`every`):** Say goodbye to the blocking `delay()`. The `every` keyword automatically generates a non-blocking, `millis()`-based timer, allowing true cooperative multitasking.
- **Event-Driven Hardware (`on_press`):** Button debouncing is handled natively — the compiler expands a single line into an edge-detected, cooldown-based debounce check, with no hand-written state variables.
- **Auto-Configuration:** No manual `pinMode()` or `Serial.begin()` calls. The semantic analyzer scans the usage graph — every `turn_on()`, `toggle()`, `on_press`, and `serial.*` call — and generates the correct `setup()` routine automatically.
- **Smart Type Inference:** Every variable is assigned the tightest native C++ type at transpile time (`uint8_t` for small integers, `float` for decimals, `const char*` for text), and any variable that's never reassigned is automatically marked `constexpr`.
- **Indentation-Based:** Clean, Pythonic syntax with no curly braces `{}` or semicolons `;`.

---

## 4. Under the Hood: Compiler Architecture

The Mello compiler, built from scratch in C++23 and CMake 3.25, operates in five main phases:

### Phase A: Lexical Analysis (Lexer)
The `Lexer` scans the `.mello` file character by character, handling Python-like indent/dedent tracking via a stack-based algorithm, and tokenizes all 36 core keywords: `start`, `loop`, `use`, `wait`, `turn_on`, `turn_off`, `if`, `elif`, `else`, `write`, `read`, `scale`, `fn`, `return`, `and`, `or`, `not`, `every`, `while`, `for`, `repeat`, `on_press`, `toggle`, `break`, `continue`, `range`, `in`, `pass`, `save_memory`, `read_memory`, `millis`, `wait_ms`, `pin_mode`, `module`, `class`, `pulse_in`, `defined`, `serial.*` family.

### Phase B: Syntax Analysis (Parser)
The `Parser` consumes the token stream and validates it against Mello's grammar using recursive-descent parsing, constructing a full Abstract Syntax Tree (AST) with properly nested logical blocks.

### Phase C: Semantic Analysis & Auto-Routing
During AST traversal, Mello resolves variable scoping and detects auto-pin assignments. A pin referenced by `turn_on()`, `turn_off()`, or `toggle()` is added to the `outputPins` set; a pin referenced by `on_press` is added to `inputPins` — both are used to auto-generate the correct `pinMode()` calls in `setup()`.

### Phase D: Target-Specific Code Generation (Backends)
The compiler selects a backend according to the requested target:
- **`AVRBackend`** generates C++ code for AVR-based boards such as the Arduino Uno and Nano.
- **`XTENSABackend`** generates C++ code for XTENS-based boards.
- **`RISCVBackend`** generates C++ code for RISC-V-based boards.

Each backend handles target-specific code generation directly from the compiler's AST, keeping hardware-specific generation logic separate from the language's frontend and making it easier to support additional embedded platforms.

### Phase E: Automated Build Pipeline
Mello formats the generated source with `clang-format` (Google style), then invokes `arduino-cli` with the selected board profile (`arduino:avr:uno`, `arduino:avr:nano`, or `esp32:esp32:esp32`) and the configured optimization flags to produce a `.hex` / `.bin` binary. It can also flash the compiled program to a connected board by passing `--upload`.

---

## 5. Language Syntax & Reference

Mello is designed to be intuitive and highly readable.

### Variables, Arrays & Data Handling
Variables are dynamically inferred at transpile time but become strictly typed, native C++ in the output.

```python
name = "Mohammed"      # String variable
sensorPin = 5          # Integer variable
threshold = 10.5       # Float variable
isAMelloCode = true    # Boolean variable
character = 'A'        # Char variable (single quotes only)
PIN = 13               # Constant integer variable

array = [0, 1, 3, 4]   # Array
```

### Main Execution Blocks
Every hardware program requires a starting point and a continuous loop.

```python
fn start():
    serial.println("System Initialized and Ready.")

fn loop():
    # Your continuous logic goes here
```

### Hardware I/O Abstraction
Interacting with pins is simplified to natural-language commands.

```python
pin = 13
sensorPin = A0

fn loop():
    turn_on(pin)                # -> digitalWrite(pin, HIGH);
    wait(1s)                    # -> delay(1000);
    turn_off(pin)               # -> digitalWrite(pin, LOW);
    wait(1s)                    # -> delay(1000);

    value = read(sensorPin)     # "A"-prefixed pin -> analogRead(); otherwise digitalRead()
```

Or use the built-in `toggle` function to blink a pin — it keeps its own internal state and flips between `HIGH` and `LOW` on every call:

```python
PIN = 13                        # Create a constant var

fn loop():
    toggle(PIN)                 # Flips HIGH/LOW every call via its own static flag
    wait(1s)
```

Other hardware and serial primitives:

```python
PIN = 13
character = 'A'
value = 50

fn start():
    write(PIN, HIGH)                # 0/1/HIGH/LOW -> digitalWrite(); any other value -> analogWrite()
    serial.write(character)         # Single argument -> Serial.write()
    scale(value, 0, 1023, 0, 255)   # -> map(value, 0, 1023, 0, 255)
```

### Advanced Event-Driven Structures
Mello shines in handling hardware events without blocking the CPU execution thread.

**The `every` loop (non-blocking timer):**

```python
pin = 13

fn loop():
    every 1s:
        turn_on(pin)
        serial.println("1 second passed, and the CPU wasn't blocked!")
```

**The `on_press` event (auto-debounced button):**

```python
buttonPin = 2

fn loop():
    on_press buttonPin:
        serial.println("Button on Pin 2 was pressed safely without bouncing.")
```

### Control Flow
Standard logical operators and three loop constructs are fully supported.

```python
LED_PIN = 13
sensorPin = A0

i = 0

fn loop():
    sensor_value = read(sensorPin)

    if sensor_value > 50:
        turn_on(LED_PIN)
    elif sensor_value == 50:
        serial.print("Stable")
    else:
        turn_off(LED_PIN)

    repeat 5:
        serial.println("This runs exactly five times")

    while is_active == 1:
        wait(100)               # Standard blocking delay if absolutely needed

    for i < 10:                 # Direction (++ / --) inferred from the comparison operator
        serial.println(i)
        i++

    for x in range(10):         # Equivalent to for x < 10, but with an explicit counter
        serial.println(x)

    for y in range(2, 10, 2):   # start, stop, and step are all customizable
        serial.println(y)
```

### Custom Functions
Define reusable blocks of code easily with the `fn` keyword.

```python
PIN = 13

fn blink_fast(pin_num):
    toggle(pin_num)
    wait(100)

fn loop():
    blink_fast(PIN)
```

You can explicitly specify a function's return type using the `->` return-type arrow. Use void for functions that do not return a value.

```python
PIN = 13

fn blink(led_pin) -> void:
    toggle(led_pin)
    wait(1s)

fn loop() -> void:
    blink(PIN)
```

### Break / Continue Control Transfer Statements
Use `break` and `continue` in while / for loops

```python
counter = 0

fn start():
    while counter <= 100:
        if counter == 50:
            break
        
        counter++
```

### EEPROM

```python
fn start():
    save_memory(0, 5)
    number = read_memory(0)

    serial.println(number)
```

### OOP (Classes)

```python
class Animal:
    name = ""

    fn __init__(self, animal_name):
        self.name = animal_name

    fn sound(self, sound):
        serial.print(self.name)
        serial.print(": ")
        serial.println(sound)

class Dog(Animal):
    fn __init__(self, dog_name):
        self.name = dog_name

    fn sound(self, sound):
        serial.print(self.name)
        serial.print(" barks: ")
        serial.println(sound)

class Cat(Animal):
    fn __init__(self, cat_name):
        self.name = cat_name

    fn sound(self, sound):
        serial.print(self.name)
        serial.print(" meows: ")
        serial.println(sound)

myDog = Dog("Rex")
myCat = Cat("Luna")

fn start():
    myDog.sound("Haw Haw Haw")
    myCat.sound("Meow Meow Meow")
```

### Standard Library

Mello comes with a built-in standard library written in Mello itself.

- `math`
- `random`
- `i2c`
- `spi`

See the [Standard Library Documentation](./stdlib/README.md).

---

### Libraries

Extend Mello with additional hardware drivers and libraries developed for embedded systems.

Explore the [Mello Libraries](./libs/README.md).

---

## 6. Code Example

A practical example showcasing multi-tasking and event handling in a Smart Room Controller — a non-blocking sensor poll running alongside a debounced button listener, neither one blocking the other.

```python
# Mello Smart Room Example
buttonPin = 2
lightPin = 13
tempSensor = A0
systemActive = true

fn start():
    serial.println("Smart Room OS Booting...")

fn loop():
    # Read temperature every 5 seconds without blocking the button
    every 5s:
        temp = read(tempSensor)
        serial.print("Current Temp: ")
        serial.println(temp)

    # Listen for button press to toggle the system
    on_press buttonPin:
        if systemActive == true:
            systemActive = false
            turn_off(lightPin)
            serial.println("System Deactivated")
        else:
            systemActive = true
            turn_on(lightPin)
            serial.println("System Activated")
```

---

## 7. Getting Started

### Option A — Prebuilt Windows Binary

A prebuilt `mello.exe` is committed directly to the repository at `cmake/mello.exe`, so Windows users can skip building entirely:

```bash
git clone https://github.com/v3lk777-collab/Mello-Programming-Language.git
cd Mello-Programming-Language/cmake
```

### Option B — Build from Source

The compiler is built with CMake 3.25 or later and requires a C++23 toolchain (Linux, macOS, or Windows).

```bash
git clone https://github.com/v3lk777-collab/Mello-Programming-Language.git
cd Mello-Programming-Language

cd cmake
cmake ..
cmake --build .
```

---

### Run Mello programming language

To compile the code

```bash
mello.exe path\to\main.mello
```

To compile and upload it to the board

```bash
mello.exe path\to\main.mello --upload
```

Supported board targets: `uno` (default), `nano`, and `esp32`

```bash
mello.exe path\to\main.mello --nano --upload
```

```bash
mello.exe path\to\main.mello --uno --upload
```

```bash
mello.exe path\to\main.mello --esp32 --upload
```

If you only want to transpile without running the compiler backend

```bash
mello.exe path\to\main.mello --no-compile
```

If you want to keep the generated C++ sketch file after compilation use

```bash
mello.exe path\to\main.mello --save-code
```

If you don't want to see the generated C++ code use

```bash
mello.exe path\to\main.mello --no-output
```

> Prefer a dedicated editor? See [The Mello IDE](#9-the-mello-ide) below.

---

## 8. Performance Benchmarks

Mello has been rigorously tested against standard alternatives on an ATmega328P:

| Framework | Flash | RAM | Compatibility |
|---|---|---|---|
| **Mello** | ~900 Bytes | 9 Bytes | Full 8-bit/32-bit parity |
| **Native Arduino C++** | ~900 Bytes | 9 Bytes | Full 8-bit/32-bit parity |
| **MicroPython VM (v1.29.0)** | > 250,000 Bytes | > 16,000 Bytes | Incompatible — fails to initialize |

- **Lines of Code (LoC):** Mello reduces required lines of code by **40–60%** compared to native Arduino C++, primarily through automatic timer state, debounce state, and `setup()` boilerplate.
- **Native Binary Output:** Because Mello transpiles straight to C++, its binaries are byte-for-byte comparable to hand-written Arduino code — there's no interpreter tax to pay.

---

## 9. The Mello IDE

A dedicated desktop IDE is in active development at **[Mello-IDE](https://github.com/v3lk777-collab/Mello-IDE)** (under development) — a native companion app for writing, managing, and compiling `.mello` files without a bare terminal.

- **Native desktop shell:** built with [Tauri](https://tauri.app) — a Rust backend paired with a TypeScript + Vite front-end, keeping the packaged app far lighter than a full Electron/Chromium bundle.
- **Bundled compiler:** the same CMake-built C++ compiler documented above ships directly with the IDE, so compiling is a local, offline operation.
- **Status:** early-stage, actively developed, not yet a versioned release.

---

## 10. Engineering Goals

Mello is built around three fundamental engineering principles:

- **Readable Embedded Programming:** Provide a clean, indentation-based syntax that makes hardware programming easier to understand and maintain.

- **Native Performance:** Transpile directly to optimized C++ without requiring a runtime interpreter or virtual machine.

- **Hardware Abstraction:** Simplify common embedded operations through automatic pin configuration, event-driven programming, and target-specific compiler backends.

---

## 11. Intellectual Property & Usage Policy

**© 2026 / 2027 Mohammed Tamer Mohammed Ahmed El-Azab. All Rights Reserved.**

**Mello Programming Language** and the **[Mello-IDE](https://github.com/v3lk777-collab/Mello-IDE)** are original works developed for scientific research and educational purposes.

- **Usage:** you are free to view, study, use Mello in embedded systems like Arduino and ESP32, and learn from this codebase.
- **Restrictions:** unauthorized use of this source code in any academic competition (e.g., ISEF, science fairs), research submission, or commercial product is **strictly prohibited** without prior written consent from the author.
- **Attribution:** if you find this project useful for learning, please attribute the work to the original author, Mohammed Tamer Mohammed Ahmed El-Azab.

*Interested in collaborating or seeking permission for specific use? Please reach out directly (v3lk777@gmail.com).* 