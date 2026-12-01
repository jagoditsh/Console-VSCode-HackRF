# Console-VSCode-HackRF-Interface

A C++ command-line capture program for the HackRF that records interleaved unsigned 8-bit I/Q samples.

## Requirements

- A HackRF One (or compatible HackRF device)
- The HackRF host library (`libhackrf`) to link against and communicate with the device
- A C++17 compiler
- GDB for debugging on Linux

The project includes a minimal `hackrf.h` API header under `include/libhackrf/` for the functions used by this program. The header lets the source compile without installing HackRF development headers, but **it does not include or replace the `libhackrf` binary library**. You still need that library installed on your system to link and run the program.

On Ubuntu/Debian, install the compiler, debugger, and HackRF library:

```bash
sudo apt update
sudo apt install build-essential gdb libhackrf-dev
```

## Build in Visual Studio Code

This project uses `.vscode/tasks.json` for a direct `g++` build. Press **Ctrl+Shift+B** or select **Terminal > Run Build Task**.

The build task includes the bundled headers with `-Iinclude` and links against the system `libhackrf`:

```bash
g++ -std=c++17 -g -Wall -Wextra -pedantic -Iinclude main.cpp -lhackrf -o hackrf_capture
```

No CMake build is required.

## Debug or run in Visual Studio Code

Open **Run and Debug** and choose **Debug HackRF capture**, or press **F5**.

`.vscode/launch.json` automatically runs the build task before launching `hackrf_capture` with these default arguments:

```text
915000000 10 capture.iq
```

You can change the frequency, duration, or output filename in the `args` array in `.vscode/launch.json`.

## Build and run from a terminal

```bash
g++ -std=c++17 -g -Wall -Wextra -pedantic -Iinclude main.cpp -lhackrf -o hackrf_capture
./hackrf_capture 915000000 10 capture.iq
```

Arguments:

1. Center frequency in Hz
2. Capture duration in seconds
3. Output binary file

The example captures an 8 MHz-wide slice at 915 MHz. For an 8 MHz sample rate, the center frequency should remain between 904 MHz and 924 MHz so that the captured slice stays inside 900–928 MHz.

## Output format

The output file contains interleaved unsigned 8-bit I and Q samples:

```text
[I0][Q0][I1][Q1]...
```

Use only frequencies and receivers you are authorized to operate.
