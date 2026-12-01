# Console-VSCode-HackRF-Interface

A C++ command-line capture program for the HackRF that records interleaved unsigned 8-bit I/Q samples.

## Requirements

- A HackRF One (or compatible HackRF device)
- The HackRF host library and `hackrf.h`
- A C++17 compiler
- GDB for debugging on Linux

On Ubuntu/Debian:

```bash
sudo apt update
sudo apt install build-essential gdb libhackrf-dev
```

## Build in Visual Studio Code

This project uses `.vscode/tasks.json` for a direct `g++` build. Press **Ctrl+Shift+B** or select **Terminal > Run Build Task**.

The build task compiles `main.cpp` with C++17 debug symbols and links against `libhackrf`:

```bash
g++ -std=c++17 -g -Wall -Wextra -pedantic main.cpp -lhackrf -o hackrf_capture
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
g++ -std=c++17 -g -Wall -Wextra -pedantic main.cpp -lhackrf -o hackrf_capture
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
