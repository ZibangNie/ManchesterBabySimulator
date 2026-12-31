# Manchester Baby Simulator

Watch a short assembly program turn into 32-bit words and follow each instruction as it changes the accumulator. This C++ and Qt desktop simulator models a 32-word store and extends the Manchester Baby instruction set with immediate operands, positive loads, arithmetic and bit operations.

[First program](#first-program) · [Read the display](#read-the-display) · [Use a label](#use-a-label) · [Source guide](#source-guide) · [Troubleshooting](#troubleshooting)

## First program

1. Open [ManchesterBaby.pro](ManchesterBaby.pro) or [CMakeLists.txt](CMakeLists.txt) in Qt Creator. Choose a Qt Widgets desktop kit with C++17 and Qt 5.15 or Qt 6.
2. Set a writable **working directory** under Run settings. When launched without arguments, the application copies the bundled [sample](assemble.txt) there if `assemble.txt` is missing. Existing source files are preserved.
3. Build, launch and press **Run**. The status bar shows the exact source path. To use an existing program, you can also pass its directory as the first argument. An explicitly selected directory must already contain `assemble.txt`.

The bundled sample adds two numbers and halts.

```text
LDP #2
ADD #3
STP
```

| Round | Instruction | Decimal accumulator | Effect |
| ---: | --- | ---: | --- |
| 1 | `LDP #2` | 2 | Load the immediate value 2. |
| 2 | `ADD #3` | 5 | Add an immediate value. |
| 3 | `STP` | 5 | Halt the machine. |

The assembler writes `output.txt` and `log.txt` beside `assemble.txt`. The example above should produce these machine words in `output.txt`.

```text
01000000000000001000000000000010
11000000000001001000000000000010
00000000000001110000000000000000
```

## Read the display

Each row on the left corresponds to one word of memory. The right panel updates about once per second while the machine runs.

| Field | Meaning |
| --- | --- |
| **CI / New CI** | Address used for this instruction and the next address. |
| **PI** | The 32-bit instruction fetched from memory. |
| **OPCODE / OPERAND** | The operation and the value or address it uses. |
| **Address Mode** | `#` supplies a value directly. A label refers to a word in memory. |
| **Accumulator** | The running result, shown in binary and decimal. |

## Use a label

Replace the contents of `assemble.txt` with the program below, save it, and select **Reload MC**. The first example adds a literal. This one reads the second number from memory and writes the sum back to a separate word.

```text
LDP #2
ADD VALUE
STO TOTAL
STP
VALUE: VAR 3
TOTAL: VAR 0
```

The assembler assigns addresses starting at zero. `VALUE` occupies word 4 and `TOTAL` occupies word 5. During the third round, look for a change in word 5. The accumulator should still read **5** at the halt.

Use uppercase mnemonics and put one instruction or data word on each line. Immediate values fit in 13 bits (0–8191). Use `VAR` for signed 32-bit data. A semicolon starts a comment. Keep the entire program, including data, within the 32-word store. Place `STP` before the data so the machine stops before reading data as instructions.

## Source guide

[main.cpp](main.cpp) selects the working directory. [widget.cpp](widget.cpp) controls the timer, the memory view and reloading. [assembler.cpp](assembler.cpp) resolves labels and encodes the program. [baby.cpp](baby.cpp) checks new images before replacing the store and executes the instructions.

### Test the core without Qt

A C++17 compiler and CMake 3.16 or later are sufficient for the [core tests](tests/core_tests.cpp). Run these commands from the project root.

```sh
cmake -S . -B build-core -DBUILD_GUI=OFF
cmake --build build-core --config Release
cd build-core
ctest -C Release --output-on-failure
```

The tests create their own temporary directory. They check the example words, labelled arithmetic, invalid assembly, reload after changes, reset, full memory, malformed images and division by zero.

## Troubleshooting

| Symptom | What to check |
| --- | --- |
| **Run** is disabled | Read the error under **Explanation** and check `log.txt`. Fix the source and press **Reload MC**. A failed assembly clears the active program. Any earlier `output.txt` is ignored. |
| The edited program does not appear | Check the full source path in the status bar. **Reload MC** stops the timer, assembles the saved file and refreshes the store. **Run** also reassembles before starting. |
| You want to inspect the final state | `STP` preserves the registers and memory on screen. **Stop** restores the original memory image and resets the registers. |
| An input or output file cannot be opened | Choose a writable working directory. The application needs read access to `assemble.txt` and writes `log.txt` and `output.txt` beside it. |
