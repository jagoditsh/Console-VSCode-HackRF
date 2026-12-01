# Console-VSCode-HackRF-Interface

A C++ command-line capture program for the HackRF that records interleaved unsigned 8-bit I/Q samples.

## Requirements

- A HackRF One (or compatible HackRF device)
- The HackRF host library and `hackrf.h`
- A C++17 compiler

On Ubuntu/Debian:

```bash
sudo apt update
sudo apt install build-essential libhackrf-dev
```

## Build without CMake

From the repository root:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic main.cpp -lhackrf -o hackrf_capture
```

In Visual Studio Code, press **Ctrl+Shift+B** to run the direct `g++` build task.

## Run

```bash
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
