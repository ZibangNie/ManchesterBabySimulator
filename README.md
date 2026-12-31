# Manchester Baby Simulator

Watch a short assembly program turn into 32-bit words and follow each instruction as it changes the accumulator. This C++ and Qt desktop simulator models a 32-word store and extends the Manchester Baby instruction set with immediate operands, positive loads, arithmetic and bit operations.

[First program](#first-program) · [Read the display](#read-the-display) · [Use a label](#use-a-label) · [Source guide](#source-guide) · [Troubleshooting](#troubleshooting)

## First program

1. Open [ManchesterBaby.pro](https://github.com/ZibangNie/ManchesterBabySimulator/blob/main/ManchesterBaby.pro) in Qt Creator. Choose a desktop kit with Qt Widgets, qmake and a C++17 compiler. The qmake project includes all four source files. The current [CMake target](https://github.com/ZibangNie/ManchesterBabySimulator/blob/main/CMakeLists.txt#L14-L17) lists only `main.cpp`.
2. In the Run settings, set the **working directory** to a writable folder. Create a plain-text file named `assemble.txt` there before starting the program. The repository does not supply this file.
3. Save the following three lines without a byte order mark. Build, launch and press **Run**.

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

Replace the contents of `assemble.txt` with the program below and restart the application. The first example adds a literal. This one reads the second number from memory and writes the sum back to a separate word.

```text
LDP #2
ADD VALUE
STO TOTAL
STP
VALUE: VAR 3
TOTAL: VAR 0
```

The assembler assigns addresses starting at zero. `VALUE` occupies word 4 and `TOTAL` occupies word 5. During the third round, look for a change in word 5. The accumulator should still read **5** at the halt.

Use uppercase mnemonics and put one instruction or data word on each line. Keep the entire program, including data, within the 32-word store. Place `STP` before the data so the machine stops before reading data as instructions.

## Source guide

[main.cpp](https://github.com/ZibangNie/ManchesterBabySimulator/blob/main/main.cpp) runs the [assembler](https://github.com/ZibangNie/ManchesterBabySimulator/blob/main/assembler.cpp) before opening the window. The assembler resolves symbols and writes the machine words. [baby.cpp](https://github.com/ZibangNie/ManchesterBabySimulator/blob/main/baby.cpp) loads the words, fetches instructions and updates the machine state. [widget.cpp](https://github.com/ZibangNie/ManchesterBabySimulator/blob/main/widget.cpp) schedules execution and redraws the memory view.

## Troubleshooting

> [!IMPORTANT]
> Read `log.txt` after changing the program. A failed assembly can leave the old `output.txt` in place and the simulator can run the previous program. Use a fresh working directory when checking an unfamiliar example.

| Symptom | What to check |
| --- | --- |
| The window never opens or the console says “Failed to open file for writing.” | Check the run working directory and the exact filename `assemble.txt`. The same message also appears when the input file is missing. |
| The linker cannot find the assembler, machine or widget. | Build the qmake project. The CMake source list is incomplete. |
| **Reload MC** still shows old instructions. | This button redraws the in-memory words. Restart the application to assemble an edited source file. |
| Pressing **Run** again has no effect after a halt. | Press **Stop** before starting again. Restart for a fresh copy of the original program and data. |
