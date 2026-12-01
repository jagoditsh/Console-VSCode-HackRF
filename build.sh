#!/usr/bin/env sh
set -e

g++ -std=c++17 -Wall -Wextra -pedantic main.cpp -lhackrf -o hackrf_capture
